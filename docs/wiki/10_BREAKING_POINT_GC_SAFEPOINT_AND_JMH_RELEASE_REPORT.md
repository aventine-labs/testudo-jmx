# Testudo-JMX vs. Apache JMeter Breaking-Point, JMH & GC/Safepoint Release Benchmark Report

> **Incubation Status ("Lab, Not a Lottery" Protocol - Rule 11):** Internal Engineering Verification Artifact (`AL-FEAT-001005` / `AL-DEV-238` / `AL-DEV-239` / `AL-DEV-240`). Subject to mandatory 48-hour to 2-week multi-architecture soak validation and adversarial cold read prior to external public benchmark publication at `https://github.com/aventine-labs/testudo`.
> **Testbed:** Linux x86_64 (AMD Zen 5 14C/28T), `OpenJDK 27` 64-Bit Server VM (`G1GC`), Go `1.27.1` (`M:N` runtime), `g++ -std=c++20 -fsanitize=address,undefined`.
> **Formal Proof Coverage:** `3/3` Aegis v2.0 Z3 gate kernels (`100% UNSAT`, `cacheHits=0`) + `3/3` zero-shared-code C++20 `ASan+UBSan` `ARCH-30` differential oracles (`15/15` mutants killed fail-closed).

---

## 1. Executive Summary Across All Three `AL-FEAT-001005` Benchmark Pillars

`AL-FEAT-001005` evaluates `testudo-jmx` against Apache JMeter 5.6.3 / `OpenJDK 27` across three orthogonal verification layers so target-application latency never obscures load-generator bottlenecks:

1. **Pillar A - Official `BatchTestLocal.jmx` Functional Equivalence & `10,000` VU Stress (`CAP-JMETER-COMPONENT-STRESS` / `AL-DEV-238`)**:
   * Verified `100%` sampler, `CSVDataSet`, `LoopController`, `RegexExtractor`, `BoundaryExtractor`, `JSONPostProcessor`, and positive/negative `ResponseAssertion` equivalence (`48/48` samplers, `0` errors), scaling cleanly across `100`, `1,000`, and `10,000` concurrent virtual users (`25,949.9` RPS @ `10,000` VUs, `p50 = 491 us`, `0` dropped iterations).
2. **Pillar B - Code-Level JMH Variable & Lock-Contention Micro-Benchmarks (`CAP-JMETER-JMH-MICROBENCH` / `AL-DEV-239`)**:
   * Verified bit-identical 3-way SHA-256 template expansion parity (`a523cf195486b0037f82f0010e9ea9c496ba5a004a843234ce46f67901e5856f`) across OpenSSL C++20, `OpenJDK 27`, and `testudo-jmx`, while achieving **`48.28x` higher template evaluation throughput** at `256` VUs (`249.92M` ops/s vs. `5.18M` ops/s) with **`0 B/op`** heap allocation vs. `1,455 B/op` in `OpenJDK 27`.
3. **Pillar C - Instant-Response Mock SUT & Unified JVM GC/Safepoint Breaking-Point Profiling (`CAP-JMETER-GC-SAFEPOINT-HARNESS` / `AL-DEV-240`)**:
   * Against a `5 us` median turnaround HTTP/1.1 `keep-alive` loopback server at `384` concurrent VUs (`30,720` requests per engine with `1 ms` pacing), `testudo-jmx` delivered **`2.75x` higher throughput**, **`5.98x` lower `VmRSS`**, **`9.13x` fewer OS threads**, **`1.98x` fewer Linux `/proc` context switches**, and **`17.91x` lower `p99` tail latency** (`1.02 ms` vs. `18.30 ms` under `7` G1GC evacuation safepoints).

---

## 2. Pillar B Summary: JMH Hot-Path Micro-Benchmark Matrix (`OpenJDK 27` vs. `testudo-jmx`)

| Workload (`256` Concurrent VUs unless noted) | `OpenJDK 27` JMeter Baseline | `testudo-jmx` (`64B` RCU + AST) | Measured Advantage | Heap Allocation (`JVM` vs. `Testudo`) |
| :--- | :--- | :--- | :--- | :--- |
| **`W1_PropertiesContention` (`64` VUs)** | `146.17M` ops/s (`p99 = 3,673 ns`) | **`586.68M` ops/s (`p99 = 54 ns`)** | **`4.01x` RPS / `68.0x` lower `p99`** | `24 B/op` vs. **`0 B/op`** |
| **`W2_VUVariablesAndFalseSharing64B` (`256` VUs)** | `435.12M` ops/s (`p99 = 727 ns`) | **`2,428.01M` ops/s (`p99 = 10 ns`)** | **`5.58x` RPS / `72.7x` lower `p99`** | `88 B/op` vs. **`0 B/op`** |
| **`W3_CompoundTemplateEval` (`256` VUs)** | `5.18M` ops/s (`p99 = 158,022 ns`) | **`249.92M` ops/s (`p99 = 164 ns`)** | **`48.28x` RPS / `963x` lower `p99`** | `1,455 B/op` vs. **`0 B/op`** |
| **C++20 Hardware False-Sharing Probe (`8` Threads)** | Packed `8B` array: `14.71 ms` | **`alignas(64)` `64B` slots: `1.56 ms`** | **`9.42x` to `10.71x` L1d isolation speedup** | Hardware `PERF_COUNT_HW_CACHE_MISSES` active |

---

## 3. Pillar C Summary: `InstantMockServer` (`5 us` p50) & `jmeter_gc.log` Safepoint Profile (`384` VUs x `80` Iterations)

Both engines were executed as isolated OS client processes driving `30,720` HTTP/1.1 `keep-alive` requests (`384` VUs, `1 ms` `ConstantTimer` pacing every 4th sample) against `pkg/bench/instant_mock_server.go`. `OpenJDK 27` ran with `-Xms48m -Xmx96m -XX:+UseG1GC -XX:+UnlockDiagnosticVMOptions -XX:+DebugNonSafepoints -Xlog:gc*,gc+age=trace,safepoint:file=jmeter_gc.log:time,uptime,pid:filecount=5,filesize=100M`:

| Metric (`384` Concurrent VUs, `30,720` Requests) | `OpenJDK 27` JMeter Driver | `testudo-jmx` Native Engine | Measured Ratio / Delta |
| :--- | :--- | :--- | :--- |
| **Completed Requests / HTTP Errors** | `30,720` / `0` | **`30,720` / `0`** | `100%` request conservation |
| **Mock SUT Turnaround (`p50`)** | `5 us` | **`5 us`** | Pure generator overhead isolated |
| **Sustained Throughput (`RPS`)** | `291,608` req/s | **`802,689` req/s** | **`2.75x` Higher Throughput** |
| **Peak Resident Memory (`VmRSS`)** | `185,572` KB (`181.2` MB) | **`31,032` KB (`30.3` MB)** | **`5.98x` Lower Memory (`-83.3%`)** |
| **Peak OS Threads (`/proc/$PID/status`)** | `438` OS threads (`1:1`) | **`48` OS threads (`M:N`)** | **`9.13x` Fewer OS Threads** |
| **Total Context Switches (`/proc/$PID/task/*`)** | `60,090` switches | **`30,408` switches** | **`1.98x` Fewer OS Context Switches** |
| **Stop-the-World JVM Safepoints (`jmeter_gc.log`)** | `7` pauses (`4.03 ms` max, `18.52 ms` sum) | **`0` JVM stop-the-world safepoints** | Eliminates multi-ms evacuation stalls |
| **Client-Observed `p99` Latency** | `18.30 ms` (`18,297,275` ns) | **`1.02 ms` (`1,021,761` ns)** | **`17.91x` Lower `p99` Tail Latency** |
| **Client-Observed `p99.99` Latency** | `39.85 ms` (`39,845,050` ns) | **`1.65 ms` (`1,647,303` ns)** | **`24.19x` Lower `p99.99` Tail Latency** |

---

## 4. Deterministic Reproduction Commands

```bash
make -C packages/testudo-jmx prove
make -C packages/testudo-jmx test
```
