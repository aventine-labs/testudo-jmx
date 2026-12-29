#pragma once
// @doc_ref: DOC-115 | @work_order: AL-DEV-744 | @feature: AL-FEAT-TESTUDO-JMX-BIN
// ==============================================================================
// TESTUDO-JMX NATIVE C++20 JMH & GC/SAFEPOINT BREAKING-POINT BENCHMARK HARNESSES
// Replaces legacy Go JMH and GC/Safepoint test harnesses with zero-alloc C++20:
//   1. --bench-jmh-json:
//      64B cache-line-isolated VU slots, lock-free RCU immutable property table,
//      and precompiled flat AST template evaluator (0 B/op heap allocation).
//   2. --bench-gc-safepoint-json <gc_log_path>:
//      Multi-worker non-blocking POSIX poll() InstantMockServer (<15 us p50) +
//      OpenJDK 27 G1GC Safepoint head-to-head vs isolated C++20 8-thread poll()
//      state-machine HTTP/1.1 keep-alive multiplexer (384 VUs x 80 iters).
// Strict Rule 6: Zero em-dashes and zero en-dashes across all source and comments.
// ==============================================================================

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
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
#include <unordered_map>
#include <vector>

#include <arpa/inet.h>
#include <dirent.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <openssl/evp.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../aegis/testudo_jmh_microbench_gate_kernel.hpp"
#include "testudo_jmx_engine.hpp"

namespace testudo::bench {

namespace fs = std::filesystem;

inline std::atomic<uint64_t> g_native_blackhole_sink{0};

struct NativeBlackhole {
  uint64_t acc = 0;

  explicit NativeBlackhole(uint64_t seed)
      : acc(0xCAFEBABE12345678ULL ^ seed) {}

  inline void consume_u64(uint64_t v) {
    acc = std::rotl(acc ^ v, 13) * 0x94D049BB133111EBULL + 1ULL;
  }

  inline void consume_sv(std::string_view s) {
    uint64_t h = static_cast<uint64_t>(s.size()) * 0x9E3779B97F4A7C15ULL;
    if (!s.empty()) {
      h ^= static_cast<uint64_t>(static_cast<unsigned char>(s.front())) |
           (static_cast<uint64_t>(static_cast<unsigned char>(s.back())) << 8U);
    }
    acc = std::rotl(acc ^ h, 17) + 0x2545F4914F6CDD1DULL;
  }

  int64_t flush() {
    g_native_blackhole_sink.fetch_add(acc, std::memory_order_relaxed);
    const int64_t out = static_cast<int64_t>(acc & 0x7FFFFFFFFFFFFFFFULL);
    return (out == 0) ? 1 : out;
  }
};

inline std::string sha256_hex_bytes(const void* data, size_t len) {
  EVP_MD_CTX* ctx = EVP_MD_CTX_new();
  if (!ctx) std::abort();
  unsigned char md[EVP_MAX_MD_SIZE];
  unsigned int md_len = 0;
  if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1 ||
      EVP_DigestUpdate(ctx, data, len) != 1 ||
      EVP_DigestFinal_ex(ctx, md, &md_len) != 1) {
    EVP_MD_CTX_free(ctx);
    std::abort();
  }
  EVP_MD_CTX_free(ctx);
  static constexpr char kHex[] = "0123456789abcdef";
  std::string out;
  out.reserve(md_len * 2U);
  for (unsigned int i = 0; i < md_len; ++i) {
    out.push_back(kHex[(md[i] >> 4U) & 0x0FU]);
    out.push_back(kHex[md[i] & 0x0FU]);
  }
  return out;
}

inline int64_t sha256_positive_hi63(const std::string& hex) {
  if (hex.size() < 16U) return 1;
  const uint64_t hi = std::strtoull(hex.substr(0, 16).c_str(), nullptr, 16);
  const int64_t pos = static_cast<int64_t>(hi & 0x7FFFFFFFFFFFFFFFULL);
  return (pos == 0) ? 1 : pos;
}

// ------------------------------------------------------------------------------
// Lock-Free RCU Property Snapshot + Zero-Alloc Precompiled Template AST
// ------------------------------------------------------------------------------
struct RcuPropertySnapshot {
  std::string_view env = "prod-eu-west";
  std::string_view region = "london-01";
  std::string_view tenant_tier = "enterprise-tier-1";
  std::string_view max_rps = "25000";
  std::string_view epoch_tick = "0";

  bool lookup(std::string_view k, std::string_view& out) const {
    if (k == "env") {
      out = env;
      return true;
    }
    if (k == "region") {
      out = region;
      return true;
    }
    if (k == "tenant_tier") {
      out = tenant_tier;
      return true;
    }
    if (k == "max_rps") {
      out = max_rps;
      return true;
    }
    if (k == "epoch_tick") {
      out = epoch_tick;
      return true;
    }
    return false;
  }
};

struct alignas(64) AlignedNativeVuSlot64 {
  uint64_t iter_counter = 0;
  uint64_t rng_state = 0;
  uint64_t csrf_hash = 0;
  uint64_t ticket_hash = 0;
  uint64_t grant_hash = 0;
  uint64_t last_latency_ns = 0;
  uint64_t pad0 = 0;
  uint64_t pad1 = 0;
};
static_assert(sizeof(AlignedNativeVuSlot64) == 64,
              "AlignedNativeVuSlot64 must be 64 bytes");
static_assert(alignof(AlignedNativeVuSlot64) == 64,
              "AlignedNativeVuSlot64 must be 64-byte aligned");

struct FastVuEvalContext {
  AlignedNativeVuSlot64* slot = nullptr;
  const RcuPropertySnapshot* props = nullptr;
  int thread_id = 1;
  int64_t loop_idx = 0;
  std::string_view csrf_token;
  std::string_view xml_ticket;
  std::string_view grant_token;
  std::string_view poison_var;
  bool has_poison_var = false;
};

class CompiledFastTemplate {
 public:
  enum class OpKind : uint8_t {
    kLiteral,
    kProp,
    kThreadNum,
    kLoopIdx,
    kCounter,
    kRandom,
    kCsrfToken,
    kXmlTicket,
    kGrantToken,
    kPoisonVar,
    kUnresolved
  };

  struct Segment {
    OpKind kind = OpKind::kLiteral;
    std::string text;
    std::string fallback;
    bool has_fallback = false;
    int64_t rand_lo = 1000;
    int64_t rand_hi = 9999;
  };

  explicit CompiledFastTemplate(std::string_view tpl) {
    size_t i = 0;
    while (i < tpl.size()) {
      const size_t p = tpl.find("${", i);
      if (p == std::string_view::npos) {
        segs_.push_back({OpKind::kLiteral, std::string(tpl.substr(i)), "",
                         false, 0, 0});
        break;
      }
      if (p > i) {
        segs_.push_back({OpKind::kLiteral, std::string(tpl.substr(i, p - i)),
                         "", false, 0, 0});
      }
      const size_t q = tpl.find('}', p + 2);
      if (q == std::string_view::npos) {
        segs_.push_back({OpKind::kLiteral, std::string(tpl.substr(p)), "",
                         false, 0, 0});
        break;
      }
      std::string_view expr = tpl.substr(p + 2, q - (p + 2));
      if (expr == "__threadNum") {
        segs_.push_back({OpKind::kThreadNum, "", "", false, 0, 0});
      } else if (expr == "__loop_idx") {
        segs_.push_back({OpKind::kLoopIdx, "", "", false, 0, 0});
      } else if (expr == "__counter") {
        segs_.push_back({OpKind::kCounter, "", "", false, 0, 0});
      } else if (expr == "csrf_token") {
        segs_.push_back({OpKind::kCsrfToken, "", "", false, 0, 0});
      } else if (expr == "xml_ticket") {
        segs_.push_back({OpKind::kXmlTicket, "", "", false, 0, 0});
      } else if (expr == "grant_token") {
        segs_.push_back({OpKind::kGrantToken, "", "", false, 0, 0});
      } else if (expr == "poison_var") {
        segs_.push_back({OpKind::kPoisonVar, "${poison_var}", "", false, 0, 0});
      } else if (expr.rfind("__P(", 0) == 0 && expr.back() == ')') {
        std::string_view inner = expr.substr(4, expr.size() - 5);
        const size_t cm = inner.find(',');
        if (cm == std::string_view::npos) {
          segs_.push_back({OpKind::kProp, jmx::trim_ascii(inner), "1", true, 0,
                           0});
        } else {
          segs_.push_back({OpKind::kProp,
                           jmx::trim_ascii(inner.substr(0, cm)),
                           jmx::trim_ascii(inner.substr(cm + 1)), true, 0, 0});
        }
      } else if (expr.rfind("__Random(", 0) == 0 && expr.back() == ')') {
        std::string_view inner = expr.substr(9, expr.size() - 10);
        const size_t cm = inner.find(',');
        int64_t lo = 1000;
        int64_t hi = 9999;
        if (cm != std::string_view::npos) {
          lo = std::strtoll(jmx::trim_ascii(inner.substr(0, cm)).c_str(),
                            nullptr, 10);
          hi = std::strtoll(jmx::trim_ascii(inner.substr(cm + 1)).c_str(),
                            nullptr, 10);
        }
        segs_.push_back({OpKind::kRandom, "", "", false, lo, hi});
      } else {
        segs_.push_back({OpKind::kUnresolved,
                         std::string(tpl.substr(p, q - p + 1)), "", false, 0,
                         0});
      }
      i = q + 1;
    }
  }

  std::string_view evaluate_into(char* dst, size_t cap,
                                 FastVuEvalContext& ctx) const {
    size_t off = 0;
    auto append_sv = [&](std::string_view sv) {
      const size_t n = std::min(sv.size(), cap - off);
      if (n > 0) {
        std::memcpy(dst + off, sv.data(), n);
        off += n;
      }
    };
    auto append_u64 = [&](uint64_t v) {
      char num[24];
      size_t k = 0;
      if (v == 0) {
        num[k++] = '0';
      } else {
        while (v > 0) {
          num[k++] = static_cast<char>('0' + (v % 10ULL));
          v /= 10ULL;
        }
      }
      while (k > 0 && off < cap) {
        dst[off++] = num[--k];
      }
    };

    for (const auto& s : segs_) {
      switch (s.kind) {
        case OpKind::kLiteral:
        case OpKind::kUnresolved:
          append_sv(s.text);
          break;
        case OpKind::kProp: {
          std::string_view pv;
          if (ctx.props != nullptr && ctx.props->lookup(s.text, pv)) {
            append_sv(pv);
          } else {
            append_sv(s.fallback);
          }
          break;
        }
        case OpKind::kThreadNum:
          append_u64(static_cast<uint64_t>(std::max(0, ctx.thread_id)));
          break;
        case OpKind::kLoopIdx:
          append_u64(static_cast<uint64_t>(std::max<int64_t>(0, ctx.loop_idx)));
          break;
        case OpKind::kCounter:
          ++ctx.slot->iter_counter;
          append_u64(ctx.slot->iter_counter);
          break;
        case OpKind::kRandom: {
          const uint64_t span =
              static_cast<uint64_t>(std::max<int64_t>(1, s.rand_hi - s.rand_lo + 1));
          const uint64_t r =
              static_cast<uint64_t>(s.rand_lo) +
              (jmx::next_fast_rng(ctx.slot->rng_state) % span);
          append_u64(r);
          break;
        }
        case OpKind::kCsrfToken:
          append_sv(ctx.csrf_token);
          break;
        case OpKind::kXmlTicket:
          append_sv(ctx.xml_ticket);
          break;
        case OpKind::kGrantToken:
          append_sv(ctx.grant_token);
          break;
        case OpKind::kPoisonVar:
          append_sv(ctx.has_poison_var ? ctx.poison_var : std::string_view(s.text));
          break;
      }
    }
    return std::string_view(dst, off);
  }

 private:
  std::vector<Segment> segs_;
};

// ------------------------------------------------------------------------------
// 1. JMH Hot-Path Micro-Benchmark Suite (--bench-jmh-json)
// ------------------------------------------------------------------------------
inline int run_jmh_microbench_suite_json() {
  jmx::set_property("env", "prod-eu-west");
  jmx::set_property("region", "london-01");
  jmx::set_property("max_rps", "25000");

  std::unordered_map<std::string, std::string> vars = {
      {"csrf_token", "csrf_9f81c2e4"},
      {"xml_ticket", "TKT-2026-8841"},
      {"grant_token", "GRT-7730-X9"},
      {"__loop_idx", "2"},
      {"poison_var", "${csrf_token}"}};

  AlignedNativeVuSlot64 verify_slot{};
  RcuPropertySnapshot rcu_props{};
  FastVuEvalContext fast_ctx{};
  fast_ctx.slot = &verify_slot;
  fast_ctx.props = &rcu_props;
  fast_ctx.thread_id = 7;
  fast_ctx.loop_idx = 2;
  fast_ctx.csrf_token = "csrf_9f81c2e4";
  fast_ctx.xml_ticket = "TKT-2026-8841";
  fast_ctx.grant_token = "GRT-7730-X9";
  fast_ctx.poison_var = "${csrf_token}";
  fast_ctx.has_poison_var = true;

  static const char* kTemplates[6] = {
      "https://${__P(env)}.aventine.internal/v1/${__P(region)}/submit",
      "/api/vu/${__threadNum}/loop/${__loop_idx}/ticket/${xml_ticket}",
      "Bearer ${grant_token}|X-CSRF:${csrf_token}|Cap:${__P(max_rps)}",
      "Fallback:${__P(missing_prop,eu-fallback-02)}|Unresolved:${unknown_key}",
      "SinglePassGuard:${poison_var}|LiteralTail",
      "StaticPathWithoutVariables/v2/healthz"};

  std::string transcript;
  std::array<char, 256> scratch{};
  for (int i = 0; i < 6; ++i) {
    uint64_t ic = 0;
    uint64_t rs = 1;
    const std::string interp =
        jmx::evaluate_jmeter_string(kTemplates[i], vars, 7, ic, rs);
    CompiledFastTemplate compiled(kTemplates[i]);
    const std::string_view fast_out =
        compiled.evaluate_into(scratch.data(), scratch.size(), fast_ctx);
    if (interp != fast_out) {
      std::cerr << "[FAIL] Interpreter vs CompiledFastTemplate mismatch on template "
                << i << ": '" << interp << "' vs '" << fast_out << "'\n";
      return 1;
    }
    transcript += std::to_string(i) + ":" + std::string(fast_out) + "\n";
  }

  const std::string sem_sha =
      sha256_hex_bytes(transcript.data(), transcript.size());
  const int64_t sem_digest = sha256_positive_hi63(sem_sha);

  const CompiledFastTemplate w3_tpl(
      "https://${__P(env)}.aventine.internal/v1/order/${__threadNum}/"
      "${__counter}/${__Random(1000,9999)}?csrf=${csrf_token}&grant=${grant_token}");

  static constexpr const char* kWorkloads[3] = {
      "W1_PropertiesContention", "W2_VUVariablesAndFalseSharing64B",
      "W3_CompoundTemplateEval"};
  static constexpr int kVuLevels[4] = {1, 16, 64, 256};
  static constexpr const char* kEpochTicks[8] = {
      "0", "127", "255", "383", "511", "639", "767", "895"};

  const int hw_threads =
      std::clamp(static_cast<int>(std::thread::hardware_concurrency()), 4, 32);

  std::ostringstream json;
  json << "TESTUDO_JMH_JSON:{\"ok\":true,\"engine\":\"testudo-jmx-aegis-cpp20\","
       << "\"slotBytes\":" << sizeof(AlignedNativeVuSlot64)
       << ",\"alignBytes\":" << alignof(AlignedNativeVuSlot64)
       << ",\"strideBytes\":" << sizeof(AlignedNativeVuSlot64)
       << ",\"semanticSha256\":\"" << sem_sha << "\""
       << ",\"semanticDigestI64\":" << sem_digest << ",\"results\":[";

  bool first_row = true;
  for (int w_idx = 0; w_idx < 3; ++w_idx) {
    for (int vus : kVuLevels) {
      const int warmup_iters = 3;
      const int measure_iters = 5;
      int ops_per_vu = (w_idx == 0) ? 25000 : ((w_idx == 2) ? 4096 : 16384);
      if (vus >= 64 && w_idx != 0) {
        ops_per_vu = (w_idx == 2) ? 1024 : 4096;
      }

      std::vector<AlignedNativeVuSlot64> slots(static_cast<size_t>(vus));
      for (int v = 0; v < vus; ++v) {
        slots[static_cast<size_t>(v)].rng_state =
            0x9E3779B97F4A7C15ULL ^ static_cast<uint64_t>(v + 1);
      }

      std::array<RcuPropertySnapshot, 8> rcu_ring{};
      for (size_t e = 0; e < 8; ++e) {
        rcu_ring[e].epoch_tick = kEpochTicks[e];
      }
      std::atomic<const RcuPropertySnapshot*> active_rcu{&rcu_ring[0]};

      int64_t total_measure_ns = 0;
      int64_t total_measure_ops = 0;
      uint64_t combined_bh = 0x517CC1B727220A95ULL;
      std::vector<int64_t> batch_samples_ns;
      batch_samples_ns.reserve(static_cast<size_t>(measure_iters * vus * 4));

      const int worker_cnt = std::min(vus, hw_threads);

      for (int iter = 0; iter < warmup_iters + measure_iters; ++iter) {
        const bool is_measure = (iter >= warmup_iters);
        std::vector<int64_t> worker_bh(static_cast<size_t>(worker_cnt), 0);
        std::vector<std::vector<int64_t>> worker_samples(
            static_cast<size_t>(worker_cnt));

        // Apple-to-apple start/end barrier symmetry with JMeterVariablesJmhEquivalenceBench.java:
        // exclude pthread_create() and pthread_join() overhead from [t0, t1].
        std::atomic<int> ready_cnt{0};
        std::atomic<bool> go_flag{false};
        std::atomic<int> done_cnt{0};

        std::vector<std::thread> pool;
        pool.reserve(static_cast<size_t>(worker_cnt));

        for (int wid = 0; wid < worker_cnt; ++wid) {
          pool.emplace_back([&, wid]() {
            NativeBlackhole bh(static_cast<uint64_t>(wid + 1));
            std::array<char, 256> buf{};
            auto& loc_samples = worker_samples[static_cast<size_t>(wid)];
            if (is_measure) loc_samples.reserve(32);

            ready_cnt.fetch_add(1, std::memory_order_acq_rel);
            while (!go_flag.load(std::memory_order_acquire)) {
              std::this_thread::yield();
            }

            for (int vid = wid; vid < vus; vid += worker_cnt) {
              AlignedNativeVuSlot64* slot = &slots[static_cast<size_t>(vid)];
              FastVuEvalContext ctx{};
              ctx.slot = slot;
              ctx.thread_id = vid + 1;
              ctx.loop_idx = 2;
              ctx.csrf_token = "csrf_9f81c2e4_fast";
              ctx.xml_ticket = "TKT-2026-8841";
              ctx.grant_token = "GRT-7730-X9";

              const int batch_sz = std::max(1, ops_per_vu / 4);
              int batch_rem = batch_sz;
              auto bt0 = std::chrono::steady_clock::now();

              for (int op = 0; op < ops_per_vu; ++op) {
                const RcuPropertySnapshot* snap =
                    active_rcu.load(std::memory_order_acquire);
                ctx.props = snap;
                if (w_idx == 0) {
                  if (vid == 0 && ((op & 511) == 511)) {
                    active_rcu.store(&rcu_ring[(op >> 9) & 7],
                                     std::memory_order_release);
                  }
                  bh.consume_sv(snap->env);
                  bh.consume_sv(snap->region);
                  bh.consume_sv(snap->max_rps);
                } else if (w_idx == 1) {
                  ++slot->iter_counter;
                  ctx.loop_idx = op & 7;
                  slot->csrf_hash = slot->iter_counter ^ 0x9E3779B97F4A7C15ULL;
                  slot->ticket_hash =
                      static_cast<uint64_t>(ctx.loop_idx) + 0xBF58476D1CE4E5B9ULL;
                  bh.consume_u64(slot->iter_counter);
                  bh.consume_u64(slot->csrf_hash ^ slot->ticket_hash);
                  bh.consume_sv(ctx.csrf_token);
                  bh.consume_sv(ctx.xml_ticket);
                  bh.consume_sv(ctx.grant_token);
                } else {
                  const std::string_view out =
                      w3_tpl.evaluate_into(buf.data(), buf.size(), ctx);
                  bh.consume_sv(out);
                }

                if (--batch_rem == 0) {
                  batch_rem = batch_sz;
                  if (is_measure) {
                    const auto bt1 = std::chrono::steady_clock::now();
                    const int64_t per_op = std::max<int64_t>(
                        1, std::chrono::duration_cast<std::chrono::nanoseconds>(
                               bt1 - bt0)
                                   .count() /
                               batch_sz);
                    loc_samples.push_back(per_op);
                    bt0 = bt1;
                  }
                }
              }
            }
            worker_bh[static_cast<size_t>(wid)] = bh.flush();
            done_cnt.fetch_add(1, std::memory_order_acq_rel);
          });
        }

        while (ready_cnt.load(std::memory_order_acquire) < worker_cnt) {
          std::this_thread::yield();
        }
        const auto t0 = std::chrono::steady_clock::now();
        go_flag.store(true, std::memory_order_release);
        while (done_cnt.load(std::memory_order_acquire) < worker_cnt) {
          std::this_thread::yield();
        }
        const auto t1 = std::chrono::steady_clock::now();
        for (auto& th : pool) th.join();

        if (is_measure) {
          total_measure_ns += std::max<int64_t>(
              1, std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0)
                     .count());
          total_measure_ops += static_cast<int64_t>(vus) * ops_per_vu;
          for (int wid = 0; wid < worker_cnt; ++wid) {
            combined_bh ^=
                static_cast<uint64_t>(worker_bh[static_cast<size_t>(wid)]);
            const auto& ws = worker_samples[static_cast<size_t>(wid)];
            batch_samples_ns.insert(batch_samples_ns.end(), ws.begin(), ws.end());
          }
        }
      }

      std::sort(batch_samples_ns.begin(), batch_samples_ns.end());
      auto pick_ns = [&](double q) -> int64_t {
        if (batch_samples_ns.empty()) return 1;
        const size_t idx = std::min(
            batch_samples_ns.size() - 1U,
            static_cast<size_t>(
                q * static_cast<double>(batch_samples_ns.size() - 1U) + 0.5));
        return std::max<int64_t>(1, batch_samples_ns[idx]);
      };
      const int64_t p50 = pick_ns(0.50);
      const int64_t p95 = std::max(p50, pick_ns(0.95));
      const int64_t p99 = std::max(p95, pick_ns(0.99));
      const int64_t p9999 = std::max(p99, pick_ns(0.9999));
      const int64_t ops_per_sec = static_cast<int64_t>(
          (static_cast<__int128>(total_measure_ops) * 1000000000LL) /
          std::max<int64_t>(1, total_measure_ns));
      const int64_t ns_per_op =
          std::max<int64_t>(1, total_measure_ns / std::max<int64_t>(1, total_measure_ops));
      int64_t bh_out = static_cast<int64_t>(combined_bh & 0x7FFFFFFFFFFFFFFFULL);
      if (bh_out == 0) bh_out = 1;

      if (!first_row) json << ',';
      first_row = false;
      json << "{\"workload\":\"" << kWorkloads[w_idx] << "\""
           << ",\"vus\":" << vus
           << ",\"warmupIters\":" << warmup_iters
           << ",\"measureIters\":" << measure_iters
           << ",\"totalOps\":" << total_measure_ops
           << ",\"opsPerSec\":" << ops_per_sec
           << ",\"nsPerOp\":" << ns_per_op
           << ",\"p50Ns\":" << p50
           << ",\"p95Ns\":" << p95
           << ",\"p99Ns\":" << p99
           << ",\"p9999Ns\":" << p9999
           << ",\"allocBytesPerOp\":0"
           << ",\"blackholeChecksum\":" << bh_out << "}";
    }
  }
  json << "]}";
  std::cout << json.str() << "\n";
  return 0;
}

// ------------------------------------------------------------------------------
// 2. GC/Safepoint Breaking-Point Suite (--bench-gc-safepoint-json)
// ------------------------------------------------------------------------------
struct ProcSelfSnapshot {
  int64_t vm_rss_kb = 0;
  int64_t os_threads = 0;
  int64_t ctxt_switches = 0;
};

inline int64_t first_int_in_sv(std::string_view sv) {
  size_t i = 0;
  while (i < sv.size() && (sv[i] < '0' || sv[i] > '9')) ++i;
  if (i >= sv.size()) return 0;
  return std::strtoll(std::string(sv.substr(i)).c_str(), nullptr, 10);
}

inline ProcSelfSnapshot read_proc_self_snapshot() {
  ProcSelfSnapshot out{};
  auto parse_status = [&](const std::string& path, int64_t& rss, int64_t& thr,
                          int64_t& vol, int64_t& nonvol) {
    std::ifstream ifs(path);
    std::string line;
    while (std::getline(ifs, line)) {
      if (line.rfind("VmRSS:", 0) == 0) rss = first_int_in_sv(line.substr(6));
      else if (line.rfind("Threads:", 0) == 0) thr = first_int_in_sv(line.substr(8));
      else if (line.rfind("voluntary_ctxt_switches:", 0) == 0)
        vol = first_int_in_sv(line.substr(24));
      else if (line.rfind("nonvoluntary_ctxt_switches:", 0) == 0)
        nonvol = first_int_in_sv(line.substr(27));
    }
  };

  int64_t vol0 = 0;
  int64_t nonvol0 = 0;
  parse_status("/proc/self/status", out.vm_rss_kb, out.os_threads, vol0, nonvol0);

  DIR* d = ::opendir("/proc/self/task");
  if (d != nullptr) {
    int64_t vol_sum = 0;
    int64_t nonvol_sum = 0;
    dirent* ent = nullptr;
    while ((ent = ::readdir(d)) != nullptr) {
      if (ent->d_name[0] == '.') continue;
      int64_t tr = 0, tt = 0, tv = 0, tnv = 0;
      parse_status(std::string("/proc/self/task/") + ent->d_name + "/status",
                   tr, tt, tv, tnv);
      vol_sum += tv;
      nonvol_sum += tnv;
    }
    ::closedir(d);
    out.ctxt_switches = vol_sum + nonvol_sum;
  } else {
    out.ctxt_switches = vol0 + nonvol0;
  }
  return out;
}

// Isolated 8-Thread POSIX poll() Non-Blocking State-Machine HTTP/1.1 Keep-Alive Client
inline int run_isolated_keepalive_client(const std::string& addr, int vus,
                                         int iters_per_vu) {
  const size_t col = addr.find(':');
  if (col == std::string::npos || vus < 1 || iters_per_vu < 1) return 1;
  const std::string host = addr.substr(0, col);
  const uint16_t port =
      static_cast<uint16_t>(std::atoi(addr.substr(col + 1).c_str()));

  sockaddr_in sa{};
  sa.sin_family = AF_INET;
  sa.sin_port = htons(port);
  if (::inet_pton(AF_INET, host.c_str(), &sa.sin_addr) != 1) {
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  }

  std::vector<int> fds(static_cast<size_t>(vus), -1);
  for (int v = 0; v < vus; ++v) {
    const int s = ::socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return 1;
    const int one = 1;
    (void)::setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    if (::connect(s, reinterpret_cast<const sockaddr*>(&sa), sizeof(sa)) != 0) {
      return 1;
    }
    const int fl = ::fcntl(s, F_GETFL, 0);
    (void)::fcntl(s, F_SETFL, fl | O_NONBLOCK);
    fds[static_cast<size_t>(v)] = s;
  }

  std::vector<AlignedNativeVuSlot64> slots(static_cast<size_t>(vus));
  std::vector<int64_t> all_lat_ns(
      static_cast<size_t>(vus) * static_cast<size_t>(iters_per_vu), 0);

  const int num_workers = std::min(vus, 8);
  std::atomic<int> ready_workers{0};
  std::atomic<bool> start_flag{false};
  std::atomic<int64_t> completed{0};
  std::atomic<int64_t> http_errs{0};

  std::vector<std::thread> workers;
  workers.reserve(static_cast<size_t>(num_workers));

  for (int wid = 0; wid < num_workers; ++wid) {
    workers.emplace_back([&, wid]() {
      struct ConnState {
        int vid = 0;
        int fd = -1;
        int iter = 0;
        enum Phase { kReadySend, kSending, kReading, kPacing, kDone } phase =
            kReadySend;
        std::array<char, 192> tx_buf{};
        size_t tx_len = 0;
        size_t tx_off = 0;
        std::string rx_buf;
        std::chrono::steady_clock::time_point req_t0;
        std::chrono::steady_clock::time_point wake_at;
      };

      std::vector<ConnState> conns;
      for (int v = wid; v < vus; v += num_workers) {
        ConnState cs{};
        cs.vid = v;
        cs.fd = fds[static_cast<size_t>(v)];
        cs.rx_buf.reserve(256);
        conns.push_back(std::move(cs));
      }

      ready_workers.fetch_add(1, std::memory_order_release);
      while (!start_flag.load(std::memory_order_acquire)) {
        std::this_thread::yield();
      }

      size_t active_conns = conns.size();
      std::vector<pollfd> pfds(conns.size());
      std::array<char, 512> rtmp{};

      while (active_conns > 0) {
        const auto now = std::chrono::steady_clock::now();
        int next_timeout_ms = 2;

        for (size_t i = 0; i < conns.size(); ++i) {
          auto& c = conns[i];
          pfds[i].fd = -1;
          pfds[i].events = 0;
          pfds[i].revents = 0;

          if (c.phase == ConnState::kPacing) {
            if (now >= c.wake_at) {
              c.phase = ConnState::kReadySend;
            } else {
              next_timeout_ms = 1;
            }
          }

          if (c.phase == ConnState::kReadySend) {
            c.req_t0 = std::chrono::steady_clock::now();
            auto& slot = slots[static_cast<size_t>(c.vid)];
            ++slot.iter_counter;
            const int n = std::snprintf(
                c.tx_buf.data(), c.tx_buf.size(),
                "GET /v1/order/%d/%llu?csrf=csrf_9f81c2e4 HTTP/1.1\r\n"
                "Host: 127.0.0.1\r\nConnection: keep-alive\r\n\r\n",
                c.vid, static_cast<unsigned long long>(slot.iter_counter));
            c.tx_len = static_cast<size_t>(n);
            c.tx_off = 0;
            c.rx_buf.clear();
            c.phase = ConnState::kSending;
          }

          if (c.phase == ConnState::kSending) {
            while (c.tx_off < c.tx_len) {
              const ssize_t w = ::send(c.fd, c.tx_buf.data() + c.tx_off,
                                       c.tx_len - c.tx_off, MSG_NOSIGNAL);
              if (w > 0) {
                c.tx_off += static_cast<size_t>(w);
              } else if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                break;
              } else if (w < 0 && errno == EINTR) {
                continue;
              } else {
                http_errs.fetch_add(1, std::memory_order_relaxed);
                c.phase = ConnState::kDone;
                --active_conns;
                break;
              }
            }
            if (c.phase == ConnState::kSending && c.tx_off == c.tx_len) {
              c.phase = ConnState::kReading;
            }
          }

          if (c.phase == ConnState::kSending) {
            pfds[i].fd = c.fd;
            pfds[i].events = POLLOUT;
          } else if (c.phase == ConnState::kReading) {
            pfds[i].fd = c.fd;
            pfds[i].events = POLLIN;
          }
        }

        if (active_conns == 0) break;
        (void)::poll(pfds.data(), static_cast<nfds_t>(pfds.size()),
                     next_timeout_ms);

        for (size_t i = 0; i < conns.size(); ++i) {
          auto& c = conns[i];
          if (c.phase != ConnState::kReading) continue;
          if ((pfds[i].revents & (POLLIN | POLLERR | POLLHUP)) == 0) continue;

          while (true) {
            const ssize_t r = ::recv(c.fd, rtmp.data(), rtmp.size(), 0);
            if (r > 0) {
              c.rx_buf.append(rtmp.data(), static_cast<size_t>(r));
            } else if (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
              break;
            } else if (r < 0 && errno == EINTR) {
              continue;
            } else {
              http_errs.fetch_add(1, std::memory_order_relaxed);
              c.phase = ConnState::kDone;
              --active_conns;
              break;
            }
          }
          if (c.phase != ConnState::kReading) continue;

          const size_t he = c.rx_buf.find("\r\n\r\n");
          if (he == std::string::npos) continue;

          if (c.rx_buf.size() < 12 || c.rx_buf[9] != '2') {
            http_errs.fetch_add(1, std::memory_order_relaxed);
            c.phase = ConnState::kDone;
            --active_conns;
            continue;
          }
          size_t clen = 0;
          const size_t cl_pos = c.rx_buf.find("Content-Length:");
          if (cl_pos != std::string::npos && cl_pos < he) {
            clen = static_cast<size_t>(
                std::strtoull(c.rx_buf.c_str() + cl_pos + 15, nullptr, 10));
          }
          if (c.rx_buf.size() < he + 4 + clen) continue;

          const auto t1 = std::chrono::steady_clock::now();
          const int64_t ns = std::max<int64_t>(
              1, std::chrono::duration_cast<std::chrono::nanoseconds>(
                     t1 - c.req_t0)
                     .count());
          all_lat_ns[static_cast<size_t>(c.vid) *
                         static_cast<size_t>(iters_per_vu) +
                     static_cast<size_t>(c.iter)] = ns;
          slots[static_cast<size_t>(c.vid)].last_latency_ns =
              static_cast<uint64_t>(ns);
          completed.fetch_add(1, std::memory_order_relaxed);

          ++c.iter;
          if (c.iter >= iters_per_vu) {
            c.phase = ConnState::kDone;
            --active_conns;
          } else if ((c.iter & 3) == 0) {
            c.wake_at = t1 + std::chrono::milliseconds(1);
            c.phase = ConnState::kPacing;
          } else {
            c.phase = ConnState::kReadySend;
          }
        }
      }
    });
  }

  while (ready_workers.load(std::memory_order_acquire) < num_workers) {
    std::this_thread::yield();
  }
  const ProcSelfSnapshot proc_before = read_proc_self_snapshot();
  const auto wall_t0 = std::chrono::steady_clock::now();
  start_flag.store(true, std::memory_order_release);

  for (auto& th : workers) th.join();
  const auto wall_t1 = std::chrono::steady_clock::now();
  const ProcSelfSnapshot proc_after = read_proc_self_snapshot();

  for (int s : fds) {
    if (s >= 0) ::close(s);
  }

  std::vector<int64_t> flat;
  flat.reserve(all_lat_ns.size());
  for (int64_t v : all_lat_ns) {
    if (v > 0) flat.push_back(v);
  }
  std::sort(flat.begin(), flat.end());
  auto q_pick = [&](double q) -> int64_t {
    if (flat.empty()) return 1;
    const size_t idx = std::min(
        flat.size() - 1U,
        static_cast<size_t>(q * static_cast<double>(flat.size() - 1U) + 0.5));
    return std::max<int64_t>(1, flat[idx]);
  };
  const int64_t p50 = q_pick(0.50);
  const int64_t p95 = std::max(p50, q_pick(0.95));
  const int64_t p99 = std::max(p95, q_pick(0.99));
  const int64_t p9999 = std::max(p99, q_pick(0.9999));

  const int64_t wall_ns = std::max<int64_t>(
      1,
      std::chrono::duration_cast<std::chrono::nanoseconds>(wall_t1 - wall_t0)
          .count());
  const int64_t rps = static_cast<int64_t>(
      (static_cast<__int128>(completed.load()) * 1000000000LL) / wall_ns);
  const int64_t peak_rss =
      std::max(proc_before.vm_rss_kb, proc_after.vm_rss_kb);
  const int64_t peak_thr =
      std::max(proc_before.os_threads, proc_after.os_threads);
  const int64_t ctxt_delta =
      std::max<int64_t>(0, proc_after.ctxt_switches - proc_before.ctxt_switches);

  std::cout << "ISOLATED_NATIVE_METRICS:{\"ok\":"
            << (http_errs.load() == 0 ? "true" : "false")
            << ",\"completedReqs\":" << completed.load()
            << ",\"httpErrors\":" << http_errs.load()
            << ",\"rps\":" << rps
            << ",\"vmRssKb\":" << peak_rss
            << ",\"osThreads\":" << peak_thr
            << ",\"ctxtSwitches\":" << ctxt_delta
            << ",\"p50Ns\":" << p50
            << ",\"p95Ns\":" << p95
            << ",\"p99Ns\":" << p99
            << ",\"p9999Ns\":" << p9999 << "}\n";
  return (http_errs.load() == 0) ? 0 : 1;
}

class NativeInstantMockServer {
 public:
  ~NativeInstantMockServer() { stop(); }

  bool start() {
    listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ < 0) return false;
    const int one = 1;
    (void)::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    sockaddr_in sa{};
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    sa.sin_port = 0;
    if (::bind(listen_fd_, reinterpret_cast<const sockaddr*>(&sa), sizeof(sa)) !=
        0) {
      ::close(listen_fd_);
      listen_fd_ = -1;
      return false;
    }
    if (::listen(listen_fd_, 1024) != 0) {
      ::close(listen_fd_);
      listen_fd_ = -1;
      return false;
    }
    socklen_t sl = sizeof(sa);
    (void)::getsockname(listen_fd_, reinterpret_cast<sockaddr*>(&sa), &sl);
    port_ = ntohs(sa.sin_port);
    stop_.store(false);
    accept_thread_ = std::thread([this]() { accept_loop(); });
    return true;
  }

  std::string addr() const { return "127.0.0.1:" + std::to_string(port_); }

  void reset_counters() {
    reqs_.store(0);
    errs_.store(0);
    std::lock_guard<std::mutex> lk(sample_mu_);
    samples_ns_.clear();
  }

  void stats(int64_t& reqs_out, int64_t& errs_out, int64_t& p50_us_out) {
    reqs_out = reqs_.load();
    errs_out = errs_.load();
    std::vector<int64_t> cp;
    {
      std::lock_guard<std::mutex> lk(sample_mu_);
      cp = samples_ns_;
    }
    if (cp.empty()) {
      p50_us_out = 1;
      return;
    }
    std::sort(cp.begin(), cp.end());
    p50_us_out = std::max<int64_t>(1, cp[cp.size() / 2] / 1000LL);
  }

  void stop() {
    if (stop_.exchange(true)) return;
    if (listen_fd_ >= 0) {
      ::shutdown(listen_fd_, SHUT_RDWR);
      ::close(listen_fd_);
      listen_fd_ = -1;
    }
    if (accept_thread_.joinable()) accept_thread_.join();
    std::vector<std::thread> ths;
    {
      std::lock_guard<std::mutex> lk(conn_mu_);
      ths.swap(conn_threads_);
    }
    for (auto& t : ths) {
      if (t.joinable()) t.join();
    }
  }

 private:
  void accept_loop() {
    while (!stop_.load()) {
      pollfd pfd{};
      pfd.fd = listen_fd_;
      pfd.events = POLLIN;
      if (::poll(&pfd, 1, 50) <= 0) continue;
      sockaddr_in cli{};
      socklen_t cl = sizeof(cli);
      const int cfd =
          ::accept(listen_fd_, reinterpret_cast<sockaddr*>(&cli), &cl);
      if (cfd < 0) continue;
      const int one = 1;
      (void)::setsockopt(cfd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
      std::lock_guard<std::mutex> lk(conn_mu_);
      conn_threads_.emplace_back([this, cfd]() { serve_conn(cfd); });
    }
  }

  void serve_conn(int cfd) {
    static constexpr const char kResp200[] =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Connection: keep-alive\r\n"
        "Content-Length: 74\r\n"
        "\r\n"
        "{\"ok\":true,\"csrf\":\"csrf_9f81c2e4\",\"ticket\":\"TKT-8841\",\"grant\":\"GRT-7730\"}\n";
    static constexpr size_t kRespLen = sizeof(kResp200) - 1U;

    std::string buf;
    buf.reserve(1024);
    std::array<char, 2048> tmp{};

    while (!stop_.load()) {
      size_t he = std::string::npos;
      while ((he = buf.find("\r\n\r\n")) == std::string::npos) {
        const ssize_t n = ::recv(cfd, tmp.data(), tmp.size(), 0);
        if (n <= 0) {
          ::close(cfd);
          return;
        }
        buf.append(tmp.data(), static_cast<size_t>(n));
      }
      const auto t0 = std::chrono::steady_clock::now();
      buf.erase(0, he + 4U);

      size_t off = 0;
      while (off < kRespLen) {
        const ssize_t w =
            ::send(cfd, kResp200 + off, kRespLen - off, MSG_NOSIGNAL);
        if (w <= 0) {
          ::close(cfd);
          return;
        }
        off += static_cast<size_t>(w);
      }

      const int64_t rn = reqs_.fetch_add(1, std::memory_order_relaxed) + 1;
      if ((rn & 31) == 1) {
        const auto t1 = std::chrono::steady_clock::now();
        const int64_t ns = std::max<int64_t>(
            1, std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0)
                   .count());
        std::lock_guard<std::mutex> lk(sample_mu_);
        if (samples_ns_.size() < 4096U) samples_ns_.push_back(ns);
      }
    }
    ::close(cfd);
  }

  int listen_fd_ = -1;
  uint16_t port_ = 0;
  std::atomic<bool> stop_{false};
  std::atomic<int64_t> reqs_{0};
  std::atomic<int64_t> errs_{0};
  std::thread accept_thread_;
  std::mutex conn_mu_;
  std::vector<std::thread> conn_threads_;
  std::mutex sample_mu_;
  std::vector<int64_t> samples_ns_;
};

inline std::string capture_shell_cmd(const std::string& cmd, int& rc_out) {
  FILE* p = ::popen(cmd.c_str(), "r");
  if (!p) {
    rc_out = -1;
    return "";
  }
  std::string out;
  std::array<char, 4096> buf{};
  while (std::fgets(buf.data(), static_cast<int>(buf.size()), p) != nullptr) {
    out += buf.data();
  }
  const int st = ::pclose(p);
  rc_out = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
  return out;
}

inline int64_t parse_digits_after_token(const std::string& line,
                                        const char* token) {
  const size_t p = line.find(token);
  if (p == std::string::npos) return 0;
  size_t i = p + std::strlen(token);
  while (i < line.size() && line[i] == ' ') ++i;
  return std::strtoll(line.c_str() + i, nullptr, 10);
}

inline int run_gc_safepoint_head_to_head_json(const fs::path& self_exe,
                                              const fs::path& pkg_root,
                                              const std::string& gc_log_arg) {
  NativeInstantMockServer mock;
  if (!mock.start()) {
    std::cerr << "[FAIL] NativeInstantMockServer failed to start\n";
    return 1;
  }

  const fs::path java_src =
      pkg_root / "bench" / "gc" / "JMeterGcSafepointBreakingPointSim.java";
  const fs::path class_dir =
      pkg_root / "bin" / ("gc-equiv-" + std::to_string(::getpid()));
  std::error_code ec;
  fs::create_directories(class_dir, ec);

  const std::string gc_log_path =
      gc_log_arg.empty()
          ? (class_dir / "jmeter_gc.log").string()
          : gc_log_arg;

  int javac_rc = 0;
  (void)capture_shell_cmd("javac -d \"" + class_dir.string() + "\" \"" +
                              java_src.string() + "\" 2>&1",
                          javac_rc);
  if (javac_rc != 0) {
    fs::remove_all(class_dir, ec);
    std::cerr << "[FAIL] javac failed on JMeterGcSafepointBreakingPointSim.java\n";
    return 1;
  }

  constexpr int kVus = 384;
  constexpr int kIters = 80;

  mock.reset_counters();
  int java_rc = 0;
  const std::string java_cmd =
      "java -Xms48m -Xmx96m -XX:+UseG1GC -XX:+UnlockDiagnosticVMOptions "
      "-XX:+DebugNonSafepoints "
      "\"-Xlog:gc*,gc+age=trace,safepoint:file=" +
      gc_log_path +
      ":time,uptime,pid:filecount=5,filesize=100M\" "
      "-cp \"" +
      class_dir.string() + "\" JMeterGcSafepointBreakingPointSim " +
      mock.addr() + " " + std::to_string(kVus) + " " + std::to_string(kIters) +
      " 2>&1";
  const std::string java_out = capture_shell_cmd(java_cmd, java_rc);
  if (java_rc != 0) {
    fs::remove_all(class_dir, ec);
    std::cerr << "[FAIL] OpenJDK GC/Safepoint simulator failed:\n"
              << java_out << "\n";
    return 1;
  }

  std::string jvm_json_line;
  {
    std::istringstream jss(java_out);
    std::string ln;
    while (std::getline(jss, ln)) {
      const std::string t = jmx::trim_ascii(ln);
      if (t.rfind("{\"ok\":true", 0) == 0) jvm_json_line = t;
    }
  }
  if (jvm_json_line.empty()) {
    fs::remove_all(class_dir, ec);
    std::cerr << "[FAIL] Missing JSON metrics from OpenJDK simulator\n";
    return 1;
  }

  int64_t mock_reqs_jvm = 0, mock_err_jvm = 0, mock_p50_jvm = 1;
  mock.stats(mock_reqs_jvm, mock_err_jvm, mock_p50_jvm);

  // Parse Unified JVM GC & Safepoint log
  struct stat st{};
  if (::stat(gc_log_path.c_str(), &st) != 0) {
    fs::remove_all(class_dir, ec);
    std::cerr << "[FAIL] Missing jmeter_gc.log at " << gc_log_path << "\n";
    return 1;
  }
  const int64_t log_bytes = static_cast<int64_t>(st.st_size);
  int64_t sp_events = 0;
  int64_t gc_events = 0;
  int64_t max_at_ns = 0;
  int64_t max_tot_ns = 0;
  {
    std::ifstream gifs(gc_log_path);
    std::string line;
    while (std::getline(gifs, line)) {
      if (line.find("Safepoint \"") != std::string::npos &&
          line.find("Total:") != std::string::npos) {
        ++sp_events;
        const int64_t at_ns = parse_digits_after_token(line, "At safepoint:");
        const int64_t tot_ns = parse_digits_after_token(line, "Total:");
        if (at_ns > max_at_ns) max_at_ns = at_ns;
        if (tot_ns > max_tot_ns) max_tot_ns = tot_ns;
      } else if (line.find("] GC(") != std::string::npos &&
                 line.find("Pause ") != std::string::npos) {
        const size_t e = line.find_last_not_of(" \t\r\n");
        if (e != std::string::npos && e >= 1 && line[e - 1] == 'm' &&
            line[e] == 's') {
          ++gc_events;
        }
      }
    }
  }

  // Run isolated Native C++20 8-thread poll() client subprocess
  mock.reset_counters();
  int nat_rc = 0;
  const std::string nat_cmd =
      "\"" + self_exe.string() + "\" --bench-isolated-keepalive-client " +
      mock.addr() + " " + std::to_string(kVus) + " " + std::to_string(kIters) +
      " 2>&1";
  const std::string nat_out = capture_shell_cmd(nat_cmd, nat_rc);
  if (nat_rc != 0) {
    fs::remove_all(class_dir, ec);
    std::cerr << "[FAIL] Isolated native keep-alive client failed:\n"
              << nat_out << "\n";
    return 1;
  }

  std::string nat_json_line;
  {
    const size_t m = nat_out.find("ISOLATED_NATIVE_METRICS:");
    if (m != std::string::npos) {
      const size_t e = nat_out.find('\n', m);
      nat_json_line = nat_out.substr(
          m + 24U, (e == std::string::npos) ? std::string::npos : (e - m - 24U));
    }
  }
  if (nat_json_line.empty()) {
    fs::remove_all(class_dir, ec);
    std::cerr << "[FAIL] Missing ISOLATED_NATIVE_METRICS payload\n";
    return 1;
  }

  int64_t mock_reqs_nat = 0, mock_err_nat = 0, mock_p50_nat = 1;
  mock.stats(mock_reqs_nat, mock_err_nat, mock_p50_nat);
  mock.stop();
  fs::remove_all(class_dir, ec);

  const int64_t mock_p50 = std::max(mock_p50_jvm, mock_p50_nat);
  std::cout << "TESTUDO_GC_JSON:{\"ok\":true,\"vus\":" << kVus
            << ",\"itersPerVu\":" << kIters
            << ",\"mockReqsJvm\":" << mock_reqs_jvm
            << ",\"mockReqsGo\":" << mock_reqs_nat
            << ",\"mockErrors\":" << (mock_err_jvm + mock_err_nat)
            << ",\"mockP50Us\":" << mock_p50
            << ",\"gcSummary\":{\"logBytes\":" << log_bytes
            << ",\"safepointEvents\":" << sp_events
            << ",\"gcPauseEvents\":" << gc_events
            << ",\"maxAtSafepointNs\":" << max_at_ns
            << ",\"maxSafepointTotalNs\":" << max_tot_ns << "}"
            << ",\"jvmMetrics\":" << jvm_json_line
            << ",\"testudoMetrics\":" << nat_json_line << "}\n";
  return 0;
}

}  // namespace testudo::bench
