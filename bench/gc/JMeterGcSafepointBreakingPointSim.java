import java.io.BufferedReader;
import java.io.FileReader;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.CyclicBarrier;
import java.util.concurrent.atomic.AtomicLong;

/**
 * Apache JMeter 5.6.3 1:1 OS Thread + G1GC Allocation & Safepoint Driver (OpenJDK 27)
 * Governing Spec: SPEC-TESTUDO-GC-SAFEPOINT-01 (CAP-JMETER-GC-SAFEPOINT-HARNESS / AL-DEV-240)
 * Strict Rule 6: Zero em-dashes and zero en-dashes across all source and comments.
 *
 * Drives InstantMockServer over HTTP/1.1 keep-alive using 1:1 Java OS Threads while
 * performing faithful JMeter per-sample heap allocations (SampleResult buffer copy,
 * UTF-16 response decoding, Regex/JSON token extraction into HashMap<String, Object>)
 * so Unified JVM Logging (-Xlog:gc*,gc+age=trace,safepoint) captures real G1GC
 * evacuation pauses, safepoint synchronization latency, /proc/self/status VmRSS,
 * 1:1 OS thread counts, and Linux scheduler context-switch overhead.
 */
public final class JMeterGcSafepointBreakingPointSim {

    public static final class ProcStatus {
        public long vmRssKb;
        public long osThreads;
        public long voluntaryCtxt;
        public long nonvoluntaryCtxt;

        public long totalCtxt() {
            return voluntaryCtxt + nonvoluntaryCtxt;
        }
    }

    public static ProcStatus readProcSelfStatus() throws Exception {
        ProcStatus st = new ProcStatus();
        try (BufferedReader br = new BufferedReader(new FileReader("/proc/self/status"))) {
            String line;
            while ((line = br.readLine()) != null) {
                if (line.startsWith("VmRSS:")) {
                    st.vmRssKb = parseFirstLong(line.substring(6));
                } else if (line.startsWith("Threads:")) {
                    st.osThreads = parseFirstLong(line.substring(8));
                }
            }
        }
        java.io.File taskDir = new java.io.File("/proc/self/task");
        java.io.File[] tids = taskDir.listFiles();
        if (tids != null) {
            for (java.io.File tidDir : tids) {
                java.io.File tsFile = new java.io.File(tidDir, "status");
                try (BufferedReader tbr = new BufferedReader(new FileReader(tsFile))) {
                    String tline;
                    while ((tline = tbr.readLine()) != null) {
                        if (tline.startsWith("voluntary_ctxt_switches:")) {
                            st.voluntaryCtxt += parseFirstLong(tline.substring(24));
                        } else if (tline.startsWith("nonvoluntary_ctxt_switches:")) {
                            st.nonvoluntaryCtxt += parseFirstLong(tline.substring(27));
                        }
                    }
                } catch (Exception ignored) {
                    // Thread exited during scan
                }
            }
        }
        return st;
    }

    private static long parseFirstLong(String s) {
        s = s.trim();
        int end = 0;
        while (end < s.length() && Character.isDigit(s.charAt(end))) {
            end++;
        }
        return (end > 0) ? Long.parseLong(s.substring(0, end)) : 0L;
    }

    public static void main(String[] args) throws Exception {
        if (args.length < 3) {
            System.err.println("Usage: JMeterGcSafepointBreakingPointSim <host:port> <vus> <itersPerVu>");
            System.exit(2);
        }
        String[] hp = args[0].split(":");
        final String host = hp[0];
        final int port = Integer.parseInt(hp[1]);
        final int vus = Integer.parseInt(args[1]);
        final int itersPerVu = Integer.parseInt(args[2]);

        final CyclicBarrier readyBarrier = new CyclicBarrier(vus + 1);
        final CyclicBarrier startBarrier = new CyclicBarrier(vus + 1);
        final CyclicBarrier endBarrier = new CyclicBarrier(vus + 1);
        final CyclicBarrier procScanBarrier = new CyclicBarrier(vus + 1);

        final AtomicLong completedReqs = new AtomicLong(0L);
        final AtomicLong httpErrors = new AtomicLong(0L);
        final AtomicLong sinkGuard = new AtomicLong(0L);
        final long[][] vuLatenciesNs = new long[vus][itersPerVu];

        Thread[] threads = new Thread[vus];
        for (int t = 0; t < vus; t++) {
            final int tid = t;
            threads[t] = new Thread(() -> {
                Map<String, Object> jmeterVars = new HashMap<>(16);
                jmeterVars.put("csrf", "init");
                try (Socket sock = new Socket(host, port)) {
                    sock.setTcpNoDelay(true);
                    OutputStream out = sock.getOutputStream();
                    InputStream in = sock.getInputStream();
                    byte[] readBuf = new byte[512];

                    readyBarrier.await();
                    startBarrier.await();

                    for (int i = 0; i < itersPerVu; i++) {
                        long t0 = System.nanoTime();

                        // JMeter HTTPSamplerProxy + SampleResult per-sample heap allocation footprint
                        String reqText = "GET /v1/order/" + tid + "/" + i + "?csrf=" + jmeterVars.get("csrf") +
                                " HTTP/1.1\r\nHost: 127.0.0.1\r\nConnection: keep-alive\r\n\r\n";
                        byte[] reqBytes = reqText.getBytes(StandardCharsets.UTF_8);
                        byte[] sampleArchiveCopy = new byte[4096];
                        System.arraycopy(reqBytes, 0, sampleArchiveCopy, 0, Math.min(reqBytes.length, sampleArchiveCopy.length));

                        out.write(reqBytes);
                        out.flush();

                        int totalRead = 0;
                        while (totalRead < 160) {
                            int n = in.read(readBuf, totalRead, readBuf.length - totalRead);
                            if (n <= 0) {
                                httpErrors.incrementAndGet();
                                break;
                            }
                            totalRead += n;
                            if (totalRead >= 4 && readBuf[totalRead - 1] == '\n' && readBuf[totalRead - 2] == '}') {
                                break;
                            }
                        }

                        String respStr = new String(readBuf, 0, totalRead, StandardCharsets.UTF_8);
                        if (!respStr.startsWith("HTTP/1.1 200")) {
                            httpErrors.incrementAndGet();
                        }
                        int cIdx = respStr.indexOf("\"csrf\":\"");
                        if (cIdx > 0) {
                            String extracted = respStr.substring(cIdx + 8, Math.min(respStr.length(), cIdx + 21));
                            jmeterVars.put("csrf", extracted + "_" + (i & 15));
                        }
                        sinkGuard.addAndGet(sampleArchiveCopy[0] + respStr.length());

                        long elapsedNs = Math.max(1L, System.nanoTime() - t0);
                        vuLatenciesNs[tid][i] = elapsedNs;
                        completedReqs.incrementAndGet();

                        if ((i & 3) == 3) {
                            Thread.sleep(1L);
                        }
                    }

                    endBarrier.await();
                    procScanBarrier.await();
                } catch (Exception ex) {
                    httpErrors.incrementAndGet();
                    try { readyBarrier.await(); } catch (Exception ignored) {}
                    try { startBarrier.await(); } catch (Exception ignored) {}
                    try { endBarrier.await(); } catch (Exception ignored) {}
                    try { procScanBarrier.await(); } catch (Exception ignored) {}
                }
            });
            threads[t].start();
        }

        // Wait until all 1:1 OS threads are spawned and connected
        readyBarrier.await();
        ProcStatus before = readProcSelfStatus();

        long wallStartNs = System.nanoTime();
        startBarrier.await();
        endBarrier.await();
        long wallElapsedNs = Math.max(1L, System.nanoTime() - wallStartNs);

        ProcStatus after = readProcSelfStatus();
        procScanBarrier.await();
        for (Thread th : threads) {
            th.join();
        }

        List<Long> allLat = new ArrayList<>(vus * itersPerVu);
        for (int t = 0; t < vus; t++) {
            for (int i = 0; i < itersPerVu; i++) {
                if (vuLatenciesNs[t][i] > 0L) {
                    allLat.add(vuLatenciesNs[t][i]);
                }
            }
        }
        long[] sorted = new long[allLat.size()];
        for (int i = 0; i < sorted.length; i++) {
            sorted[i] = allLat.get(i);
        }
        Arrays.sort(sorted);

        long p50 = quantile(sorted, 0.50);
        long p95 = Math.max(p50, quantile(sorted, 0.95));
        long p99 = Math.max(p95, quantile(sorted, 0.99));
        long p9999 = Math.max(p99, quantile(sorted, 0.9999));
        long peakRssKb = Math.max(before.vmRssKb, after.vmRssKb);
        long peakThreads = Math.max(before.osThreads, after.osThreads);
        long ctxtDelta = Math.max(1L, after.totalCtxt() - before.totalCtxt());
        long rps = (completedReqs.get() * 1_000_000_000L) / wallElapsedNs;

        System.out.printf(
            "{\"ok\":true,\"engine\":\"openjdk27-jmeter-gc-sim\",\"completedReqs\":%d,\"httpErrors\":%d," +
            "\"rps\":%d,\"vmRssKb\":%d,\"osThreads\":%d,\"ctxtSwitches\":%d," +
            "\"p50Ns\":%d,\"p95Ns\":%d,\"p99Ns\":%d,\"p9999Ns\":%d,\"sink\":%d}%n",
            completedReqs.get(), httpErrors.get(), rps, peakRssKb, peakThreads, ctxtDelta,
            p50, p95, p99, p9999, sinkGuard.get()
        );
    }

    private static long quantile(long[] sorted, double q) {
        if (sorted.length == 0) return 1L;
        int idx = (int) Math.min(sorted.length - 1, Math.max(0, Math.ceil(q * sorted.length) - 1));
        return Math.max(1L, sorted[idx]);
    }
}
