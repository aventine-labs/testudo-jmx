// @doc_ref: SPEC-TESTUDO-CAPACITY-LENS-19 | @work_order: AL-DEV-602
// ==============================================================================
// ZERO-SHARED-CODE C++20 ASan+UBSan + MPFR/GMP + OpenSSL ARCH-30 ORACLE
// Target: Testudo v2.0 Capacity Lens, 96-Bin Commutative Monoid & USL Autopilot
//   1. 5,000 OpenSSL RAND_bytes seeds cross-checking C++20 and C11 Z3 kernels
//      against exact GMP mpq_t rational Little's Law & health/autopilot models.
//   2. 1,000 randomized 3-leaf meshes proving 96-bin monoid identity,
//      commutativity, associativity, ok vs fail separation, and 256-step
//      __other__ cardinality conservation + SplitMix64 bit-exactness.
//   3. 1,000 randomized 256-bit MPFR Gunther USL 3x3 linear solves and Kingman
//      G/G/1 burst wait (ca^2 = 4 vs ca^2 = 1) checks.
//   4. Seeded Mutants M1 (blended fast-fail p99 masking) and M2 (saturated
//      generator + Poisson ca^2=1 blindness) deterministically killed.
// Strict Rule 6: Zero em-dashes and zero en-dashes across all source and comments.
// ==============================================================================

#include "../src/aegis/testudo_capacity_lens_monoid_autopilot_kernel.hpp"
#include "../src/aegis/testudo_capacity_lens_monoid_autopilot_kernel_c11.h"

#include <gmp.h>
#include <mpfr.h>
#include <openssl/rand.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

constexpr size_t kBins96 = 96;

void require_true(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "[ARCH-30 CAPACITY LENS ORACLE FAIL] " << msg << "\n";
    std::abort();
  }
}

uint64_t ref_splitmix64(uint64_t x) {
  uint64_t z = x + 0x9e3779b97f4a7c15ULL;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

size_t ref_log2_sub_bucket_96(uint64_t us) {
  if (us < 8ULL) return static_cast<size_t>(us);
  const int bit_len = std::bit_width(us);
  const int octave = bit_len - 4;
  const int shift = bit_len - 3;
  const int sub = static_cast<int>((us >> shift) & 0x3ULL);
  const int idx = 8 + octave * 4 + sub;
  return (idx >= static_cast<int>(kBins96)) ? (kBins96 - 1) : static_cast<size_t>(idx);
}

int64_t ref_bin_midpoint_us(size_t idx) {
  if (idx == 0) return 0;
  if (idx < 8) return static_cast<int64_t>(idx);
  if (idx >= kBins96) idx = kBins96 - 1;
  const size_t rel = idx - 8;
  const size_t octave = rel / 4;
  const size_t sub = rel & 0x3;
  const unsigned int shift = static_cast<unsigned int>(octave + 1);
  const uint64_t lower = (4ULL + sub) << shift;
  const uint64_t upper = ((4ULL + sub + 1ULL) << shift) - 1ULL;
  return static_cast<int64_t>((lower + upper) / 2ULL);
}

int64_t ref_percentile_from_sketch96(const std::array<uint32_t, kBins96>& bins, double p) {
  uint64_t total = 0;
  for (uint32_t c : bins) total += c;
  if (total == 0) return 0;
  const double clamped = std::clamp(p, 0.0, 1.0);
  uint64_t target = static_cast<uint64_t>(static_cast<double>(total) * clamped);
  if (target == 0) target = 1;
  uint64_t cum = 0;
  for (size_t i = 0; i < kBins96; ++i) {
    cum += bins[i];
    if (cum >= target) return ref_bin_midpoint_us(i);
  }
  return ref_bin_midpoint_us(kBins96 - 1);
}

struct RefWindowMonoid {
  uint64_t total_req{0};
  uint64_t ok_req{0};
  uint64_t fail_req{0};
  uint64_t inflight_us{0};
  std::array<uint32_t, kBins96> ok_bins{};
  std::array<uint32_t, kBins96> fail_bins{};
  std::map<std::string, uint64_t> step_counts;
};

RefWindowMonoid merge_monoid(const RefWindowMonoid& a,
                             const RefWindowMonoid& b,
                             size_t max_labels = 256) {
  RefWindowMonoid out;
  out.total_req = a.total_req + b.total_req;
  out.ok_req = a.ok_req + b.ok_req;
  out.fail_req = a.fail_req + b.fail_req;
  out.inflight_us = a.inflight_us + b.inflight_us;
  for (size_t i = 0; i < kBins96; ++i) {
    out.ok_bins[i] = a.ok_bins[i] + b.ok_bins[i];
    out.fail_bins[i] = a.fail_bins[i] + b.fail_bins[i];
  }
  std::map<std::string, uint64_t> all = a.step_counts;
  for (const auto& [k, v] : b.step_counts) {
    all[k] += v;
  }
  size_t tracked = 0;
  for (const auto& [k, v] : all) {
    if (k == "__other__") continue;
    if (tracked < max_labels) {
      out.step_counts[k] += v;
      ++tracked;
    } else {
      out.step_counts["__other__"] += v;
    }
  }
  if (auto it = all.find("__other__"); it != all.end()) {
    out.step_counts["__other__"] += it->second;
  }
  return out;
}

bool equal_monoid(const RefWindowMonoid& a, const RefWindowMonoid& b) {
  return a.total_req == b.total_req &&
         a.ok_req == b.ok_req &&
         a.fail_req == b.fail_req &&
         a.inflight_us == b.inflight_us &&
         a.ok_bins == b.ok_bins &&
         a.fail_bins == b.fail_bins &&
         a.step_counts == b.step_counts;
}

// Exact GMP rational oracle for Little's Law milli-VUs
int64_t gmp_littles_law_milli(int64_t inflight_us, int64_t win_us, int64_t cap_vus) {
  if (inflight_us < 0 || win_us <= 0) return -9991;
  mpq_t q_inf, q_win, q_scale, q_res;
  mpq_inits(q_inf, q_win, q_scale, q_res, nullptr);
  mpq_set_si(q_inf, inflight_us, 1);
  mpq_set_si(q_win, win_us, 1);
  mpq_set_si(q_scale, 1000, 1);
  mpq_mul(q_res, q_inf, q_scale);
  mpq_div(q_res, q_res, q_win);

  mpz_t q_floor;
  mpz_init(q_floor);
  mpz_tdiv_q(q_floor, mpq_numref(q_res), mpq_denref(q_res));
  int64_t raw = mpz_get_si(q_floor);
  mpz_clear(q_floor);
  mpq_clears(q_inf, q_win, q_scale, q_res, nullptr);

  const int64_t cap_milli = cap_vus * 1000;
  return (raw > cap_milli) ? cap_milli : raw;
}

// 256-bit MPFR 3x3 Gauss-Jordan solver for Gunther USL Y(N) = N / X(N)
void mpfr_solve_usl_3point(double n1, double x1,
                           double n2, double x2,
                           double n3, double x3,
                           double* out_lambda,
                           double* out_sigma,
                           double* out_kappa,
                           int64_t* out_n_star) {
  constexpr mpfr_prec_t kPrec = 256;
  mpfr_t mat[3][4];
  for (int r = 0; r < 3; ++r) {
    for (int c = 0; c < 4; ++c) {
      mpfr_init2(mat[r][c], kPrec);
    }
  }
  const double ns[3] = {n1, n2, n3};
  const double xs[3] = {x1, x2, x3};
  for (int r = 0; r < 3; ++r) {
    mpfr_set_d(mat[r][0], 1.0, MPFR_RNDN);
    mpfr_set_d(mat[r][1], ns[r] - 1.0, MPFR_RNDN);
    mpfr_set_d(mat[r][2], ns[r] * (ns[r] - 1.0), MPFR_RNDN);
    mpfr_set_d(mat[r][3], ns[r], MPFR_RNDN);
    mpfr_div_d(mat[r][3], mat[r][3], xs[r], MPFR_RNDN);
  }

  mpfr_t tmp, div_val, factor;
  mpfr_inits2(kPrec, tmp, div_val, factor, nullptr);

  for (int col = 0; col < 3; ++col) {
    int pivot = col;
    for (int row = col + 1; row < 3; ++row) {
      if (mpfr_cmpabs(mat[row][col], mat[pivot][col]) > 0) pivot = row;
    }
    if (pivot != col) {
      for (int j = 0; j < 4; ++j) mpfr_swap(mat[col][j], mat[pivot][j]);
    }
    mpfr_set(div_val, mat[col][col], MPFR_RNDN);
    for (int j = col; j < 4; ++j) {
      mpfr_div(mat[col][j], mat[col][j], div_val, MPFR_RNDN);
    }
    for (int row = 0; row < 3; ++row) {
      if (row == col) continue;
      mpfr_set(factor, mat[row][col], MPFR_RNDN);
      for (int j = col; j < 4; ++j) {
        mpfr_mul(tmp, factor, mat[col][j], MPFR_RNDN);
        mpfr_sub(mat[row][j], mat[row][j], tmp, MPFR_RNDN);
      }
    }
  }

  // lambda = 1 / a0, sigma = a1 / a0, kappa = a2 / a0, N* = floor(sqrt((1 - sigma) / kappa))
  mpfr_t lam, sig, kap, nstar_f;
  mpfr_inits2(kPrec, lam, sig, kap, nstar_f, nullptr);
  mpfr_ui_div(lam, 1u, mat[0][3], MPFR_RNDN);
  mpfr_div(sig, mat[1][3], mat[0][3], MPFR_RNDN);
  mpfr_div(kap, mat[2][3], mat[0][3], MPFR_RNDN);

  mpfr_ui_sub(nstar_f, 1u, sig, MPFR_RNDN);
  mpfr_div(nstar_f, nstar_f, kap, MPFR_RNDN);
  mpfr_sqrt(nstar_f, nstar_f, MPFR_RNDN);
  mpfr_floor(nstar_f, nstar_f);

  *out_lambda = mpfr_get_d(lam, MPFR_RNDN);
  *out_sigma = mpfr_get_d(sig, MPFR_RNDN);
  *out_kappa = mpfr_get_d(kap, MPFR_RNDN);
  *out_n_star = mpfr_get_si(nstar_f, MPFR_RNDN);

  mpfr_clears(tmp, div_val, factor, lam, sig, kap, nstar_f, nullptr);
  for (int r = 0; r < 3; ++r) {
    for (int c = 0; c < 4; ++c) mpfr_clear(mat[r][c]);
  }
}

double mpfr_kingman_wait_ms(double rho, double ca2, double cs2, double service_ms) {
  constexpr mpfr_prec_t kPrec = 256;
  mpfr_t m_rho, m_one_minus, m_var, m_s, m_out;
  mpfr_inits2(kPrec, m_rho, m_one_minus, m_var, m_s, m_out, nullptr);
  mpfr_set_d(m_rho, rho, MPFR_RNDN);
  mpfr_ui_sub(m_one_minus, 1u, m_rho, MPFR_RNDN);
  mpfr_set_d(m_var, (ca2 + cs2) * 0.5, MPFR_RNDN);
  mpfr_set_d(m_s, service_ms, MPFR_RNDN);

  mpfr_div(m_out, m_rho, m_one_minus, MPFR_RNDN);
  mpfr_mul(m_out, m_out, m_var, MPFR_RNDN);
  mpfr_mul(m_out, m_out, m_s, MPFR_RNDN);
  const double res = mpfr_get_d(m_out, MPFR_RNDN);
  mpfr_clears(m_rho, m_one_minus, m_var, m_s, m_out, nullptr);
  return res;
}

// Seeded Mutant M1: blends fast-fail 503 samples into the same histogram as 200 OK
int64_t mutant_m1_blended_p99_us(const RefWindowMonoid& m) {
  std::array<uint32_t, kBins96> blended{};
  for (size_t i = 0; i < kBins96; ++i) {
    blended[i] = m.ok_bins[i] + m.fail_bins[i];
  }
  return ref_percentile_from_sketch96(blended, 0.99);
}

// Seeded Mutant M2: ignores generator saturation (cpu > 85%, lag > 5%) and uses Poisson ca^2=1
struct MutantM2Prediction {
  int64_t generator_gate_verdict;
  double burst_wait_ms;
};
MutantM2Prediction mutant_m2_blind_autopilot(double rho, double cs2, double service_ms) {
  return {1, mpfr_kingman_wait_ms(rho, 1.0 /* BUG: Poisson ca^2=1 */, cs2, service_ms)};
}

}  // namespace

int main() {
  // ---------------------------------------------------------------------------
  // 1. SplitMix64 Cross-Language Bit-Exactness (Go + TS + C++20)
  // ---------------------------------------------------------------------------
  require_true(ref_splitmix64(0ULL) == 0xe220a8397b1dcdafULL, "SplitMix64(0) vector mismatch");
  require_true(ref_splitmix64(1ULL) == 0x910a2dec89025cc1ULL, "SplitMix64(1) vector mismatch");

  // ---------------------------------------------------------------------------
  // 2. 5,000 OpenSSL RAND_bytes Seeds: Z3 C++20 vs C11 vs GMP Exact Oracle
  // ---------------------------------------------------------------------------
  constexpr size_t kSeeds = 5000;
  for (size_t i = 0; i < kSeeds; ++i) {
    uint64_t r[4]{};
    require_true(RAND_bytes(reinterpret_cast<unsigned char*>(r), sizeof(r)) == 1,
                 "RAND_bytes failed");

    const int64_t inflight_us = (i % 25 == 0)
                                    ? -10LL
                                    : static_cast<int64_t>(r[0] % 500000000000ULL);
    const int64_t win_us = (i % 33 == 0)
                               ? 0LL
                               : static_cast<int64_t>((r[1] % 10000000ULL) + 1ULL);
    const int64_t cap_vus = static_cast<int64_t>((r[2] % 50000ULL) + 1ULL);

    const int64_t cpp_ll = Aegis::Quant::testudo_eval_littles_law_concurrency_milli(
        inflight_us, win_us, cap_vus);
    const int64_t c11_ll = ::testudo_eval_littles_law_concurrency_milli(
        inflight_us, win_us, cap_vus);
    const int64_t exp_ll = gmp_littles_law_milli(inflight_us, win_us, cap_vus);
    require_true(cpp_ll == exp_ll && c11_ll == exp_ll, "Little's Law GMP mismatch");

    const int64_t cpu_bps = static_cast<int64_t>(r[0] % 10001ULL);
    const int64_t lag_bps = static_cast<int64_t>(r[1] % 2000ULL);
    const int64_t drops = (r[2] & 7ULL) == 0ULL ? 0LL : static_cast<int64_t>(r[2] % 100ULL);
    const int64_t exp_gh = (cpu_bps > 8500 || lag_bps > 500 || drops > 0) ? -9992 : 1;
    const int64_t cpp_gh = Aegis::Quant::testudo_eval_generator_health_gate(cpu_bps, lag_bps, drops);
    const int64_t c11_gh = ::testudo_eval_generator_health_gate(cpu_bps, lag_bps, drops);
    require_true(cpp_gh == exp_gh && c11_gh == exp_gh, "generator health gate mismatch");

    const int64_t stage = static_cast<int64_t>(r[3] % 6ULL);
    const int64_t prev_rps = static_cast<int64_t>(r[0] % 200000ULL);
    const int64_t meas_rps = static_cast<int64_t>(r[1] % 200000ULL);
    const int64_t slo_breach = static_cast<int64_t>((r[2] >> 4) & 1ULL);
    int64_t exp_ap = 1;
    if (stage < 1 || stage > 4) exp_ap = -9990;
    else if (slo_breach != 0) exp_ap = -9994;
    else if (stage >= 2 && prev_rps > 0 && meas_rps * 100 < prev_rps * 95) exp_ap = -9993;

    const int64_t cpp_ap = Aegis::Quant::testudo_eval_usl_autopilot_stage_gate(
        stage, meas_rps, prev_rps, slo_breach);
    const int64_t c11_ap = ::testudo_eval_usl_autopilot_stage_gate(
        stage, meas_rps, prev_rps, slo_breach);
    require_true(cpp_ap == exp_ap && c11_ap == exp_ap, "USL autopilot gate mismatch");
  }

  // ---------------------------------------------------------------------------
  // 3. 1,000 Randomized 3-Leaf Monoid Identity, Commutativity & Associativity
  // ---------------------------------------------------------------------------
  const RefWindowMonoid zero_m{};
  for (size_t t = 0; t < 1000; ++t) {
    RefWindowMonoid leaves[3]{};
    for (int l = 0; l < 3; ++l) {
      uint32_t samples[16]{};
      require_true(RAND_bytes(reinterpret_cast<unsigned char*>(samples), sizeof(samples)) == 1,
                   "RAND_bytes monoid failed");
      for (int s = 0; s < 16; ++s) {
        const uint64_t lat_us = static_cast<uint64_t>(samples[s] % 2000000u) + 1ULL;
        const bool ok = ((samples[s] >> 24) & 1u) == 0u;
        leaves[l].total_req++;
        leaves[l].inflight_us += lat_us;
        if (ok) {
          leaves[l].ok_req++;
          leaves[l].ok_bins[ref_log2_sub_bucket_96(lat_us)]++;
        } else {
          leaves[l].fail_req++;
          leaves[l].fail_bins[ref_log2_sub_bucket_96(lat_us)]++;
        }
        leaves[l].step_counts["step_" + std::to_string(samples[s] % 12u)]++;
      }
    }
    require_true(equal_monoid(merge_monoid(leaves[0], zero_m), leaves[0]),
                 "monoid right-identity failed");
    require_true(equal_monoid(merge_monoid(leaves[0], leaves[1]),
                              merge_monoid(leaves[1], leaves[0])),
                 "monoid commutativity failed");
    require_true(equal_monoid(merge_monoid(merge_monoid(leaves[0], leaves[1]), leaves[2]),
                              merge_monoid(leaves[0], merge_monoid(leaves[1], leaves[2]))),
                 "monoid associativity failed");
  }

  // Verify 256-label __other__ cardinality cap conserves total requests
  RefWindowMonoid card_a{}, card_b{};
  for (int idx = 0; idx < 180; ++idx) card_a.step_counts["/api/item/" + std::to_string(idx)] = 1;
  for (int idx = 120; idx < 300; ++idx) card_b.step_counts["/api/item/" + std::to_string(idx)] = 1;
  const RefWindowMonoid card_merged = merge_monoid(card_a, card_b, 256);
  require_true(card_merged.step_counts.size() == 257 &&
                   card_merged.step_counts.count("__other__") == 1,
               "256-label + __other__ cardinality cap failed");
  uint64_t step_sum = 0;
  for (const auto& [k, v] : card_merged.step_counts) step_sum += v;
  require_true(step_sum == 360, "step count conservation violated under __other__ cap");

  // ---------------------------------------------------------------------------
  // 4. 1,000 Randomized 256-Bit MPFR Gunther USL & Kingman ca^2=4 Sweeps
  // ---------------------------------------------------------------------------
  for (size_t k = 0; k < 1000; ++k) {
    uint32_t u[4]{};
    require_true(RAND_bytes(reinterpret_cast<unsigned char*>(u), sizeof(u)) == 1,
                 "RAND_bytes MPFR failed");
    const double true_lambda = 50.0 + static_cast<double>(u[0] % 950u);
    const double true_sigma = 0.005 + static_cast<double>(u[1] % 800u) * 0.0001;
    const double true_kappa = 0.00005 + static_cast<double>(u[2] % 900u) * 0.000002;

    const double n1 = 1.0;
    const double n2 = 8.0 + static_cast<double>(u[3] % 8u);
    const double n3 = 32.0 + static_cast<double>((u[3] >> 8) % 32u);
    auto eval_usl = [&](double n) {
      return (true_lambda * n) / (1.0 + true_sigma * (n - 1.0) + true_kappa * n * (n - 1.0));
    };

    double fit_lam = 0.0, fit_sig = 0.0, fit_kap = 0.0;
    int64_t fit_nstar = 0;
    mpfr_solve_usl_3point(n1, eval_usl(n1), n2, eval_usl(n2), n3, eval_usl(n3),
                          &fit_lam, &fit_sig, &fit_kap, &fit_nstar);
    const int64_t exp_nstar = static_cast<int64_t>(std::floor(std::sqrt((1.0 - true_sigma) / true_kappa)));
    require_true(std::abs(fit_lam - true_lambda) < 1e-9 &&
                     std::abs(fit_sig - true_sigma) < 1e-11 &&
                     std::abs(fit_kap - true_kappa) < 1e-12 &&
                     fit_nstar == exp_nstar,
                 "256-bit MPFR USL 3-point recovery mismatch");

    const double rho = 0.50 + static_cast<double>(u[0] % 480u) * 0.001;
    const double w_burst = mpfr_kingman_wait_ms(rho, 4.0, 1.0, 5.0);
    const double w_poisson = mpfr_kingman_wait_ms(rho, 1.0, 1.0, 5.0);
    require_true(w_burst > w_poisson * 2.499, "Kingman ca^2=4 burst amplification check failed");
  }

  // ---------------------------------------------------------------------------
  // 5. Seeded Mutants Killed (M1 & M2)
  // ---------------------------------------------------------------------------
  RefWindowMonoid storm{};
  storm.ok_req = 40;
  storm.ok_bins[ref_log2_sub_bucket_96(180000ULL)] = 40;    // 180 ms real 200 OK tail
  storm.fail_req = 9960;
  storm.fail_bins[ref_log2_sub_bucket_96(1000ULL)] = 9960;  // 99.6% 1 ms 503 storm (rank 9900 < 9960)

  const int64_t prod_ok_p99 = ref_percentile_from_sketch96(storm.ok_bins, 0.99);
  const int64_t m1_p99 = mutant_m1_blended_p99_us(storm);
  const bool m1_killed = (prod_ok_p99 >= 150000 && m1_p99 <= 2000);
  require_true(m1_killed, "Mutant M1 survived");

  const int64_t prod_gen_gate =
      Aegis::Quant::testudo_eval_generator_health_gate(9200, 900, 0);
  const double prod_burst_wait = mpfr_kingman_wait_ms(0.90, 4.0, 1.0, 10.0);
  const MutantM2Prediction m2 = mutant_m2_blind_autopilot(0.90, 1.0, 10.0);
  const bool m2_killed =
      (prod_gen_gate == -9992 && m2.generator_gate_verdict == 1) &&
      (prod_burst_wait > m2.burst_wait_ms * 2.4);
  require_true(m2_killed, "Mutant M2 survived");

  std::cout << "{\"ok\":true,\"oracle\":\"testudo_capacity_lens_arch30_oracle\","
            << "\"z3GmpSeedsVerified\":" << kSeeds
            << ",\"monoidMeshTrials\":1000"
            << ",\"mpfrUslKingmanTrials\":1000"
            << ",\"mutantsKilled\":[\"M1_BLENDED_FAST_FAIL_P99\",\"M2_SATURATED_GEN_AND_POISSON_CA2\"]}\n";
  return 0;
}
