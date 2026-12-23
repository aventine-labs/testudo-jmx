// @doc_ref: SPEC-TESTUDO-GC-SAFEPOINT-01 | @work_order: AL-DEV-240
// ==============================================================================
// ZERO-SHARED-CODE C++20 ASan+UBSan + OpenSSL ARCH-30 GC/SAFEPOINT ORACLE
// Binary: packages/testudo-jmx/bin/testudo-gc-safepoint-arch30-oracle
// Strict Rule 6: Zero em-dashes and zero en-dashes across all source and comments.
// ==============================================================================

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <openssl/evp.h>

namespace c11_gc_abi {
#include "../src/aegis/testudo_gc_safepoint_gate_kernel_c11.h"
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

// Clean-room C++20 reference implementations (zero shared code with .aeg or pkg/bench)
int64_t refVerifyMockSutIsolation(int64_t reqs, int64_t errs, int64_t p50Us) {
    if (reqs < 1000 || errs != 0) return -9670;
    if (p50Us < 1 || p50Us > 5000) return -9671;
    return 1;
}

int64_t refVerifySafepointLogTelemetry(
    int64_t logBytes, int64_t spEvents, int64_t maxAtNs, int64_t maxTotNs,
    int64_t jvmRss, int64_t goRss, int64_t jvmThr, int64_t goThr) {
    if (logBytes < 1 || spEvents < 1) return -9672;
    if (maxAtNs < 0 || maxTotNs < 1 || maxTotNs < maxAtNs) return -9673;
    if (jvmRss < 1 || goRss < 1 || jvmThr < 1 || goThr < 1) return -9674;
    return 1;
}

int64_t refEvaluateBreakingPointAdvantage(
    int64_t jvmRss, int64_t goRss, int64_t jvmThr, int64_t goThr,
    int64_t jvmCtxt, int64_t goCtxt, int64_t jvmP99, int64_t goP99) {
    if (goRss < 1 || jvmRss <= goRss) return -9675;
    if (goThr < 1 || jvmThr <= goThr) return -9676;
    if (goCtxt < 0 || jvmCtxt <= goCtxt) return -9677;
    if (goP99 < 1 || jvmP99 < goP99) return -9678;
    if (jvmRss >= goRss * 10) return 10;
    if (jvmRss >= goRss * 5) return 5;
    if (jvmRss >= goRss * 2) return 2;
    return 1;
}

int runSelfTestMutants() {
    int killed = 0;

    // M-GC1: Incomplete mock run (<1000 reqs) or slow mock SUT (>5000 us)
    int64_t rc1a = c11_gc_abi::testudo_gc_verify_mock_sut_isolation_gate(500, 0, 5);
    int64_t rc1b = c11_gc_abi::testudo_gc_verify_mock_sut_isolation_gate(30000, 0, 9000);
    if (rc1a == -9670 && rc1b == -9671) {
        std::cout << "[MUTANT KILLED] M-GC1 (mock reqs<1000 -> " << rc1a << ", slow mock p50 -> " << rc1b << ")\n";
        ++killed;
    }

    // M-GC2: Empty jmeter_gc.log (safepoint_events=0) or inverted safepoint total < at_safepoint
    int64_t rc2a = c11_gc_abi::testudo_gc_verify_safepoint_log_telemetry_gate(0, 0, 0, 0, 180000, 30000, 400, 48);
    int64_t rc2b = c11_gc_abi::testudo_gc_verify_safepoint_log_telemetry_gate(1024, 5, 4000000, 2000000, 180000, 30000, 400, 48);
    if (rc2a == -9672 && rc2b == -9673) {
        std::cout << "[MUTANT KILLED] M-GC2 (empty gc log -> " << rc2a << ", inverted safepoint total -> " << rc2b << ")\n";
        ++killed;
    }

    // M-GC3: Missing /proc/$PID/status VmRSS or OS thread telemetry
    int64_t rc3 = c11_gc_abi::testudo_gc_verify_safepoint_log_telemetry_gate(4096, 6, 2000000, 3000000, 0, 30000, 400, 0);
    if (rc3 == -9674) {
        std::cout << "[MUTANT KILLED] M-GC3 (invalid /proc VmRSS/Threads=0) -> " << rc3 << "\n";
        ++killed;
    }

    // M-GC4: RSS regression or 1:1 thread count bloat
    int64_t rc4a = c11_gc_abi::testudo_gc_evaluate_breaking_point_advantage_gate(
        100000, 100000, 400, 48, 60000, 30000, 15000000, 1000000);
    int64_t rc4b = c11_gc_abi::testudo_gc_evaluate_breaking_point_advantage_gate(
        180000, 30000, 48, 48, 60000, 30000, 15000000, 1000000);
    if (rc4a == -9675 && rc4b == -9676) {
        std::cout << "[MUTANT KILLED] M-GC4 (RSS bloat -> " << rc4a << ", thread count bloat -> " << rc4b << ")\n";
        ++killed;
    }

    // M-GC5: OS context-switch bloat or p99 tail-latency regression
    int64_t rc5a = c11_gc_abi::testudo_gc_evaluate_breaking_point_advantage_gate(
        180000, 30000, 400, 48, 30000, 35000, 15000000, 1000000);
    int64_t rc5b = c11_gc_abi::testudo_gc_evaluate_breaking_point_advantage_gate(
        180000, 30000, 400, 48, 60000, 30000, 1000000, 2000000);
    if (rc5a == -9677 && rc5b == -9678) {
        std::cout << "[MUTANT KILLED] M-GC5 (ctxt-switch regression -> " << rc5a << ", p99 regression -> " << rc5b << ")\n";
        ++killed;
    }

    if (killed != 5) {
        std::cerr << "[ARCH-30 MUTANT GATE FAIL] Expected 5/5 mutants killed, got " << killed << "\n";
        return 1;
    }
    std::cout << "[ARCH-30 MUTANT GATE PASS] Killed 5/5 mutants (M-GC1..M-GC5) fail-closed.\n";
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
        "testudo_gc_verify_mock_sut_isolation_gate_spec",
        "testudo_gc_verify_mock_sut_isolation_gate",
        "testudo_gc_verify_safepoint_log_telemetry_gate_spec",
        "testudo_gc_verify_safepoint_log_telemetry_gate",
        "testudo_gc_evaluate_breaking_point_advantage_gate_spec",
        "testudo_gc_evaluate_breaking_point_advantage_gate"
    };
    for (const char* sym : kExports) {
        if (bytes.find(sym) == std::string::npos) return false;
    }
    wasmShaOut = sha256Hex(bytes.data(), bytes.size());
    return true;
}

// Independent C++20 parser for OpenJDK Unified Logging jmeter_gc.log
struct CppGcLogStats {
    int64_t logBytes = 0;
    int64_t safepointEvents = 0;
    int64_t gcPauseEvents = 0;
    int64_t maxAtSafepointNs = 0;
    int64_t maxSafepointTotalNs = 0;
};

int64_t parseDigitsAfter(const std::string& line, const char* token) {
    size_t pos = line.find(token);
    if (pos == std::string::npos) return 0;
    pos += std::strlen(token);
    while (pos < line.size() && line[pos] == ' ') ++pos;
    return std::strtoll(line.c_str() + pos, nullptr, 10);
}

bool parseJvmGcLogCpp(const std::string& path, CppGcLogStats& out) {
    struct stat st{};
    if (stat(path.c_str(), &st) != 0) return false;
    out.logBytes = static_cast<int64_t>(st.st_size);

    std::ifstream ifs(path);
    if (!ifs) return false;
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.find("Safepoint \"") != std::string::npos && line.find("Total:") != std::string::npos) {
            ++out.safepointEvents;
            int64_t atNs = parseDigitsAfter(line, "At safepoint:");
            int64_t totNs = parseDigitsAfter(line, "Total:");
            if (atNs > out.maxAtSafepointNs) out.maxAtSafepointNs = atNs;
            if (totNs > out.maxSafepointTotalNs) out.maxSafepointTotalNs = totNs;
        } else if (line.find("] GC(") != std::string::npos && line.find("Pause ") != std::string::npos) {
            size_t end = line.find_last_not_of(" \t\r\n");
            if (end != std::string::npos && end >= 1 && line[end - 1] == 'm' && line[end] == 's') {
                ++out.gcPauseEvents;
            }
        }
    }
    return true;
}

int64_t extractJsonIntInSection(const std::string& json, const std::string& sectionKey, const std::string& fieldKey) {
    size_t secPos = sectionKey.empty() ? 0 : json.find("\"" + sectionKey + "\":{");
    if (secPos == std::string::npos) return 0;
    std::string pat = "\"" + fieldKey + "\":";
    size_t pos = json.find(pat, secPos);
    if (pos == std::string::npos) return 0;
    pos += pat.size();
    while (pos < json.size() && json[pos] == ' ') ++pos;
    return std::strtoll(json.c_str() + pos, nullptr, 10);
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

} // namespace

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--self-test-mutants") == 0) {
            return runSelfTestMutants();
        }
    }

    static_assert(sizeof(c11_gc_abi::TestudoGcSafepointAuditFrame64) == 64, "AuditFrame64 sizeof must be 64");
    static_assert(alignof(c11_gc_abi::TestudoGcSafepointAuditFrame64) == 64, "AuditFrame64 alignof must be 64");

    // 1. 5,000-vector differential fuzz check
    std::mt19937_64 rng(0xAE615240ULL);
    const int kVectors = 5000;
    for (int i = 0; i < kVectors; ++i) {
        int64_t reqs = static_cast<int64_t>((rng() % 50000) - 200);
        int64_t errs = (i % 3 == 0) ? 0 : static_cast<int64_t>(rng() % 5);
        int64_t p50Us = static_cast<int64_t>((rng() % 8000) - 10);
        if (c11_gc_abi::testudo_gc_verify_mock_sut_isolation_gate(reqs, errs, p50Us) !=
            refVerifyMockSutIsolation(reqs, errs, p50Us)) {
            std::cerr << "[FAIL] Differential mismatch on testudo_gc_verify_mock_sut_isolation_gate at " << i << "\n";
            return 1;
        }

        int64_t logB = static_cast<int64_t>((rng() % 32768) - 16);
        int64_t spEv = static_cast<int64_t>((rng() % 20) - 2);
        int64_t maxAt = static_cast<int64_t>((rng() % 5000000) - 100);
        int64_t maxTot = maxAt + static_cast<int64_t>((rng() % 2000000) - 500000);
        int64_t jRss = static_cast<int64_t>((rng() % 300000) - 50);
        int64_t gRss = static_cast<int64_t>((rng() % 60000) - 50);
        int64_t jThr = static_cast<int64_t>((rng() % 600) - 5);
        int64_t gThr = static_cast<int64_t>((rng() % 80) - 5);

        if (c11_gc_abi::testudo_gc_verify_safepoint_log_telemetry_gate(
                logB, spEv, maxAt, maxTot, jRss, gRss, jThr, gThr) !=
            refVerifySafepointLogTelemetry(logB, spEv, maxAt, maxTot, jRss, gRss, jThr, gThr)) {
            std::cerr << "[FAIL] Differential mismatch on testudo_gc_verify_safepoint_log_telemetry_gate at " << i << "\n";
            return 1;
        }

        int64_t jCtxt = static_cast<int64_t>((rng() % 100000) - 20);
        int64_t gCtxt = static_cast<int64_t>((rng() % 60000) - 20);
        int64_t jP99 = static_cast<int64_t>((rng() % 25000000) - 50);
        int64_t gP99 = static_cast<int64_t>((rng() % 5000000) - 50);

        if (c11_gc_abi::testudo_gc_evaluate_breaking_point_advantage_gate(
                jRss, gRss, jThr, gThr, jCtxt, gCtxt, jP99, gP99) !=
            refEvaluateBreakingPointAdvantage(jRss, gRss, jThr, gThr, jCtxt, gCtxt, jP99, gP99)) {
            std::cerr << "[FAIL] Differential mismatch on testudo_gc_evaluate_breaking_point_advantage_gate at " << i << "\n";
            return 1;
        }
    }

    // 2. Verify WASM module
    std::string wasmSha;
    if (!verifyWasmArtifact("src/aegis/testudo_gc_safepoint_gate_kernel.wasm", wasmSha) &&
        !verifyWasmArtifact("packages/testudo-jmx/src/aegis/testudo_gc_safepoint_gate_kernel.wasm", wasmSha)) {
        std::cerr << "[FAIL] Missing or invalid WASM artifact testudo_gc_safepoint_gate_kernel.wasm\n";
        return 1;
    }

    // 3. Execute live head-to-head OpenJDK 27 -Xlog:gc*,safepoint vs Testudo-JMX run
    const std::string pkgDir = (access("bench/gc/JMeterGcSafepointBreakingPointSim.java", R_OK) == 0)
        ? "."
        : "packages/testudo-jmx";
    const std::string gcLogPath = "/tmp/testudo_arch30_jmeter_gc_" + std::to_string(getpid()) + ".log";

    int goRc = 0;
    std::string goOut = runCommandCapture(
        "\"" + pkgDir + "/bin/testudo-jmx\" --bench-gc-safepoint-json \"" + gcLogPath + "\" 2>&1",
        goRc);
    if (goRc != 0) {
        unlink(gcLogPath.c_str());
        std::cerr << "[FAIL] Native bin/testudo-jmx --bench-gc-safepoint-json failed:\n" << goOut << "\n";
        return 1;
    }

    size_t marker = goOut.find("TESTUDO_GC_JSON:");
    if (marker == std::string::npos) {
        unlink(gcLogPath.c_str());
        std::cerr << "[FAIL] Missing TESTUDO_GC_JSON output line\n";
        return 1;
    }
    size_t lineEnd = goOut.find('\n', marker);
    std::string gcJson = goOut.substr(marker + 16, (lineEnd == std::string::npos) ? std::string::npos : (lineEnd - (marker + 16)));

    // 4. Independent C++20 cross-parse of jmeter_gc.log
    CppGcLogStats cppGc{};
    bool parsedOk = parseJvmGcLogCpp(gcLogPath, cppGc);
    unlink(gcLogPath.c_str());
    if (!parsedOk) {
        std::cerr << "[FAIL] Independent C++20 parseJvmGcLogCpp failed\n";
        return 1;
    }

    int64_t goLogBytes = extractJsonIntInSection(gcJson, "gcSummary", "logBytes");
    int64_t goSpEvents = extractJsonIntInSection(gcJson, "gcSummary", "safepointEvents");
    int64_t goGcEvents = extractJsonIntInSection(gcJson, "gcSummary", "gcPauseEvents");
    int64_t goMaxAtNs = extractJsonIntInSection(gcJson, "gcSummary", "maxAtSafepointNs");
    int64_t goMaxTotNs = extractJsonIntInSection(gcJson, "gcSummary", "maxSafepointTotalNs");

    if (cppGc.logBytes != goLogBytes || cppGc.safepointEvents != goSpEvents ||
        cppGc.gcPauseEvents != goGcEvents || cppGc.maxAtSafepointNs != goMaxAtNs ||
        cppGc.maxSafepointTotalNs != goMaxTotNs) {
        std::cerr << "[FAIL] C++20 vs Go jmeter_gc.log cross-parser mismatch\n";
        return 1;
    }

    int64_t mockReqsGo = extractJsonIntInSection(gcJson, "", "mockReqsGo");
    int64_t mockErrors = extractJsonIntInSection(gcJson, "", "mockErrors");
    int64_t mockP50Us = extractJsonIntInSection(gcJson, "", "mockP50Us");

    int64_t jvmRss = extractJsonIntInSection(gcJson, "jvmMetrics", "vmRssKb");
    int64_t jvmThr = extractJsonIntInSection(gcJson, "jvmMetrics", "osThreads");
    int64_t jvmCtxt = extractJsonIntInSection(gcJson, "jvmMetrics", "ctxtSwitches");
    int64_t jvmP99 = extractJsonIntInSection(gcJson, "jvmMetrics", "p99Ns");

    int64_t goRss = extractJsonIntInSection(gcJson, "testudoMetrics", "vmRssKb");
    int64_t goThr = extractJsonIntInSection(gcJson, "testudoMetrics", "osThreads");
    int64_t goCtxt = extractJsonIntInSection(gcJson, "testudoMetrics", "ctxtSwitches");
    int64_t goP99 = extractJsonIntInSection(gcJson, "testudoMetrics", "p99Ns");

    int64_t g1 = c11_gc_abi::testudo_gc_verify_mock_sut_isolation_gate(mockReqsGo, mockErrors, mockP50Us);
    int64_t g2 = c11_gc_abi::testudo_gc_verify_safepoint_log_telemetry_gate(
        cppGc.logBytes, cppGc.safepointEvents, cppGc.maxAtSafepointNs, cppGc.maxSafepointTotalNs,
        jvmRss, goRss, jvmThr, goThr);
    int64_t g3 = c11_gc_abi::testudo_gc_evaluate_breaking_point_advantage_gate(
        jvmRss, goRss, jvmThr, goThr, jvmCtxt, goCtxt, jvmP99, goP99);

    if (g1 != 1 || g2 != 1 || g3 < 1) {
        std::cerr << "[FAIL] Formal gate failure: g1=" << g1 << " g2=" << g2 << " g3=" << g3 << "\n";
        return 1;
    }

    std::string receiptSha = sha256Hex(gcJson.data(), gcJson.size());
    std::cout << "{\"ok\":true,\"oracle\":\"testudo-gc-safepoint-arch30-oracle\",\"spec\":\"SPEC-TESTUDO-GC-SAFEPOINT-01\","
              << "\"vectors\":" << kVectors
              << ",\"mockP50Us\":" << mockP50Us
              << ",\"safepointEvents\":" << cppGc.safepointEvents
              << ",\"maxSafepointTotalNs\":" << cppGc.maxSafepointTotalNs
              << ",\"jvmRssKb\":" << jvmRss
              << ",\"testudoRssKb\":" << goRss
              << ",\"jvmThreads\":" << jvmThr
              << ",\"testudoThreads\":" << goThr
              << ",\"jvmCtxtSwitches\":" << jvmCtxt
              << ",\"testudoCtxtSwitches\":" << goCtxt
              << ",\"jvmP99Ns\":" << jvmP99
              << ",\"testudoP99Ns\":" << goP99
              << ",\"rssReductionTier\":" << g3
              << ",\"wasmSha256\":\"" << wasmSha.substr(0, 16) << "\""
              << ",\"receiptSha256\":\"" << receiptSha.substr(0, 16) << "\"}\n";
    return 0;
}
