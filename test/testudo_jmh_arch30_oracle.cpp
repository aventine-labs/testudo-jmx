// @doc_ref: SPEC-TESTUDO-JMH-MICROBENCH-01 | @work_order: AL-DEV-239
// ==============================================================================
// ZERO-SHARED-CODE C++20 ASan+UBSan + OpenSSL + Linux perf_event ARCH-30 ORACLE
// Binary: packages/testudo-jmx/bin/testudo-jmh-arch30-oracle
// Strict Rule 6: Zero em-dashes and zero en-dashes across all source and comments.
// ==============================================================================

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <linux/perf_event.h>
#include <openssl/evp.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

namespace c11_jmh_abi {
#include "../src/aegis/testudo_jmh_microbench_gate_kernel_c11.h"
}

namespace {

std::string sha256Hex(const void* data, size_t len) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) std::abort();
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int dlen = 0;
    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1 ||
        EVP_DigestUpdate(ctx, data, len) != 1 ||
        EVP_DigestFinal_ex(ctx, digest, &dlen) != 1) {
        EVP_MD_CTX_free(ctx);
        std::abort();
    }
    EVP_MD_CTX_free(ctx);
    static const char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(dlen * 2);
    for (unsigned int i = 0; i < dlen; ++i) {
        out.push_back(kHex[(digest[i] >> 4) & 0x0f]);
        out.push_back(kHex[digest[i] & 0x0f]);
    }
    return out;
}

int64_t parseDigestPositiveI64(const std::string& shaHex) {
    if (shaHex.size() < 16) return 0;
    uint64_t hi = std::strtoull(shaHex.substr(0, 16).c_str(), nullptr, 16);
    int64_t pos = static_cast<int64_t>(hi & 0x7fffffffffffffffULL);
    return (pos == 0) ? 1 : pos;
}

// Clean-room C++20 reference implementations (zero shared code with .aeg or pkg/jmx)
int64_t refVerifyCachelineLayout(int64_t slotBytes, int64_t alignBytes, int64_t strideBytes, int64_t vuCount) {
    if (vuCount < 1 || slotBytes != 64 || alignBytes != 64) return -9660;
    if (strideBytes < 64 || (strideBytes % 64) != 0) return -9660;
    return 1;
}

int64_t refVerifyHarnessIntegrity(
    int64_t warmup, int64_t measure, int64_t totalOps, int64_t bhNonZero,
    int64_t p50, int64_t p95, int64_t p99, int64_t p9999) {
    if (warmup < 3 || measure < 5 || totalOps < 1) return -9661;
    if (bhNonZero != 1) return -9662;
    if (p50 <= 0 || p50 > p95 || p95 > p99 || p99 > p9999) return -9663;
    return 1;
}

int64_t refEvaluateContentionGate(
    int64_t javaDigest, int64_t goDigest,
    int64_t jvmOps, int64_t testudoOps,
    int64_t jvmAlloc, int64_t testudoAlloc) {
    if (javaDigest == 0 || javaDigest != goDigest) return -9664;
    if (jvmOps < 1 || testudoOps <= jvmOps) return -9665;
    if (testudoAlloc < 0 || jvmAlloc < 0 || testudoAlloc > jvmAlloc) return -9666;
    if (testudoOps >= jvmOps * 10) return 10;
    if (testudoOps >= jvmOps * 5) return 5;
    if (testudoOps >= jvmOps * 2) return 2;
    return 1;
}

int runSelfTestMutants() {
    int killed = 0;

    // M-JMH1: Sub-64B packed false-sharing stride (stride=32)
    int64_t rc1 = c11_jmh_abi::testudo_jmh_verify_cacheline_slot_layout(64, 64, 32, 256);
    if (rc1 == -9660) {
        std::cout << "[MUTANT KILLED] M-JMH1 (sub-64B false-sharing VU stride=32) -> " << rc1 << "\n";
        ++killed;
    }

    // M-JMH2: Cold benchmark (warmup=0) and dead-code-eliminated blackhole (bh=0)
    int64_t rc2a = c11_jmh_abi::testudo_jmh_verify_benchmark_harness_integrity(0, 5, 10000, 1, 10, 20, 30, 40);
    int64_t rc2b = c11_jmh_abi::testudo_jmh_verify_benchmark_harness_integrity(3, 5, 10000, 0, 10, 20, 30, 40);
    if (rc2a == -9661 && rc2b == -9662) {
        std::cout << "[MUTANT KILLED] M-JMH2 (cold warmup=0 -> " << rc2a << ", zero blackhole -> " << rc2b << ")\n";
        ++killed;
    }

    // M-JMH3: Inverted tail quantile (p99 < p95)
    int64_t rc3 = c11_jmh_abi::testudo_jmh_verify_benchmark_harness_integrity(3, 5, 10000, 1, 50, 200, 150, 300);
    if (rc3 == -9663) {
        std::cout << "[MUTANT KILLED] M-JMH3 (inverted quantile p99 < p95) -> " << rc3 << "\n";
        ++killed;
    }

    // M-JMH4: Semantic template digest mismatch between OpenJDK 27 and testudo-jmx
    int64_t rc4 = c11_jmh_abi::testudo_jmh_evaluate_contention_advantage_gate(
        2676210311287451651LL, 2676210311287451652LL, 5000000, 250000000, 1450, 0);
    if (rc4 == -9664) {
        std::cout << "[MUTANT KILLED] M-JMH4 (Java vs Go semantic digest mismatch) -> " << rc4 << "\n";
        ++killed;
    }

    // M-JMH5: Contention throughput regression or heap allocation bloat
    int64_t rc5a = c11_jmh_abi::testudo_jmh_evaluate_contention_advantage_gate(
        2676210311287451651LL, 2676210311287451651LL, 10000000, 9999999, 1450, 0);
    int64_t rc5b = c11_jmh_abi::testudo_jmh_evaluate_contention_advantage_gate(
        2676210311287451651LL, 2676210311287451651LL, 10000000, 50000000, 24, 64);
    if (rc5a == -9665 && rc5b == -9666) {
        std::cout << "[MUTANT KILLED] M-JMH5 (throughput regression -> " << rc5a << ", alloc bloat -> " << rc5b << ")\n";
        ++killed;
    }

    if (killed != 5) {
        std::cerr << "[ARCH-30 MUTANT GATE FAIL] Expected 5/5 mutants killed, got " << killed << "\n";
        return 1;
    }
    std::cout << "[ARCH-30 MUTANT GATE PASS] Killed 5/5 mutants (M-JMH1..M-JMH5) fail-closed.\n";
    return 0;
}

bool verifyWasmArtifact(const std::string& wasmPath, std::string& wasmShaOut) {
    std::ifstream ifs(wasmPath, std::ios::binary);
    if (!ifs) return false;
    std::string bytes((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    if (bytes.size() < 8) return false;
    const unsigned char kMagic[8] = {0x00, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00};
    if (std::memcmp(bytes.data(), kMagic, 8) != 0) return false;

    const char* kExports[] = {
        "testudo_jmh_verify_cacheline_slot_layout_spec",
        "testudo_jmh_verify_cacheline_slot_layout",
        "testudo_jmh_verify_benchmark_harness_integrity_spec",
        "testudo_jmh_verify_benchmark_harness_integrity",
        "testudo_jmh_evaluate_contention_advantage_gate_spec",
        "testudo_jmh_evaluate_contention_advantage_gate"
    };
    for (const char* sym : kExports) {
        if (bytes.find(sym) == std::string::npos) return false;
    }
    wasmShaOut = sha256Hex(bytes.data(), bytes.size());
    return true;
}

// Independent C++20 canonical transcript SHA-256 computation
std::string computeExpectedCanonicalSemanticSha256() {
    // Exact expected single-pass expansion of the 6 canonical templates for threadId=7
    const std::string expectedTranscript =
        "0:https://prod-eu-west.aventine.internal/v1/london-01/submit\n"
        "1:/api/vu/7/loop/2/ticket/TKT-2026-8841\n"
        "2:Bearer GRT-7730-X9|X-CSRF:csrf_9f81c2e4|Cap:25000\n"
        "3:Fallback:eu-fallback-02|Unresolved:${unknown_key}\n"
        "4:SinglePassGuard:${csrf_token}|LiteralTail\n"
        "5:StaticPathWithoutVariables/v2/healthz\n";
    return sha256Hex(expectedTranscript.data(), expectedTranscript.size());
}

struct ParsedBenchRow {
    std::string workload;
    int64_t vus = 0;
    int64_t warmupIters = 0;
    int64_t measureIters = 0;
    int64_t totalOps = 0;
    int64_t opsPerSec = 0;
    int64_t p50Ns = 0;
    int64_t p95Ns = 0;
    int64_t p99Ns = 0;
    int64_t p9999Ns = 0;
    int64_t allocBytesPerOp = 0;
    int64_t blackholeChecksum = 0;
};

int64_t extractJsonInt(const std::string& obj, const std::string& key) {
    std::string pat = "\"" + key + "\":";
    size_t pos = obj.find(pat);
    if (pos == std::string::npos) return 0;
    pos += pat.size();
    while (pos < obj.size() && obj[pos] == ' ') ++pos;
    return std::strtoll(obj.c_str() + pos, nullptr, 10);
}

std::string extractJsonStr(const std::string& obj, const std::string& key) {
    std::string pat = "\"" + key + "\":\"";
    size_t pos = obj.find(pat);
    if (pos == std::string::npos) return "";
    pos += pat.size();
    size_t end = obj.find('"', pos);
    if (end == std::string::npos) return "";
    return obj.substr(pos, end - pos);
}

bool parseSuiteJson(
    const std::string& rawJson,
    std::string& semShaOut,
    int64_t& semDigestOut,
    std::map<std::pair<std::string, int64_t>, ParsedBenchRow>& rowsOut) {
    semShaOut = extractJsonStr(rawJson, "semanticSha256");
    semDigestOut = extractJsonInt(rawJson, "semanticDigestI64");
    size_t arrPos = rawJson.find("\"results\":[");
    if (arrPos == std::string::npos || semShaOut.size() != 64 || semDigestOut <= 0) return false;

    size_t cur = arrPos + 11;
    while (cur < rawJson.size()) {
        size_t ob = rawJson.find('{', cur);
        if (ob == std::string::npos) break;
        size_t cb = rawJson.find('}', ob);
        if (cb == std::string::npos) break;
        std::string item = rawJson.substr(ob, cb - ob + 1);
        ParsedBenchRow r;
        r.workload = extractJsonStr(item, "workload");
        r.vus = extractJsonInt(item, "vus");
        r.warmupIters = extractJsonInt(item, "warmupIters");
        r.measureIters = extractJsonInt(item, "measureIters");
        r.totalOps = extractJsonInt(item, "totalOps");
        r.opsPerSec = extractJsonInt(item, "opsPerSec");
        r.p50Ns = extractJsonInt(item, "p50Ns");
        r.p95Ns = extractJsonInt(item, "p95Ns");
        r.p99Ns = extractJsonInt(item, "p99Ns");
        r.p9999Ns = extractJsonInt(item, "p9999Ns");
        r.allocBytesPerOp = extractJsonInt(item, "allocBytesPerOp");
        r.blackholeChecksum = extractJsonInt(item, "blackholeChecksum");
        if (!r.workload.empty() && r.vus > 0) {
            rowsOut[{r.workload, r.vus}] = r;
        }
        cur = cb + 1;
    }
    return !rowsOut.empty();
}

std::string runCommandCapture(const std::string& cmd, int& exitCodeOut) {
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) {
        exitCodeOut = -1;
        return "";
    }
    std::string out;
    char buf[4096];
    while (std::fgets(buf, sizeof(buf), pipe) != nullptr) {
        out += buf;
    }
    int st = pclose(pipe);
    exitCodeOut = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    return out;
}

// Independent C++20 hardware cache-line false-sharing probe (+ optional perf_event_open)
struct alignas(64) AlignedCounter64 {
    std::atomic<uint64_t> v{0};
    uint64_t pad[7]{0, 0, 0, 0, 0, 0, 0};
};
static_assert(sizeof(AlignedCounter64) == 64, "AlignedCounter64 must be 64 bytes");
static_assert(alignof(AlignedCounter64) == 64, "AlignedCounter64 must be 64-byte aligned");

struct FalseSharingProbeResult {
    int64_t packedNs = 0;
    int64_t aligned64Ns = 0;
    bool perfHardwareAvailable = false;
    uint64_t packedCacheMisses = 0;
    uint64_t alignedCacheMisses = 0;
};

int openPerfCacheMissCounter() {
    perf_event_attr pe{};
    pe.type = PERF_TYPE_HARDWARE;
    pe.size = sizeof(perf_event_attr);
    pe.config = PERF_COUNT_HW_CACHE_MISSES;
    pe.disabled = 1;
    pe.exclude_kernel = 1;
    pe.exclude_hv = 1;
    long fd = syscall(SYS_perf_event_open, &pe, 0, -1, -1, 0);
    return (fd >= 0) ? static_cast<int>(fd) : -1;
}

FalseSharingProbeResult runHardwareFalseSharingProbe() {
    constexpr int kThreads = 8;
    constexpr int kIters = 250000;
    FalseSharingProbeResult res{};

    alignas(64) std::array<std::atomic<uint64_t>, kThreads> packed{};
    alignas(64) std::array<AlignedCounter64, kThreads> isolated{};

    int perfFd = openPerfCacheMissCounter();
    if (perfFd >= 0) {
        res.perfHardwareAvailable = true;
        ioctl(perfFd, PERF_EVENT_IOC_RESET, 0);
        ioctl(perfFd, PERF_EVENT_IOC_ENABLE, 0);
    }
    auto t0 = std::chrono::steady_clock::now();
    {
        std::vector<std::thread> ts;
        ts.reserve(kThreads);
        for (int t = 0; t < kThreads; ++t) {
            ts.emplace_back([&, t]() {
                for (int i = 0; i < kIters; ++i) {
                    packed[t].fetch_add(1, std::memory_order_relaxed);
                }
            });
        }
        for (auto& th : ts) th.join();
    }
    auto t1 = std::chrono::steady_clock::now();
    if (perfFd >= 0) {
        ioctl(perfFd, PERF_EVENT_IOC_DISABLE, 0);
        uint64_t val = 0;
        if (read(perfFd, &val, sizeof(val)) == sizeof(val)) res.packedCacheMisses = val;
        ioctl(perfFd, PERF_EVENT_IOC_RESET, 0);
        ioctl(perfFd, PERF_EVENT_IOC_ENABLE, 0);
    }
    auto t2 = std::chrono::steady_clock::now();
    {
        std::vector<std::thread> ts;
        ts.reserve(kThreads);
        for (int t = 0; t < kThreads; ++t) {
            ts.emplace_back([&, t]() {
                for (int i = 0; i < kIters; ++i) {
                    isolated[t].v.fetch_add(1, std::memory_order_relaxed);
                }
            });
        }
        for (auto& th : ts) th.join();
    }
    auto t3 = std::chrono::steady_clock::now();
    if (perfFd >= 0) {
        ioctl(perfFd, PERF_EVENT_IOC_DISABLE, 0);
        uint64_t val = 0;
        if (read(perfFd, &val, sizeof(val)) == sizeof(val)) res.alignedCacheMisses = val;
        close(perfFd);
    }

    res.packedNs = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
    res.aligned64Ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t3 - t2).count();
    return res;
}

} // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--self-test-mutants") == 0) {
            return runSelfTestMutants();
        }
    }

    static_assert(sizeof(c11_jmh_abi::TestudoVuSlot64) == 64, "C11 TestudoVuSlot64 sizeof must be 64");
    static_assert(alignof(c11_jmh_abi::TestudoVuSlot64) == 64, "C11 TestudoVuSlot64 alignof must be 64");

    // 1. 5,000-vector differential fuzz check against clean-room C++20 reference
    std::mt19937_64 rng(0xAE615239ULL);
    const int kVectors = 5000;
    for (int i = 0; i < kVectors; ++i) {
        int64_t slotB = (i % 4 == 0) ? 64 : static_cast<int64_t>((rng() % 256) - 32);
        int64_t alignB = (i % 4 == 0) ? 64 : static_cast<int64_t>((rng() % 256) - 32);
        int64_t strideB = (i % 3 == 0) ? static_cast<int64_t>((rng() % 8 + 1) * 64) : static_cast<int64_t>(rng() % 512);
        int64_t vus = static_cast<int64_t>((rng() % 1024) - 8);
        if (c11_jmh_abi::testudo_jmh_verify_cacheline_slot_layout(slotB, alignB, strideB, vus) !=
            refVerifyCachelineLayout(slotB, alignB, strideB, vus)) {
            std::cerr << "[FAIL] Differential mismatch on testudo_jmh_verify_cacheline_slot_layout at vector " << i << "\n";
            return 1;
        }

        int64_t w = static_cast<int64_t>((rng() % 12) - 2);
        int64_t m = static_cast<int64_t>((rng() % 16) - 2);
        int64_t ops = static_cast<int64_t>((rng() % 100000) - 50);
        int64_t bh = static_cast<int64_t>(rng() % 3);
        int64_t p50 = static_cast<int64_t>((rng() % 500) - 10);
        int64_t p95 = p50 + static_cast<int64_t>((rng() % 500) - 50);
        int64_t p99 = p95 + static_cast<int64_t>((rng() % 500) - 50);
        int64_t p9999 = p99 + static_cast<int64_t>((rng() % 500) - 50);
        if (c11_jmh_abi::testudo_jmh_verify_benchmark_harness_integrity(w, m, ops, bh, p50, p95, p99, p9999) !=
            refVerifyHarnessIntegrity(w, m, ops, bh, p50, p95, p99, p9999)) {
            std::cerr << "[FAIL] Differential mismatch on testudo_jmh_verify_benchmark_harness_integrity at vector " << i << "\n";
            return 1;
        }

        int64_t d1 = static_cast<int64_t>(rng() & 0x7fffffffULL);
        int64_t d2 = (i % 2 == 0) ? d1 : static_cast<int64_t>(rng() & 0x7fffffffULL);
        int64_t jOps = static_cast<int64_t>((rng() % 50000000) - 100);
        int64_t tOps = static_cast<int64_t>((rng() % 500000000) - 100);
        int64_t jAl = static_cast<int64_t>((rng() % 2048) - 10);
        int64_t tAl = static_cast<int64_t>((rng() % 2048) - 10);
        if (c11_jmh_abi::testudo_jmh_evaluate_contention_advantage_gate(d1, d2, jOps, tOps, jAl, tAl) !=
            refEvaluateContentionGate(d1, d2, jOps, tOps, jAl, tAl)) {
            std::cerr << "[FAIL] Differential mismatch on testudo_jmh_evaluate_contention_advantage_gate at vector " << i << "\n";
            return 1;
        }
    }

    // 2. Verify compiled WASM module exports
    std::string wasmSha;
    if (!verifyWasmArtifact("src/aegis/testudo_jmh_microbench_gate_kernel.wasm", wasmSha) &&
        !verifyWasmArtifact("packages/testudo-jmx/src/aegis/testudo_jmh_microbench_gate_kernel.wasm", wasmSha)) {
        std::cerr << "[FAIL] Missing or invalid WASM artifact testudo_jmh_microbench_gate_kernel.wasm\n";
        return 1;
    }

    // 3. Determine package working directory and run OpenJDK 27 + Go micro-benchmarks
    const std::string pkgDir = (access("bench/jmh/JMeterVariablesJmhEquivalenceBench.java", R_OK) == 0)
        ? "."
        : "packages/testudo-jmx";

    int javacRc = 0;
    (void)runCommandCapture(
        "mkdir -p \"" + pkgDir + "/bin/jmh-equiv\" && javac -d \"" + pkgDir + "/bin/jmh-equiv\" \"" +
        pkgDir + "/bench/jmh/JMeterVariablesJmhEquivalenceBench.java\" 2>&1",
        javacRc);
    if (javacRc != 0) {
        std::cerr << "[FAIL] OpenJDK javac compilation failed\n";
        return 1;
    }

    int javaRc = 0;
    std::string javaOut = runCommandCapture(
        "java -Xms256m -Xmx512m -XX:+UseG1GC -cp \"" + pkgDir +
        "/bin/jmh-equiv\" JMeterVariablesJmhEquivalenceBench --quick-oracle",
        javaRc);
    if (javaRc != 0) {
        std::cerr << "[FAIL] OpenJDK JMeterVariablesJmhEquivalenceBench execution failed\n";
        return 1;
    }

    int goRc = 0;
    std::string goOut = runCommandCapture(
        "\"" + pkgDir + "/bin/testudo-jmx\" --bench-jmh-json 2>&1",
        goRc);
    if (goRc != 0) {
        std::cerr << "[FAIL] Native bin/testudo-jmx --bench-jmh-json failed\n";
        return 1;
    }

    size_t marker = goOut.find("TESTUDO_JMH_JSON:");
    if (marker == std::string::npos) {
        std::cerr << "[FAIL] Missing TESTUDO_JMH_JSON payload from Go benchmark runner\n";
        return 1;
    }
    size_t lineEnd = goOut.find('\n', marker);
    std::string goJson = goOut.substr(marker + 17, (lineEnd == std::string::npos) ? std::string::npos : (lineEnd - (marker + 17)));

    std::string javaSha, goSha;
    int64_t javaDigest = 0, goDigest = 0;
    std::map<std::pair<std::string, int64_t>, ParsedBenchRow> javaRows, goRows;
    if (!parseSuiteJson(javaOut, javaSha, javaDigest, javaRows) ||
        !parseSuiteJson(goJson, goSha, goDigest, goRows)) {
        std::cerr << "[FAIL] Malformed JSON output from OpenJDK or Go benchmark harness\n";
        return 1;
    }

    // 3-Way SHA-256 semantic equivalence check (OpenSSL C++20 == OpenJDK 27 == Go)
    const std::string cppExpectedSha = computeExpectedCanonicalSemanticSha256();
    const int64_t cppExpectedDigest = parseDigestPositiveI64(cppExpectedSha);
    if (javaSha != cppExpectedSha || goSha != cppExpectedSha ||
        javaDigest != cppExpectedDigest || goDigest != cppExpectedDigest) {
        std::cerr << "[FAIL] 3-way semantic SHA-256 mismatch: cpp=" << cppExpectedSha
                  << " java=" << javaSha << " go=" << goSha << "\n";
        return 1;
    }

    // Verify 64B cache-line geometry emitted by Go runtime
    int64_t slotBytes = extractJsonInt(goJson, "slotBytes");
    int64_t alignBytes = extractJsonInt(goJson, "alignBytes");
    int64_t strideBytes = extractJsonInt(goJson, "strideBytes");
    if (c11_jmh_abi::testudo_jmh_verify_cacheline_slot_layout(slotBytes, alignBytes, strideBytes, 256) != 1) {
        std::cerr << "[FAIL] Go AlignedVuSlot64 failed 64B cache-line isolation gate\n";
        return 1;
    }

    // Verify harness integrity across all measured rows
    for (const auto& kv : javaRows) {
        const auto& r = kv.second;
        int64_t bhOk = (r.blackholeChecksum != 0) ? 1 : 0;
        if (c11_jmh_abi::testudo_jmh_verify_benchmark_harness_integrity(
                r.warmupIters, r.measureIters, r.totalOps, bhOk,
                r.p50Ns, r.p95Ns, r.p99Ns, r.p9999Ns) != 1) {
            std::cerr << "[FAIL] Java row failed harness integrity gate: " << r.workload << " vus=" << r.vus << "\n";
            return 1;
        }
    }
    for (const auto& kv : goRows) {
        const auto& r = kv.second;
        int64_t bhOk = (r.blackholeChecksum != 0) ? 1 : 0;
        if (c11_jmh_abi::testudo_jmh_verify_benchmark_harness_integrity(
                r.warmupIters, r.measureIters, r.totalOps, bhOk,
                r.p50Ns, r.p95Ns, r.p99Ns, r.p9999Ns) != 1) {
            std::cerr << "[FAIL] Go row failed harness integrity gate: " << r.workload << " vus=" << r.vus << "\n";
            return 1;
        }
    }

    // Verify head-to-head contention advantage across all 3 workloads at 64 and 256 VUs
    const char* kWorkloads[3] = {
        "W1_PropertiesContention",
        "W2_VUVariablesAndFalseSharing64B",
        "W3_CompoundTemplateEval"
    };
    const int64_t kContendedVus[2] = {64, 256};
    for (const char* wl : kWorkloads) {
        for (int64_t vus : kContendedVus) {
            const auto& jr = javaRows[{wl, vus}];
            const auto& gr = goRows[{wl, vus}];
            int64_t tier = c11_jmh_abi::testudo_jmh_evaluate_contention_advantage_gate(
                javaDigest, goDigest, jr.opsPerSec, gr.opsPerSec, jr.allocBytesPerOp, gr.allocBytesPerOp);
            if (tier < 1) {
                std::cerr << "[FAIL] Contention advantage gate failed on " << wl << " @ " << vus
                          << " VUs (code=" << tier << ", jvmOps=" << jr.opsPerSec
                          << ", testudoOps=" << gr.opsPerSec
                          << ", jvmAlloc=" << jr.allocBytesPerOp
                          << ", testudoAlloc=" << gr.allocBytesPerOp << ")\n";
                return 1;
            }
        }
    }

    // 4. Independent C++20 hardware false-sharing probe
    FalseSharingProbeResult fsProbe = runHardwareFalseSharingProbe();

    std::string transcriptPreimage = javaOut + "\n" + goJson + "\n" + wasmSha;
    std::string receiptSha = sha256Hex(transcriptPreimage.data(), transcriptPreimage.size());

    const auto& jW3 = javaRows[{"W3_CompoundTemplateEval", 256}];
    const auto& gW3 = goRows[{"W3_CompoundTemplateEval", 256}];
    double w3Speedup = static_cast<double>(gW3.opsPerSec) / static_cast<double>(std::max<int64_t>(1, jW3.opsPerSec));

    std::cout << "{\"ok\":true,\"oracle\":\"testudo-jmh-arch30-oracle\",\"spec\":\"SPEC-TESTUDO-JMH-MICROBENCH-01\","
              << "\"vectors\":" << kVectors
              << ",\"semanticSha256\":\"" << cppExpectedSha << "\""
              << ",\"wasmSha256\":\"" << wasmSha.substr(0, 16) << "\""
              << ",\"w3Speedup256Vus\":" << w3Speedup
              << ",\"jvmW3OpsPerSec256Vus\":" << jW3.opsPerSec
              << ",\"testudoW3OpsPerSec256Vus\":" << gW3.opsPerSec
              << ",\"jvmW3AllocBytesPerOp\":" << jW3.allocBytesPerOp
              << ",\"testudoW3AllocBytesPerOp\":" << gW3.allocBytesPerOp
              << ",\"cppFalseSharingPackedNs\":" << fsProbe.packedNs
              << ",\"cppAligned64Ns\":" << fsProbe.aligned64Ns
              << ",\"perfHwAvailable\":" << (fsProbe.perfHardwareAvailable ? "true" : "false")
              << ",\"receiptSha256\":\"" << receiptSha.substr(0, 16) << "\"}\n";
    return 0;
}
