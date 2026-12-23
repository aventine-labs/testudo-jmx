// ==============================================================================
// TESTUDO-JMX ARCH-30 ZERO-SHARED-CODE C++20 FALSIFICATION ORACLE (AL-DEV-238)
// File: packages/testudo-jmx/test/testudo_jmx_arch30_oracle.cpp
//
// Wave 3B (CAP-JMETER-COMPONENT-STRESS / AL-DEV-238):
//   - 5,000 deterministic SplitMix64 differential vectors across C++20 + C11 ABIs
//   - WebAssembly (.wasm) magic header + LEB128 export table verification
//   - OpenSSL EVP_sha256() cryptographic receipt digesting (-lcrypto)
//   - Real C++20 POSIX TCP loopback HTTP/1.1 keep-alive server on ephemeral port
//     serving HTML (RegexExtractor), XML (BoundaryExtractor), and JSON
//     (JSONPostProcessor + LoopController + CSVDataSet + ResponseAssertion)
//   - Black-box CLI execution of bin/testudo-jmx against templated BatchTestLocal.jmx
//     and 100-VU ThreadGroup stress plan, parsing JTL + precision CSV + CLI summary
//   - --self-test-mutants mode killing 5/5 mutants (M-JM1..M-JM5)
//
// ARCH-30 Zero-Shared-Header Compliance:
//   Standard C++20, POSIX socket/process, and OpenSSL includes are placed
//   strictly BEFORE the Z3-proven Aegis C++20 and C11 headers. Zero headers
//   from packages/testudo-jmx/pkg/ are shared.
//
// Strict Rule 6: Zero em-dashes and zero en-dashes across all source and output.
// ==============================================================================

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <openssl/evp.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/aegis/testudo_jmeter_component_stress_gate_kernel.hpp"

namespace c11_tjmx_abi {
#include "../src/aegis/testudo_jmeter_component_stress_gate_kernel_c11.h"
}  // namespace c11_tjmx_abi

namespace {

namespace fs = std::filesystem;

static_assert(sizeof(Aegis::Quant::TjmxComponentStressAuditFrame64) == 64,
              "C++20 TjmxComponentStressAuditFrame64 must be 64 bytes");
static_assert(sizeof(c11_tjmx_abi::TjmxComponentStressAuditFrame64) == 64,
              "C11 TjmxComponentStressAuditFrame64 must be 64 bytes");

constexpr uint32_t kAuditFrameMagic = 0x544A4D58u;  // "TJMX"
constexpr const char* kExpectedCSRF = "CSRF_BATCH_9001";
constexpr const char* kExpectedTicket = "BOUNDARY_TICKET_7744";
constexpr const char* kExpectedGrant = "JSON_GRANT_5522";

[[noreturn]] void fail_oracle(const std::string& msg) {
  std::fprintf(stderr, "[FAIL] testudo-jmx-arch30-oracle: %s\n", msg.c_str());
  std::exit(1);
}

void require_true(bool cond, const std::string& msg) {
  if (!cond) {
    fail_oracle(msg);
  }
}

// ------------------------------------------------------------------------------
// OpenSSL EVP SHA-256 Digest Helper (-lcrypto)
// ------------------------------------------------------------------------------
struct Sha256Digest {
  std::string hex;
  uint64_t lo64 = 0;
};

Sha256Digest compute_sha256_bytes(const uint8_t* data, size_t len) {
  EVP_MD_CTX* ctx = EVP_MD_CTX_new();
  if (ctx == nullptr) {
    fail_oracle("EVP_MD_CTX_new failed");
  }
  std::array<unsigned char, EVP_MAX_MD_SIZE> md{};
  unsigned int md_len = 0;
  if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1 ||
      EVP_DigestUpdate(ctx, data, len) != 1 ||
      EVP_DigestFinal_ex(ctx, md.data(), &md_len) != 1) {
    EVP_MD_CTX_free(ctx);
    fail_oracle("EVP_sha256 digest computation failed");
  }
  EVP_MD_CTX_free(ctx);
  require_true(md_len == 32u, "SHA-256 output length must be 32 bytes");

  static constexpr char kHex[] = "0123456789abcdef";
  Sha256Digest out{};
  out.hex.reserve(64);
  for (unsigned int i = 0; i < 32u; ++i) {
    out.hex.push_back(kHex[(md[i] >> 4u) & 0x0fu]);
    out.hex.push_back(kHex[md[i] & 0x0fu]);
  }
  uint64_t lo = 0;
  for (unsigned int i = 0; i < 8u; ++i) {
    lo |= (static_cast<uint64_t>(md[i]) << (i * 8u));
  }
  out.lo64 = lo;
  return out;
}

bool read_file_bytes(const fs::path& p, std::vector<uint8_t>& out) {
  std::ifstream ifs(p, std::ios::binary | std::ios::ate);
  if (!ifs) {
    return false;
  }
  const std::streamsize sz = ifs.tellg();
  if (sz < 0) {
    return false;
  }
  ifs.seekg(0, std::ios::beg);
  out.resize(static_cast<size_t>(sz));
  if (sz > 0 && !ifs.read(reinterpret_cast<char*>(out.data()), sz)) {
    return false;
  }
  return true;
}

bool read_file_text(const fs::path& p, std::string& out) {
  std::vector<uint8_t> bytes;
  if (!read_file_bytes(p, bytes)) {
    return false;
  }
  out.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
  return true;
}

bool write_file_text(const fs::path& p, const std::string& content) {
  std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
  if (!ofs) {
    return false;
  }
  if (!content.empty()) {
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
  }
  ofs.flush();
  return static_cast<bool>(ofs);
}

// ------------------------------------------------------------------------------
// Dual-ABI (C++20 + ISO C11) Gate Evaluators + Independent Clean-Room Spec
// ------------------------------------------------------------------------------
int64_t cleanroom_batchtest_gate(int64_t samplers_expected,
                                 int64_t samplers_executed,
                                 int64_t regex_expected,
                                 int64_t regex_ok,
                                 int64_t boundary_expected,
                                 int64_t boundary_ok,
                                 int64_t json_expected,
                                 int64_t json_ok,
                                 int64_t assertions_failed,
                                 int64_t http_errors) {
  if (!(samplers_expected >= 1 && samplers_executed == samplers_expected)) {
    return -9650;
  }
  if (!(regex_ok == regex_expected && boundary_ok == boundary_expected &&
        json_ok == json_expected)) {
    return -9651;
  }
  if (!(assertions_failed == 0 && http_errors == 0)) {
    return -9652;
  }
  return 1;
}

int64_t cleanroom_threadgroup_stress_gate(int64_t vu_target,
                                          int64_t vu_completed,
                                          int64_t dropped_iterations,
                                          int64_t gc_safepoint_stalls,
                                          int64_t p50_ns,
                                          int64_t p95_ns,
                                          int64_t p99_ns,
                                          int64_t p9999_ns) {
  if (!(vu_target >= 100 && vu_target <= 100000 && vu_completed == vu_target)) {
    return -9653;
  }
  if (!(dropped_iterations == 0 && gc_safepoint_stalls == 0)) {
    return -9654;
  }
  if (!(p50_ns > 0 && p50_ns <= p95_ns && p95_ns <= p99_ns &&
        p99_ns <= p9999_ns)) {
    return -9655;
  }
  return 1;
}

int64_t eval_batchtest_gate_dual(int64_t samplers_expected,
                                 int64_t samplers_executed,
                                 int64_t regex_expected,
                                 int64_t regex_ok,
                                 int64_t boundary_expected,
                                 int64_t boundary_ok,
                                 int64_t json_expected,
                                 int64_t json_ok,
                                 int64_t assertions_failed,
                                 int64_t http_errors) {
  const int64_t ref_rc = cleanroom_batchtest_gate(
      samplers_expected, samplers_executed, regex_expected, regex_ok,
      boundary_expected, boundary_ok, json_expected, json_ok, assertions_failed,
      http_errors);
  const int64_t cpp_rc =
      Aegis::Quant::tjmx_verify_batchtest_component_equivalence_gate(
          samplers_expected, samplers_executed, regex_expected, regex_ok,
          boundary_expected, boundary_ok, json_expected, json_ok,
          assertions_failed, http_errors);
  const int64_t cpp_spec_rc =
      Aegis::Quant::tjmx_verify_batchtest_component_equivalence_gate_spec(
          samplers_expected, samplers_executed, regex_expected, regex_ok,
          boundary_expected, boundary_ok, json_expected, json_ok,
          assertions_failed, http_errors);
  const int64_t c11_rc =
      c11_tjmx_abi::tjmx_verify_batchtest_component_equivalence_gate(
          samplers_expected, samplers_executed, regex_expected, regex_ok,
          boundary_expected, boundary_ok, json_expected, json_ok,
          assertions_failed, http_errors);
  const int64_t c11_spec_rc =
      c11_tjmx_abi::tjmx_verify_batchtest_component_equivalence_gate_spec(
          samplers_expected, samplers_executed, regex_expected, regex_ok,
          boundary_expected, boundary_ok, json_expected, json_ok,
          assertions_failed, http_errors);

  if (ref_rc != cpp_rc || cpp_rc != cpp_spec_rc || cpp_rc != c11_rc ||
      cpp_rc != c11_spec_rc) {
    fail_oracle("Dual-ABI drift in tjmx_verify_batchtest_component_equivalence_gate");
  }
  return cpp_rc;
}

int64_t eval_threadgroup_stress_gate_dual(int64_t vu_target,
                                          int64_t vu_completed,
                                          int64_t dropped_iterations,
                                          int64_t gc_safepoint_stalls,
                                          int64_t p50_ns,
                                          int64_t p95_ns,
                                          int64_t p99_ns,
                                          int64_t p9999_ns) {
  const int64_t ref_rc = cleanroom_threadgroup_stress_gate(
      vu_target, vu_completed, dropped_iterations, gc_safepoint_stalls, p50_ns,
      p95_ns, p99_ns, p9999_ns);
  const int64_t cpp_rc = Aegis::Quant::tjmx_verify_threadgroup_stress_gate(
      vu_target, vu_completed, dropped_iterations, gc_safepoint_stalls, p50_ns,
      p95_ns, p99_ns, p9999_ns);
  const int64_t cpp_spec_rc =
      Aegis::Quant::tjmx_verify_threadgroup_stress_gate_spec(
          vu_target, vu_completed, dropped_iterations, gc_safepoint_stalls,
          p50_ns, p95_ns, p99_ns, p9999_ns);
  const int64_t c11_rc = c11_tjmx_abi::tjmx_verify_threadgroup_stress_gate(
      vu_target, vu_completed, dropped_iterations, gc_safepoint_stalls, p50_ns,
      p95_ns, p99_ns, p9999_ns);
  const int64_t c11_spec_rc =
      c11_tjmx_abi::tjmx_verify_threadgroup_stress_gate_spec(
          vu_target, vu_completed, dropped_iterations, gc_safepoint_stalls,
          p50_ns, p95_ns, p99_ns, p9999_ns);

  if (ref_rc != cpp_rc || cpp_rc != cpp_spec_rc || cpp_rc != c11_rc ||
      cpp_rc != c11_spec_rc) {
    fail_oracle("Dual-ABI drift in tjmx_verify_threadgroup_stress_gate");
  }
  return cpp_rc;
}

// ------------------------------------------------------------------------------
// Deterministic SplitMix64 5,000-Vector Differential Fuzz Suite
// ------------------------------------------------------------------------------
uint64_t splitmix64_next(uint64_t& state) {
  state += 0x9e3779b97f4a7c15ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30u)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27u)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31u);
}

void run_5000_differential_vectors() {
  uint64_t seed = 0x238A110C497B3BEEULL;
  int64_t seen_pass_batch = 0;
  int64_t seen_9650 = 0;
  int64_t seen_9651 = 0;
  int64_t seen_9652 = 0;
  int64_t seen_pass_stress = 0;
  int64_t seen_9653 = 0;
  int64_t seen_9654 = 0;
  int64_t seen_9655 = 0;

  for (int i = 0; i < 5000; ++i) {
    const uint64_t r0 = splitmix64_next(seed);
    const uint64_t r1 = splitmix64_next(seed);
    const uint64_t r2 = splitmix64_next(seed);
    const uint64_t r3 = splitmix64_next(seed);

    // Branch-balanced synthesis for BatchTestLocal equivalence gate
    int64_t s_exp = static_cast<int64_t>((r0 % 200ULL) + 1ULL);
    int64_t s_exec = s_exp;
    int64_t rx_exp = static_cast<int64_t>((r1 % 32ULL) + 1ULL);
    int64_t rx_ok = rx_exp;
    int64_t bd_exp = static_cast<int64_t>((r2 % 64ULL) + 1ULL);
    int64_t bd_ok = bd_exp;
    int64_t js_exp = static_cast<int64_t>((r3 % 64ULL) + 1ULL);
    int64_t js_ok = js_exp;
    int64_t a_fail = 0;
    int64_t h_err = 0;

    switch (i % 5) {
      case 0:
        break;
      case 1:
        if ((r0 & 1ULL) != 0ULL) {
          s_exp = -static_cast<int64_t>(r0 % 5ULL);
        } else {
          s_exec = s_exp - 1;
        }
        break;
      case 2:
        if ((r1 % 3ULL) == 0ULL) {
          rx_ok -= 1;
        } else if ((r1 % 3ULL) == 1ULL) {
          bd_ok += 1;
        } else {
          js_ok -= 1;
        }
        break;
      case 3:
        if ((r2 & 1ULL) != 0ULL) {
          a_fail = static_cast<int64_t>((r2 % 7ULL) + 1ULL);
        } else {
          h_err = static_cast<int64_t>((r2 % 7ULL) + 1ULL);
        }
        break;
      default:
        s_exp = static_cast<int64_t>(r0 % 500ULL) - 10;
        s_exec = static_cast<int64_t>(r1 % 500ULL) - 10;
        a_fail = static_cast<int64_t>(r2 % 3ULL);
        h_err = static_cast<int64_t>(r3 % 3ULL);
        break;
    }

    const int64_t b_rc = eval_batchtest_gate_dual(
        s_exp, s_exec, rx_exp, rx_ok, bd_exp, bd_ok, js_exp, js_ok, a_fail,
        h_err);
    if (b_rc == 1) ++seen_pass_batch;
    if (b_rc == -9650) ++seen_9650;
    if (b_rc == -9651) ++seen_9651;
    if (b_rc == -9652) ++seen_9652;

    // Branch-balanced synthesis for ThreadGroup stress gate
    int64_t vu_t = static_cast<int64_t>(100ULL + (r0 % 99901ULL));
    int64_t vu_c = vu_t;
    int64_t drop = 0;
    int64_t gc_s = 0;
    int64_t p50 = static_cast<int64_t>(10000ULL + (r1 % 500000ULL));
    int64_t p95 = p50 + static_cast<int64_t>(r2 % 500000ULL);
    int64_t p99 = p95 + static_cast<int64_t>(r3 % 500000ULL);
    int64_t p9999 = p99 + static_cast<int64_t>((r0 >> 8u) % 500000ULL);

    switch (i % 5) {
      case 0:
        break;
      case 1:
        if ((r1 % 3ULL) == 0ULL) {
          vu_t = static_cast<int64_t>(r1 % 100ULL);
          vu_c = vu_t;
        } else if ((r1 % 3ULL) == 1ULL) {
          vu_t = 100001 + static_cast<int64_t>(r1 % 1000ULL);
          vu_c = vu_t;
        } else {
          vu_c = vu_t - 1;
        }
        break;
      case 2:
        if ((r2 & 1ULL) != 0ULL) {
          drop = static_cast<int64_t>((r2 % 5ULL) + 1ULL);
        } else {
          gc_s = static_cast<int64_t>((r2 % 5ULL) + 1ULL);
        }
        break;
      case 3:
        if ((r3 % 4ULL) == 0ULL) {
          p50 = 0;
        } else if ((r3 % 4ULL) == 1ULL) {
          p95 = p50 - 1;
        } else if ((r3 % 4ULL) == 2ULL) {
          p99 = p95 - 1;
        } else {
          p9999 = p99 - 1;
        }
        break;
      default:
        break;
    }

    const int64_t s_rc = eval_threadgroup_stress_gate_dual(
        vu_t, vu_c, drop, gc_s, p50, p95, p99, p9999);
    if (s_rc == 1) ++seen_pass_stress;
    if (s_rc == -9653) ++seen_9653;
    if (s_rc == -9654) ++seen_9654;
    if (s_rc == -9655) ++seen_9655;
  }

  require_true(seen_pass_batch > 0 && seen_9650 > 0 && seen_9651 > 0 &&
                   seen_9652 > 0,
               "5,000 differential vectors did not cover all batchtest outcomes");
  require_true(seen_pass_stress > 0 && seen_9653 > 0 && seen_9654 > 0 &&
                   seen_9655 > 0,
               "5,000 differential vectors did not cover all stress outcomes");
}

// ------------------------------------------------------------------------------
// WebAssembly (.wasm) Binary Magic & LEB128 Export Table Inspector
// ------------------------------------------------------------------------------
bool read_uleb128(const std::vector<uint8_t>& buf,
                  size_t& pos,
                  uint32_t& out) {
  out = 0;
  unsigned int shift = 0;
  for (int i = 0; i < 5; ++i) {
    if (pos >= buf.size()) {
      return false;
    }
    const uint8_t byte = buf[pos++];
    out |= static_cast<uint32_t>(byte & 0x7fu) << shift;
    if ((byte & 0x80u) == 0u) {
      return true;
    }
    shift += 7u;
  }
  return false;
}

Sha256Digest verify_wasm_magic_and_exports(const fs::path& wasm_path) {
  std::vector<uint8_t> wasm;
  require_true(read_file_bytes(wasm_path, wasm),
               "Failed to read compiled .wasm artifact: " + wasm_path.string());
  require_true(wasm.size() >= 8u, "Truncated .wasm binary");

  // WASM binary magic: 0x00 'a' 's' 'm' and version 1 (0x01 0x00 0x00 0x00)
  require_true(wasm[0] == 0x00u && wasm[1] == 0x61u && wasm[2] == 0x73u &&
                   wasm[3] == 0x6du,
               "Invalid WebAssembly magic header");
  require_true(wasm[4] == 0x01u && wasm[5] == 0x00u && wasm[6] == 0x00u &&
                   wasm[7] == 0x00u,
               "Unsupported WebAssembly binary version");

  std::vector<std::string> exported_funcs;
  size_t pos = 8u;
  while (pos < wasm.size()) {
    const uint8_t section_id = wasm[pos++];
    uint32_t section_len = 0;
    require_true(read_uleb128(wasm, pos, section_len),
                 "Malformed WASM section length");
    require_true(pos + section_len <= wasm.size(),
                 "WASM section exceeds file bounds");

    if (section_id == 7u) {
      size_t exp_pos = pos;
      const size_t exp_end = pos + section_len;
      uint32_t count = 0;
      require_true(read_uleb128(wasm, exp_pos, count),
                   "Malformed WASM export count");
      for (uint32_t i = 0; i < count; ++i) {
        uint32_t name_len = 0;
        require_true(read_uleb128(wasm, exp_pos, name_len),
                     "Malformed WASM export name length");
        require_true(exp_pos + name_len < exp_end,
                     "Malformed WASM export entry bounds");
        std::string name(reinterpret_cast<const char*>(wasm.data() + exp_pos),
                         name_len);
        exp_pos += name_len;
        const uint8_t kind = wasm[exp_pos++];
        uint32_t idx = 0;
        require_true(read_uleb128(wasm, exp_pos, idx),
                     "Malformed WASM export index");
        if (kind == 0x00u) {
          exported_funcs.push_back(std::move(name));
        }
      }
      require_true(exp_pos == exp_end, "WASM export section trailing bytes");
    }
    pos += section_len;
  }

  const std::array<const char*, 4> required_exports = {{
      "tjmx_verify_batchtest_component_equivalence_gate_spec",
      "tjmx_verify_batchtest_component_equivalence_gate",
      "tjmx_verify_threadgroup_stress_gate_spec",
      "tjmx_verify_threadgroup_stress_gate",
  }};
  for (const char* req : required_exports) {
    const bool found =
        std::find(exported_funcs.begin(), exported_funcs.end(), req) !=
        exported_funcs.end();
    require_true(found, std::string("Missing required WASM export: ") + req);
  }

  return compute_sha256_bytes(wasm.data(), wasm.size());
}

// ------------------------------------------------------------------------------
// Clean-Room POSIX TCP Loopback HTTP/1.1 Keep-Alive Component Server
// ------------------------------------------------------------------------------
std::string to_lower_ascii(std::string_view sv) {
  std::string out(sv.size(), '\0');
  for (size_t i = 0; i < sv.size(); ++i) {
    out[i] = static_cast<char>(
        std::tolower(static_cast<unsigned char>(sv[i])));
  }
  return out;
}

std::string trim_ascii(std::string_view sv) {
  size_t b = 0;
  while (b < sv.size() &&
         (sv[b] == ' ' || sv[b] == '\t' || sv[b] == '\r' || sv[b] == '\n')) {
    ++b;
  }
  size_t e = sv.size();
  while (e > b && (sv[e - 1] == ' ' || sv[e - 1] == '\t' || sv[e - 1] == '\r' ||
                   sv[e - 1] == '\n')) {
    --e;
  }
  return std::string(sv.substr(b, e - b));
}

std::string query_param(std::string_view query, std::string_view key) {
  size_t pos = 0;
  while (pos < query.size()) {
    const size_t amp = query.find('&', pos);
    const std::string_view pair =
        (amp == std::string_view::npos) ? query.substr(pos)
                                        : query.substr(pos, amp - pos);
    const size_t eq = pair.find('=');
    if (eq != std::string_view::npos && pair.substr(0, eq) == key) {
      return std::string(pair.substr(eq + 1));
    }
    if (amp == std::string_view::npos) {
      break;
    }
    pos = amp + 1;
  }
  return "";
}

bool valid_csv_user_role(const std::string& user, const std::string& role) {
  if (user == "alice") return role == "engineer";
  if (user == "bob") return role == "auditor";
  if (user == "carol") return role == "operator";
  if (user == "dave") return role == "architect";
  return false;
}

bool send_all_bytes(int fd, const char* data, size_t len) {
  size_t sent = 0;
  while (sent < len) {
    const ssize_t n = ::send(fd, data + sent, len - sent, 0);
    if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      return false;
    }
    if (n == 0) {
      return false;
    }
    sent += static_cast<size_t>(n);
  }
  return true;
}

class PosixLoopbackComponentServer {
 public:
  PosixLoopbackComponentServer() = default;
  ~PosixLoopbackComponentServer() { stop(); }

  uint16_t start() {
    listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    require_true(listen_fd_ >= 0, "socket() failed for loopback server");

    int one = 1;
    (void)::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(0);
    require_true(
        ::bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0,
        "bind(127.0.0.1:0) failed");
    require_true(::listen(listen_fd_, 1024) == 0, "listen() failed");

    sockaddr_in bound{};
    socklen_t bound_len = sizeof(bound);
    require_true(::getsockname(listen_fd_, reinterpret_cast<sockaddr*>(&bound),
                               &bound_len) == 0,
                 "getsockname() failed");
    port_ = ntohs(bound.sin_port);
    require_true(port_ > 0, "ephemeral port must be > 0");

    stop_flag_.store(false);
    accept_thread_ = std::thread([this]() { accept_loop(); });
    return port_;
  }

  void stop() {
    if (stop_flag_.exchange(true)) {
      return;
    }
    if (listen_fd_ >= 0) {
      ::shutdown(listen_fd_, SHUT_RDWR);
      ::close(listen_fd_);
      listen_fd_ = -1;
    }
    if (accept_thread_.joinable()) {
      accept_thread_.join();
    }
    std::vector<int> fds;
    std::vector<std::thread> workers;
    {
      std::lock_guard<std::mutex> lk(mu_);
      fds.swap(client_fds_);
      workers.swap(worker_threads_);
    }
    for (int cfd : fds) {
      ::shutdown(cfd, SHUT_RDWR);
    }
    for (auto& t : workers) {
      if (t.joinable()) {
        t.join();
      }
    }
  }

  void reset_counters() {
    total_requests_.store(0);
    landing_hits_.store(0);
    xml_hits_.store(0);
    catalog_hits_.store(0);
    commit_hits_.store(0);
    stress_ping_hits_.store(0);
    regex_ok_.store(0);
    boundary_ok_.store(0);
    json_ok_.store(0);
    http_errors_.store(0);
  }

  int64_t total_requests() const { return total_requests_.load(); }
  int64_t regex_ok() const { return regex_ok_.load(); }
  int64_t boundary_ok() const { return boundary_ok_.load(); }
  int64_t json_ok() const { return json_ok_.load(); }
  int64_t http_errors() const { return http_errors_.load(); }
  int64_t stress_ping_hits() const { return stress_ping_hits_.load(); }

 private:
  int listen_fd_ = -1;
  uint16_t port_ = 0;
  std::atomic<bool> stop_flag_{true};
  std::thread accept_thread_;
  std::mutex mu_;
  std::vector<int> client_fds_;
  std::vector<std::thread> worker_threads_;

  std::atomic<int64_t> total_requests_{0};
  std::atomic<int64_t> landing_hits_{0};
  std::atomic<int64_t> xml_hits_{0};
  std::atomic<int64_t> catalog_hits_{0};
  std::atomic<int64_t> commit_hits_{0};
  std::atomic<int64_t> stress_ping_hits_{0};
  std::atomic<int64_t> regex_ok_{0};
  std::atomic<int64_t> boundary_ok_{0};
  std::atomic<int64_t> json_ok_{0};
  std::atomic<int64_t> http_errors_{0};

  void accept_loop() {
    while (!stop_flag_.load()) {
      pollfd pfd{};
      pfd.fd = listen_fd_;
      pfd.events = POLLIN;
      const int pr = ::poll(&pfd, 1, 50);
      if (pr <= 0) {
        continue;
      }
      sockaddr_in cli{};
      socklen_t cli_len = sizeof(cli);
      const int cfd =
          ::accept(listen_fd_, reinterpret_cast<sockaddr*>(&cli), &cli_len);
      if (cfd < 0) {
        continue;
      }
      int one = 1;
      (void)::setsockopt(cfd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

      std::lock_guard<std::mutex> lk(mu_);
      if (stop_flag_.load()) {
        ::close(cfd);
        break;
      }
      client_fds_.push_back(cfd);
      worker_threads_.emplace_back([this, cfd]() { handle_connection(cfd); });
    }
  }

  void handle_connection(int cfd) {
    std::string buf;
    buf.reserve(8192);
    std::array<char, 4096> tmp{};

    while (!stop_flag_.load()) {
      size_t hdr_end = buf.find("\r\n\r\n");
      while (hdr_end == std::string::npos) {
        pollfd pfd{};
        pfd.fd = cfd;
        pfd.events = POLLIN;
        const int pr = ::poll(&pfd, 1, 100);
        if (pr == 0) {
          if (stop_flag_.load()) {
            ::close(cfd);
            return;
          }
          continue;
        }
        if (pr < 0) {
          if (errno == EINTR) continue;
          ::close(cfd);
          return;
        }
        const ssize_t n = ::recv(cfd, tmp.data(), tmp.size(), 0);
        if (n <= 0) {
          ::close(cfd);
          return;
        }
        buf.append(tmp.data(), static_cast<size_t>(n));
        if (buf.size() > 1048576u) {
          ::close(cfd);
          return;
        }
        hdr_end = buf.find("\r\n\r\n");
      }

      const std::string header_block = buf.substr(0, hdr_end);
      size_t line_end = header_block.find("\r\n");
      const std::string req_line =
          (line_end == std::string::npos) ? header_block
                                          : header_block.substr(0, line_end);

      std::istringstream rl_ss(req_line);
      std::string method;
      std::string target;
      std::string version;
      rl_ss >> method >> target >> version;

      size_t content_len = 0;
      bool want_close = false;
      std::string hdr_csrf;
      std::string hdr_auth;

      if (line_end != std::string::npos) {
        size_t pos = line_end + 2u;
        while (pos < header_block.size()) {
          const size_t next = header_block.find("\r\n", pos);
          const std::string line = (next == std::string::npos)
                                       ? header_block.substr(pos)
                                       : header_block.substr(pos, next - pos);
          const size_t colon = line.find(':');
          if (colon != std::string::npos) {
            const std::string k = to_lower_ascii(line.substr(0, colon));
            const std::string v = trim_ascii(line.substr(colon + 1));
            if (k == "content-length") {
              content_len = static_cast<size_t>(std::strtoull(v.c_str(), nullptr, 10));
            } else if (k == "connection" && to_lower_ascii(v) == "close") {
              want_close = true;
            } else if (k == "x-csrf-token") {
              hdr_csrf = v;
            } else if (k == "authorization") {
              hdr_auth = v;
            }
          }
          if (next == std::string::npos) break;
          pos = next + 2u;
        }
      }

      const size_t total_needed = hdr_end + 4u + content_len;
      while (buf.size() < total_needed) {
        const ssize_t n = ::recv(cfd, tmp.data(), tmp.size(), 0);
        if (n <= 0) {
          ::close(cfd);
          return;
        }
        buf.append(tmp.data(), static_cast<size_t>(n));
      }

      const std::string body = buf.substr(hdr_end + 4u, content_len);
      buf.erase(0, total_needed);

      int status = 200;
      const char* status_text = "OK";
      const char* content_type = "application/json";
      std::string resp_body;

      std::string path = target;
      std::string query;
      const size_t qpos = target.find('?');
      if (qpos != std::string::npos) {
        path = target.substr(0, qpos);
        query = target.substr(qpos + 1u);
      }

      total_requests_.fetch_add(1);

      if (method == "GET" && path == "/batch/landing") {
        landing_hits_.fetch_add(1);
        const std::string user = query_param(query, "user");
        const std::string role = query_param(query, "role");
        if (!valid_csv_user_role(user, role)) {
          status = 400;
          status_text = "Bad Request";
          http_errors_.fetch_add(1);
          resp_body = "invalid csv parameters";
        } else {
          content_type = "text/html; charset=utf-8";
          resp_body = std::string("<!DOCTYPE html><html><head><meta name=\"csrf-token\" content=\"") +
                      kExpectedCSRF + "\"/></head><body><span class=\"user\">" +
                      user + "</span></body></html>";
        }
      } else if (method == "POST" && path == "/batch/xml/session") {
        xml_hits_.fetch_add(1);
        const std::string want_tag =
            std::string("<csrf>") + kExpectedCSRF + "</csrf>";
        if (hdr_csrf != kExpectedCSRF || body.find(want_tag) == std::string::npos ||
            body.find("<sku>SKU-") == std::string::npos) {
          status = 403;
          status_text = "Forbidden";
          http_errors_.fetch_add(1);
          resp_body = "<error>CSRF_MISMATCH</error>";
        } else {
          regex_ok_.fetch_add(1);
          content_type = "application/xml; charset=utf-8";
          resp_body =
              std::string("<?xml version=\"1.0\" encoding=\"UTF-8\"?><envelope><ticket>") +
              kExpectedTicket + "</ticket><state>BOUNDARY_READY</state></envelope>";
        }
      } else if (method == "GET" && path == "/batch/json/catalog") {
        catalog_hits_.fetch_add(1);
        const std::string ticket = query_param(query, "ticket");
        const std::string idx = query_param(query, "idx");
        const std::string sku = query_param(query, "sku");
        const bool idx_ok = (idx == "0" || idx == "1" || idx == "2");
        if (ticket != kExpectedTicket || !idx_ok || sku.rfind("SKU-", 0) != 0) {
          status = 400;
          status_text = "Bad Request";
          http_errors_.fetch_add(1);
          resp_body = "{\"status\":\"BAD_CATALOG_QUERY\"}";
        } else {
          boundary_ok_.fetch_add(1);
          content_type = "application/json";
          resp_body = std::string("{\"status\":\"ITEM_OK\",\"order\":{\"grantToken\":\"") +
                      kExpectedGrant + "\",\"loopIdx\":" + idx + ",\"sku\":\"" +
                      sku + "\"}}";
        }
      } else if (method == "POST" && path == "/batch/json/commit") {
        commit_hits_.fetch_add(1);
        const std::string want_auth = std::string("Bearer ") + kExpectedGrant;
        const std::string want_csrf =
            std::string("\"csrf\":\"") + kExpectedCSRF + "\"";
        const std::string want_ticket =
            std::string("\"ticket\":\"") + kExpectedTicket + "\"";
        const std::string want_grant =
            std::string("\"grant\":\"") + kExpectedGrant + "\"";
        if (hdr_auth != want_auth || body.find(want_csrf) == std::string::npos ||
            body.find(want_ticket) == std::string::npos ||
            body.find(want_grant) == std::string::npos) {
          status = 422;
          status_text = "Unprocessable Entity";
          http_errors_.fetch_add(1);
          resp_body = "{\"commit\":\"EXTRACTOR_MISMATCH\"}";
        } else {
          json_ok_.fetch_add(1);
          content_type = "application/json";
          resp_body = "{\"commit\":\"BATCH_COMMIT_VERIFIED\",\"allExtractors\":\"OK\"}";
        }
      } else if (method == "GET" && path == "/stress/ping") {
        stress_ping_hits_.fetch_add(1);
        content_type = "application/json";
        resp_body = "{\"ok\":true}";
      } else {
        status = 404;
        status_text = "Not Found";
        http_errors_.fetch_add(1);
        resp_body = "{\"error\":\"not_found\"}";
      }

      std::ostringstream resp;
      resp << "HTTP/1.1 " << status << " " << status_text << "\r\n"
           << "Content-Type: " << content_type << "\r\n"
           << "Content-Length: " << resp_body.size() << "\r\n"
           << "Connection: " << (want_close ? "close" : "keep-alive") << "\r\n"
           << "\r\n"
           << resp_body;
      const std::string wire = resp.str();
      if (!send_all_bytes(cfd, wire.data(), wire.size()) || want_close) {
        ::close(cfd);
        return;
      }
    }
    ::close(cfd);
  }
};

// ------------------------------------------------------------------------------
// Subprocess Runner & JTL / Precision CSV / Summary Parser
// ------------------------------------------------------------------------------
struct CliRunResult {
  int exit_code = -1;
  std::string stdout_text;
};

CliRunResult run_cli_binary(const fs::path& bin_path,
                            const std::vector<std::string>& args) {
  int pipe_fds[2] = {-1, -1};
  require_true(::pipe(pipe_fds) == 0, "pipe() failed");

  const pid_t pid = ::fork();
  require_true(pid >= 0, "fork() failed");

  if (pid == 0) {
    ::close(pipe_fds[0]);
    (void)::dup2(pipe_fds[1], STDOUT_FILENO);
    (void)::dup2(pipe_fds[1], STDERR_FILENO);
    ::close(pipe_fds[1]);

    std::vector<std::string> argv_store;
    argv_store.reserve(args.size() + 1u);
    argv_store.push_back(bin_path.string());
    for (const auto& a : args) {
      argv_store.push_back(a);
    }

    std::vector<char*> argv_ptrs;
    argv_ptrs.reserve(argv_store.size() + 1u);
    for (auto& s : argv_store) {
      argv_ptrs.push_back(s.data());
    }
    argv_ptrs.push_back(nullptr);

    ::execv(bin_path.c_str(), argv_ptrs.data());
    std::_Exit(127);
  }

  ::close(pipe_fds[1]);
  CliRunResult out{};
  std::array<char, 4096> chunk{};
  while (true) {
    const ssize_t n = ::read(pipe_fds[0], chunk.data(), chunk.size());
    if (n > 0) {
      out.stdout_text.append(chunk.data(), static_cast<size_t>(n));
    } else if (n == 0) {
      break;
    } else if (errno != EINTR) {
      break;
    }
  }
  ::close(pipe_fds[0]);

  int status = 0;
  require_true(::waitpid(pid, &status, 0) == pid, "waitpid() failed");
  if (WIFEXITED(status)) {
    out.exit_code = WEXITSTATUS(status);
  } else {
    out.exit_code = 128;
  }
  return out;
}

std::vector<std::string> split_csv_row_simple(const std::string& line) {
  std::vector<std::string> cols;
  std::string cur;
  bool in_quotes = false;
  for (size_t i = 0; i < line.size(); ++i) {
    const char c = line[i];
    if (c == '"') {
      if (in_quotes && i + 1u < line.size() && line[i + 1u] == '"') {
        cur.push_back('"');
        ++i;
      } else {
        in_quotes = !in_quotes;
      }
    } else if (c == ',' && !in_quotes) {
      cols.push_back(std::move(cur));
      cur.clear();
    } else if (c != '\r') {
      cur.push_back(c);
    }
  }
  cols.push_back(std::move(cur));
  return cols;
}

struct ParsedJtlMetrics {
  int64_t total_rows = 0;
  int64_t failed_assertions = 0;
  int64_t http_error_rows = 0;
  int64_t p50_ns = 0;
  int64_t p95_ns = 0;
  int64_t p99_ns = 0;
  int64_t p9999_ns = 0;
  Sha256Digest jtl_sha256;
};

int64_t percentile_sorted_ns(const std::vector<int64_t>& sorted_ns, double q) {
  if (sorted_ns.empty()) {
    return 0;
  }
  const double pos = q * static_cast<double>(sorted_ns.size() - 1u);
  const size_t idx = static_cast<size_t>(pos + 0.5);
  return sorted_ns[std::min(idx, sorted_ns.size() - 1u)];
}

ParsedJtlMetrics parse_jtl_and_precision(const fs::path& jtl_path,
                                         const fs::path& precision_path) {
  std::vector<uint8_t> jtl_bytes;
  require_true(read_file_bytes(jtl_path, jtl_bytes),
               "Missing JTL output file: " + jtl_path.string());
  ParsedJtlMetrics m{};
  m.jtl_sha256 = compute_sha256_bytes(jtl_bytes.data(), jtl_bytes.size());

  std::string jtl_text(reinterpret_cast<const char*>(jtl_bytes.data()),
                       jtl_bytes.size());
  std::istringstream jss(jtl_text);
  std::string line;
  bool header_seen = false;
  while (std::getline(jss, line)) {
    if (trim_ascii(line).empty()) continue;
    const auto cols = split_csv_row_simple(line);
    if (!header_seen) {
      require_true(cols.size() == 17u && cols[0] == "timeStamp",
                   "Invalid 17-column JTL header");
      header_seen = true;
      continue;
    }
    require_true(cols.size() == 17u, "Malformed JTL sample row");
    ++m.total_rows;
    const int code = std::atoi(cols[3].c_str());
    const bool succ = (cols[7] == "true");
    if (code < 200 || code >= 400) {
      ++m.http_error_rows;
    }
    if (!succ) {
      ++m.failed_assertions;
    }
  }

  std::string prec_text;
  require_true(read_file_text(precision_path, prec_text),
               "Missing precision sidecar CSV: " + precision_path.string());
  std::istringstream pss(prec_text);
  bool p_header = false;
  std::vector<int64_t> latencies_ns;
  while (std::getline(pss, line)) {
    if (trim_ascii(line).empty()) continue;
    const auto cols = split_csv_row_simple(line);
    if (!p_header) {
      require_true(cols.size() == 9u && cols[1] == "elapsedUs",
                   "Invalid precision sidecar CSV header");
      p_header = true;
      continue;
    }
    require_true(cols.size() == 9u, "Malformed precision sidecar CSV row");
    int64_t us = std::strtoll(cols[1].c_str(), nullptr, 10);
    if (us <= 0) {
      us = 1;
    }
    latencies_ns.push_back(us * 1000LL);
  }
  require_true(static_cast<int64_t>(latencies_ns.size()) == m.total_rows,
               "JTL vs precision CSV row count mismatch");

  std::sort(latencies_ns.begin(), latencies_ns.end());
  m.p50_ns = percentile_sorted_ns(latencies_ns, 0.50);
  m.p95_ns = percentile_sorted_ns(latencies_ns, 0.95);
  m.p99_ns = percentile_sorted_ns(latencies_ns, 0.99);
  m.p9999_ns = percentile_sorted_ns(latencies_ns, 0.9999);
  return m;
}

int64_t parse_summary_int(const std::string& text, const std::string& prefix) {
  const size_t pos = text.find(prefix);
  require_true(pos != std::string::npos,
               "CLI summary missing line prefix: " + prefix);
  const size_t val_start = pos + prefix.size();
  const size_t line_end = text.find('\n', val_start);
  const std::string num_str =
      trim_ascii(text.substr(val_start, line_end - val_start));
  return std::strtoll(num_str.c_str(), nullptr, 10);
}

void verify_summary_quantiles_monotonic(const std::string& text) {
  const std::string marker = "Latency Percentiles:";
  const size_t pos = text.find(marker);
  require_true(pos != std::string::npos,
               "CLI summary missing Latency Percentiles line");
  const size_t line_end = text.find('\n', pos);
  const std::string line = text.substr(pos, line_end - pos);

  auto extract_ms = [&](const std::string& label) -> double {
    const size_t p = line.find(label);
    require_true(p != std::string::npos,
                 "CLI summary missing quantile label: " + label);
    const char* start = line.c_str() + p + label.size();
    return std::strtod(start, nullptr);
  };

  const double p50 = extract_ms("p50:");
  const double p90 = extract_ms("p90:");
  const double p95 = extract_ms("p95:");
  const double p99 = extract_ms("p99:");
  const double max_v = extract_ms("Max:");
  require_true(p50 >= 0.0 && p50 <= p90 && p90 <= p95 && p95 <= p99 &&
                   p99 <= max_v,
               "CLI summary quantiles violated monotonicity: " + line);
}

// ------------------------------------------------------------------------------
// --self-test-mutants: Falsifies 5/5 Mutants (M-JM1..M-JM5)
// ------------------------------------------------------------------------------
int run_self_test_mutants() {
  int killed = 0;

  // Baseline sanity check: unmutated BatchTestLocal & ThreadGroup inputs must pass (1)
  require_true(
      eval_batchtest_gate_dual(48, 48, 8, 8, 24, 24, 8, 8, 0, 0) == 1,
      "Baseline BatchTestLocal gate failed to return 1");
  require_true(eval_threadgroup_stress_gate_dual(10000, 10000, 0, 0, 450000,
                                                 1900000, 6800000,
                                                 19500000) == 1,
               "Baseline ThreadGroup stress gate failed to return 1");

  // M-JM1: Sampler count mismatch -> -9650
  const int64_t m1_rc =
      eval_batchtest_gate_dual(48, 47, 8, 8, 24, 24, 8, 8, 0, 0);
  const int64_t m1_zero_rc =
      eval_batchtest_gate_dual(0, 0, 8, 8, 24, 24, 8, 8, 0, 0);
  require_true(m1_rc == -9650 && m1_zero_rc == -9650,
               "M-JM1 failed to reject sampler count mismatch with -9650");
  ++killed;
  std::printf("[MUTANT KILLED] M-JM1 (sampler count mismatch) -> %lld\n",
              static_cast<long long>(m1_rc));

  // M-JM2: Extractor mismatch (Regex / Boundary / JSONPostProcessor) -> -9651
  const int64_t m2_regex_rc =
      eval_batchtest_gate_dual(48, 48, 8, 7, 24, 24, 8, 8, 0, 0);
  const int64_t m2_boundary_rc =
      eval_batchtest_gate_dual(48, 48, 8, 8, 24, 23, 8, 8, 0, 0);
  const int64_t m2_json_rc =
      eval_batchtest_gate_dual(48, 48, 8, 8, 24, 24, 8, 7, 0, 0);
  require_true(m2_regex_rc == -9651 && m2_boundary_rc == -9651 &&
                   m2_json_rc == -9651,
               "M-JM2 failed to reject extractor mismatch with -9651");
  ++killed;
  std::printf("[MUTANT KILLED] M-JM2 (extractor mismatch) -> %lld\n",
              static_cast<long long>(m2_regex_rc));

  // M-JM3: ResponseAssertion failure -> -9652
  const int64_t m3_assert_rc =
      eval_batchtest_gate_dual(48, 48, 8, 8, 24, 24, 8, 8, 1, 0);
  const int64_t m3_http_rc =
      eval_batchtest_gate_dual(48, 48, 8, 8, 24, 24, 8, 8, 0, 1);
  require_true(m3_assert_rc == -9652 && m3_http_rc == -9652,
               "M-JM3 failed to reject assertion/HTTP failure with -9652");
  ++killed;
  std::printf("[MUTANT KILLED] M-JM3 (assertion failure) -> %lld\n",
              static_cast<long long>(m3_assert_rc));

  // M-JM4: Incomplete VU ThreadGroup -> -9653
  const int64_t m4_incomplete_rc = eval_threadgroup_stress_gate_dual(
      10000, 9999, 0, 0, 450000, 1900000, 6800000, 19500000);
  const int64_t m4_under_rc = eval_threadgroup_stress_gate_dual(
      50, 50, 0, 0, 450000, 1900000, 6800000, 19500000);
  const int64_t m4_drop_rc = eval_threadgroup_stress_gate_dual(
      10000, 10000, 1, 0, 450000, 1900000, 6800000, 19500000);
  require_true(m4_incomplete_rc == -9653 && m4_under_rc == -9653 &&
                   m4_drop_rc == -9654,
               "M-JM4 failed to reject incomplete VU ThreadGroup with -9653");
  ++killed;
  std::printf("[MUTANT KILLED] M-JM4 (incomplete VU threadgroup) -> %lld\n",
              static_cast<long long>(m4_incomplete_rc));

  // M-JM5: Inverted quantile p99 < p95 -> -9655
  const int64_t m5_rc = eval_threadgroup_stress_gate_dual(
      10000, 10000, 0, 0, 450000, 2500000, 1800000, 19500000);
  const int64_t m5_zero_p50_rc = eval_threadgroup_stress_gate_dual(
      10000, 10000, 0, 0, 0, 2500000, 3500000, 19500000);
  require_true(m5_rc == -9655 && m5_zero_p50_rc == -9655,
               "M-JM5 failed to reject inverted quantile p99 < p95 with -9655");
  ++killed;
  std::printf("[MUTANT KILLED] M-JM5 (inverted quantile p99 < p95) -> %lld\n",
              static_cast<long long>(m5_rc));

  require_true(killed == 5, "Expected 5/5 mutants killed");
  std::printf(
      "[ARCH-30 MUTANT GATE PASS] Killed %d/5 mutants (M-JM1..M-JM5) fail-closed.\n",
      killed);
  return 0;
}

fs::path resolve_pkg_root(const char* argv0) {
  std::error_code ec;
  const fs::path exe_path = fs::canonical(fs::path(argv0), ec);
  if (!ec && exe_path.has_parent_path()) {
    const fs::path candidate = exe_path.parent_path().parent_path();
    if (fs::exists(candidate / "fixtures" / "BatchTestLocal.jmx")) {
      return candidate;
    }
  }
  const fs::path cwd = fs::current_path();
  if (fs::exists(cwd / "fixtures" / "BatchTestLocal.jmx")) {
    return cwd;
  }
  fail_oracle("Unable to locate packages/testudo-jmx root directory");
}

std::string replace_all(std::string src,
                        const std::string& from,
                        const std::string& to) {
  size_t pos = 0;
  while ((pos = src.find(from, pos)) != std::string::npos) {
    src.replace(pos, from.size(), to);
    pos += to.size();
  }
  return src;
}

}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGPIPE, SIG_IGN);

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (arg == "--self-test-mutants" || arg == "--self-test-mutant") {
      return run_self_test_mutants();
    }
  }

  const fs::path pkg_root = resolve_pkg_root(argv[0]);
  const fs::path cli_bin = pkg_root / "bin" / "testudo-jmx";
  const fs::path wasm_path =
      pkg_root / "src" / "aegis" / "testudo_jmeter_component_stress_gate_kernel.wasm";
  const fs::path jmx_fixture = pkg_root / "fixtures" / "BatchTestLocal.jmx";
  const fs::path csv_fixture = pkg_root / "fixtures" / "BatchTestLocal.csv";

  require_true(fs::exists(cli_bin),
               "Missing compiled Go CLI binary: " + cli_bin.string());
  require_true(fs::exists(jmx_fixture),
               "Missing BatchTestLocal.jmx fixture: " + jmx_fixture.string());
  require_true(fs::exists(csv_fixture),
               "Missing BatchTestLocal.csv fixture: " + csv_fixture.string());

  // 1. Run 5,000 deterministic SplitMix64 differential vectors across C++20 + C11 ABIs
  run_5000_differential_vectors();

  // 2. Verify compiled .wasm magic header, LEB128 export table, and OpenSSL SHA-256
  const Sha256Digest wasm_sha = verify_wasm_magic_and_exports(wasm_path);

  // 3. Spin up real C++20 POSIX TCP loopback HTTP/1.1 keep-alive server
  PosixLoopbackComponentServer server;
  const uint16_t live_port = server.start();

  const fs::path work_dir =
      pkg_root / "bin" / (".oracle_tmp_" + std::to_string(::getpid()));
  struct TempDirGuard {
    fs::path dir;
    ~TempDirGuard() {
      std::error_code ec;
      fs::remove_all(dir, ec);
    }
  } temp_guard{work_dir};
  fs::create_directories(work_dir);

  // 4. Template BatchTestLocal.jmx with live ephemeral port and execute bin/testudo-jmx
  std::string raw_jmx;
  require_true(read_file_text(jmx_fixture, raw_jmx),
               "Failed to read BatchTestLocal.jmx");
  const std::string templated_jmx = replace_all(
      raw_jmx, "${__P(TARGET_PORT,18080)}", std::to_string(live_port));

  const fs::path live_jmx_path = work_dir / "BatchTestLocal.jmx";
  const fs::path live_csv_path = work_dir / "BatchTestLocal.csv";
  const fs::path batch_jtl_path = work_dir / "batch_out.jtl";
  const fs::path batch_prec_path = work_dir / "batch_out.precision.csv";

  require_true(write_file_text(live_jmx_path, templated_jmx),
               "Failed to write templated BatchTestLocal.jmx");
  fs::copy_file(csv_fixture, live_csv_path,
                fs::copy_options::overwrite_existing);

  server.reset_counters();
  const CliRunResult batch_cli = run_cli_binary(
      cli_bin, {"-n", "-t", live_jmx_path.string(), "-l", batch_jtl_path.string()});
  require_true(batch_cli.exit_code == 0,
               "bin/testudo-jmx exited non-zero on BatchTestLocal.jmx: " +
                   batch_cli.stdout_text);

  // Expected: 4 VUs * 2 outer loops * 6 HTTP calls = 48 samplers
  constexpr int64_t kExpectedSamplers = 48;
  constexpr int64_t kExpectedRegex = 8;
  constexpr int64_t kExpectedBoundary = 24;
  constexpr int64_t kExpectedJson = 8;

  const int64_t summary_total =
      parse_summary_int(batch_cli.stdout_text, "Total Completed Requests:");
  const int64_t summary_succ =
      parse_summary_int(batch_cli.stdout_text, "Successful Requests:");
  const int64_t summary_fail =
      parse_summary_int(batch_cli.stdout_text, "Failed Requests:");
  verify_summary_quantiles_monotonic(batch_cli.stdout_text);

  const ParsedJtlMetrics batch_jtl =
      parse_jtl_and_precision(batch_jtl_path, batch_prec_path);

  require_true(summary_total == kExpectedSamplers &&
                   summary_succ == kExpectedSamplers && summary_fail == 0,
               "CLI summary request conservation mismatch on BatchTestLocal.jmx");
  require_true(server.total_requests() == kExpectedSamplers,
               "POSIX TCP server request count mismatch on BatchTestLocal.jmx");

  const int64_t batch_regex_ok = server.regex_ok();
  const int64_t batch_boundary_ok = server.boundary_ok();
  const int64_t batch_json_ok = server.json_ok();

  const int64_t component_verdict = eval_batchtest_gate_dual(
      kExpectedSamplers, batch_jtl.total_rows, kExpectedRegex,
      batch_regex_ok, kExpectedBoundary, batch_boundary_ok, kExpectedJson,
      batch_json_ok, batch_jtl.failed_assertions,
      server.http_errors() + batch_jtl.http_error_rows);
  require_true(component_verdict == 1,
               "BatchTestLocal Z3 gate rejected live CLI run: " +
                   std::to_string(component_verdict));

  // 5. Execute live 100-VU ThreadGroup stress run against POSIX TCP server via CLI
  constexpr int64_t kStressVUs = 100;
  std::ostringstream stress_jmx_ss;
  stress_jmx_ss
      << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
      << "<jmeterTestPlan version=\"1.2\" properties=\"5.0\" jmeter=\"5.6.3\">\n"
      << "  <hashTree>\n"
      << "    <TestPlan guiclass=\"TestPlanGui\" testclass=\"TestPlan\" testname=\"Oracle 100 VU Stress\" enabled=\"true\"/>\n"
      << "    <hashTree>\n"
      << "      <ThreadGroup guiclass=\"ThreadGroupGui\" testclass=\"ThreadGroup\" testname=\"Stress 100 TG\" enabled=\"true\">\n"
      << "        <elementProp name=\"ThreadGroup.main_controller\" elementType=\"LoopController\" guiclass=\"LoopControlPanel\" testclass=\"LoopController\" testname=\"Loop Controller\" enabled=\"true\">\n"
      << "          <boolProp name=\"LoopController.continue_forever\">false</boolProp>\n"
      << "          <stringProp name=\"LoopController.loops\">1</stringProp>\n"
      << "        </elementProp>\n"
      << "        <stringProp name=\"ThreadGroup.num_threads\">" << kStressVUs << "</stringProp>\n"
      << "        <stringProp name=\"ThreadGroup.ramp_time\">0</stringProp>\n"
      << "        <boolProp name=\"ThreadGroup.scheduler\">false</boolProp>\n"
      << "      </ThreadGroup>\n"
      << "      <hashTree>\n"
      << "        <HTTPSamplerProxy guiclass=\"HttpTestSampleGui\" testclass=\"HTTPSamplerProxy\" testname=\"01_Oracle_Stress_Ping\" enabled=\"true\">\n"
      << "          <stringProp name=\"HTTPSampler.domain\">127.0.0.1</stringProp>\n"
      << "          <stringProp name=\"HTTPSampler.port\">" << live_port << "</stringProp>\n"
      << "          <stringProp name=\"HTTPSampler.protocol\">http</stringProp>\n"
      << "          <stringProp name=\"HTTPSampler.path\">/stress/ping</stringProp>\n"
      << "          <stringProp name=\"HTTPSampler.method\">GET</stringProp>\n"
      << "          <boolProp name=\"HTTPSampler.use_keepalive\">true</boolProp>\n"
      << "        </HTTPSamplerProxy>\n"
      << "        <hashTree>\n"
      << "          <ResponseAssertion guiclass=\"AssertionGui\" testclass=\"ResponseAssertion\" testname=\"Assert 200\" enabled=\"true\">\n"
      << "            <collectionProp name=\"Assertion.test_strings\">\n"
      << "              <stringProp name=\"49586\">200</stringProp>\n"
      << "            </collectionProp>\n"
      << "            <stringProp name=\"Assertion.test_field\">response_code</stringProp>\n"
      << "            <intProp name=\"Assertion.test_type\">8</intProp>\n"
      << "          </ResponseAssertion>\n"
      << "          <hashTree/>\n"
      << "        </hashTree>\n"
      << "      </hashTree>\n"
      << "    </hashTree>\n"
      << "  </hashTree>\n"
      << "</jmeterTestPlan>\n";

  const fs::path stress_jmx_path = work_dir / "Stress100.jmx";
  const fs::path stress_jtl_path = work_dir / "stress100.jtl";
  const fs::path stress_prec_path = work_dir / "stress100.precision.csv";
  require_true(write_file_text(stress_jmx_path, stress_jmx_ss.str()),
               "Failed to write Stress100.jmx");

  server.reset_counters();
  const CliRunResult stress_cli = run_cli_binary(
      cli_bin,
      {"-n", "-k", "FORCE_ON", "-t", stress_jmx_path.string(), "-l",
       stress_jtl_path.string()});
  require_true(stress_cli.exit_code == 0,
               "bin/testudo-jmx exited non-zero on Stress100.jmx: " +
                   stress_cli.stdout_text);

  verify_summary_quantiles_monotonic(stress_cli.stdout_text);
  const ParsedJtlMetrics stress_jtl =
      parse_jtl_and_precision(stress_jtl_path, stress_prec_path);
  const int64_t dropped_iters =
      (kStressVUs > stress_jtl.total_rows) ? (kStressVUs - stress_jtl.total_rows) : 0;

  require_true(server.stress_ping_hits() == kStressVUs,
               "POSIX TCP server 100-VU hit count mismatch");
  const int64_t stress_verdict = eval_threadgroup_stress_gate_dual(
      kStressVUs, stress_jtl.total_rows - stress_jtl.failed_assertions,
      dropped_iters, server.http_errors(), stress_jtl.p50_ns, stress_jtl.p95_ns,
      stress_jtl.p99_ns, stress_jtl.p9999_ns);
  require_true(stress_verdict == 1,
               "ThreadGroup Z3 stress gate rejected live 100-VU CLI run: " +
                   std::to_string(stress_verdict));

  server.stop();

  Aegis::Quant::TjmxComponentStressAuditFrame64 frame{};
  frame.magic_u32 = kAuditFrameMagic;
  frame.schema_ver_u32 = 1u;
  frame.component_verdict_i64 = component_verdict;
  frame.stress_verdict_i64 = stress_verdict;
  frame.samplers_executed_u64 = static_cast<uint64_t>(batch_jtl.total_rows);
  frame.vu_completed_u64 = static_cast<uint64_t>(stress_jtl.total_rows);
  frame.p50_ns_u64 = static_cast<uint64_t>(stress_jtl.p50_ns);
  frame.p99_ns_u64 = static_cast<uint64_t>(stress_jtl.p99_ns);
  frame.jtl_sha256_lo64 = batch_jtl.jtl_sha256.lo64;

  const Sha256Digest frame_sha = compute_sha256_bytes(
      reinterpret_cast<const uint8_t*>(&frame), sizeof(frame));

  std::printf(
      "[ARCH-30 ORACLE PASS] vectors=5000 wasm_sha256=%s batch_samplers=%lld/48 "
      "extractors(regex=%lld,boundary=%lld,json=%lld) stress_vus=%lld/100 "
      "quantiles_ns(p50=%lld,p95=%lld,p99=%lld,p9999=%lld) receipt_sha256=%s\n",
      wasm_sha.hex.substr(0, 16).c_str(),
      static_cast<long long>(batch_jtl.total_rows),
      static_cast<long long>(batch_regex_ok),
      static_cast<long long>(batch_boundary_ok),
      static_cast<long long>(batch_json_ok),
      static_cast<long long>(stress_jtl.total_rows),
      static_cast<long long>(stress_jtl.p50_ns),
      static_cast<long long>(stress_jtl.p95_ns),
      static_cast<long long>(stress_jtl.p99_ns),
      static_cast<long long>(stress_jtl.p9999_ns),
      frame_sha.hex.substr(0, 16).c_str());

  return 0;
}
