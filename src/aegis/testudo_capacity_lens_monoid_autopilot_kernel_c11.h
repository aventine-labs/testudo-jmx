/* ==========================================================================
 * AEGIS STAGE-2 C11 SHARED-MEMORY & SPSC HEADER (bin/aegisc v2.2.0)
 * Source File: testudo_capacity_lens_monoid_autopilot_kernel.aeg
 * ABI Schema SHA-256: 24cf42d7b30c836948fcde4a05987ca1a3d849b18854c6a2c4a9f79f0005d36a
 * Strict Rule 6: Zero em-dashes and zero en-dashes.
 * ========================================================================== */

#ifndef AEGIS_C11_TESTUDO_CAPACITY_LENS_MONOID_AUTOPILOT_KERNEL_H_INCLUDED
#define AEGIS_C11_TESTUDO_CAPACITY_LENS_MONOID_AUTOPILOT_KERNEL_H_INCLUDED

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>
#include <limits.h>
#ifndef __cplusplus
#include <stdatomic.h>
#endif

#define AEGIS_ABI_SCHEMA_HASH_TESTUDO_CAPACITY_LENS_MONOID_AUTOPILOT_KERNEL "24cf42d7b30c836948fcde4a05987ca1a3d849b18854c6a2c4a9f79f0005d36a"

#ifndef AEGIS_C11_CHECKED_RUNTIME_GUARD
#define AEGIS_C11_CHECKED_RUNTIME_GUARD
static inline void aegis_c11_trap(void) { abort(); }
static inline int64_t aegis_c11_add_i64(int64_t a, int64_t b) {
    int64_t r = 0;
    if (__builtin_add_overflow(a, b, &r)) { aegis_c11_trap(); }
    return r;
}
static inline uint64_t aegis_c11_add_u64(uint64_t a, uint64_t b) {
    uint64_t r = 0;
    if (__builtin_add_overflow(a, b, &r)) { aegis_c11_trap(); }
    return r;
}
static inline int64_t aegis_c11_sub_i64(int64_t a, int64_t b) {
    int64_t r = 0;
    if (__builtin_sub_overflow(a, b, &r)) { aegis_c11_trap(); }
    return r;
}
static inline uint64_t aegis_c11_sub_u64(uint64_t a, uint64_t b) {
    uint64_t r = 0;
    if (__builtin_sub_overflow(a, b, &r)) { aegis_c11_trap(); }
    return r;
}
static inline int64_t aegis_c11_mul_i64(int64_t a, int64_t b) {
    int64_t r = 0;
    if (__builtin_mul_overflow(a, b, &r)) { aegis_c11_trap(); }
    return r;
}
static inline uint64_t aegis_c11_mul_u64(uint64_t a, uint64_t b) {
    uint64_t r = 0;
    if (__builtin_mul_overflow(a, b, &r)) { aegis_c11_trap(); }
    return r;
}
static inline int64_t aegis_c11_neg_i64(int64_t a) {
    int64_t r = 0;
    if (__builtin_sub_overflow((int64_t)0, a, &r)) { aegis_c11_trap(); }
    return r;
}
static inline int64_t aegis_c11_div_i64(int64_t a, int64_t b) {
    if (b == 0 || (a == INT64_MIN && b == -1)) { aegis_c11_trap(); }
    return a / b;
}
static inline uint64_t aegis_c11_div_u64(uint64_t a, uint64_t b) {
    if (b == 0ULL) { aegis_c11_trap(); }
    return a / b;
}
static inline int64_t aegis_c11_rem_i64(int64_t a, int64_t b) {
    if (b == 0 || (a == INT64_MIN && b == -1)) { aegis_c11_trap(); }
    return a % b;
}
static inline uint64_t aegis_c11_rem_u64(uint64_t a, uint64_t b) {
    if (b == 0ULL) { aegis_c11_trap(); }
    return a % b;
}
static inline int64_t aegis_c11_shl_i64(int64_t a, int64_t b, bool b_signed) {
    if ((b_signed && b < 0) || (uint64_t)b >= 64ULL) { aegis_c11_trap(); }
    return (int64_t)((uint64_t)a << (unsigned int)b);
}
static inline uint64_t aegis_c11_shl_u64(uint64_t a, uint64_t b, bool b_signed) {
    if ((b_signed && (int64_t)b < 0) || b >= 64ULL) { aegis_c11_trap(); }
    return a << (unsigned int)b;
}
static inline int64_t aegis_c11_shr_i64(int64_t a, int64_t b, bool b_signed) {
    if ((b_signed && b < 0) || (uint64_t)b >= 64ULL) { aegis_c11_trap(); }
    return a >> (unsigned int)b;
}
static inline uint64_t aegis_c11_shr_u64(uint64_t a, uint64_t b, bool b_signed) {
    if ((b_signed && (int64_t)b < 0) || b >= 64ULL) { aegis_c11_trap(); }
    return a >> (unsigned int)b;
}
static inline int64_t aegis_c11_cast_s(int64_t v, bool src_signed, int64_t smin, int64_t smax) {
    if (!src_signed) {
        if ((uint64_t)v > (uint64_t)smax) { aegis_c11_trap(); }
        return v;
    }
    if (v < smin || v > smax) { aegis_c11_trap(); }
    return v;
}
static inline uint64_t aegis_c11_cast_u(uint64_t v, bool src_signed, uint64_t umax) {
    if (src_signed && (int64_t)v < 0) { aegis_c11_trap(); }
    if (v > umax) { aegis_c11_trap(); }
    return v;
}
static inline int64_t aegis_c11_abs_i64(int64_t x) {
    if (x == INT64_MIN) { aegis_c11_trap(); }
    return x < 0 ? -x : x;
}
static inline int64_t aegis_c11_min_i64(int64_t a, int64_t b) { return a < b ? a : b; }
static inline int64_t aegis_c11_max_i64(int64_t a, int64_t b) { return a > b ? a : b; }
static inline int64_t aegis_c11_clamp_i64(int64_t x, int64_t lo, int64_t hi) {
    if (lo > hi) { aegis_c11_trap(); }
    return x < lo ? lo : (x > hi ? hi : x);
}
static inline uint32_t aegis_c11_rotl_u32(uint32_t x, uint32_t r) {
    unsigned int s = r & 31u;
    return s == 0u ? x : ((x << s) | (x >> (32u - s)));
}
static inline uint32_t aegis_c11_rotr_u32(uint32_t x, uint32_t r) {
    unsigned int s = r & 31u;
    return s == 0u ? x : ((x >> s) | (x << (32u - s)));
}
static inline uint64_t aegis_c11_rotl_u64(uint64_t x, uint64_t r) {
    unsigned int s = (unsigned int)(r & 63ULL);
    return s == 0u ? x : ((x << s) | (x >> (64u - s)));
}
static inline uint64_t aegis_c11_rotr_u64(uint64_t x, uint64_t r) {
    unsigned int s = (unsigned int)(r & 63ULL);
    return s == 0u ? x : ((x >> s) | (x << (64u - s)));
}
static inline uint64_t aegis_c11_commit_fnv1a_64(uint64_t u) {
    uint64_t h = 0xcbf29ce484222325ULL;
    for (int i = 0; i < 8; ++i) {
        h = (h ^ ((u >> (i * 8)) & 0xffULL)) * 0x100000001b3ULL;
    }
    return h;
}
static inline uint64_t aegis_c11_isqrt_u64(uint64_t n) {
    if (n < 2ULL) { return n; }
    uint64_t op = n, res = 0ULL, one = 1ULL << 62;
    while (one > op) { one >>= 2; }
    while (one != 0ULL) {
        if (op >= res + one) {
            op -= res + one;
            res = (res >> 1) + one;
        } else {
            res >>= 1;
        }
        one >>= 2;
    }
    return res;
}
#if defined(__SIZEOF_INT128__)
__extension__ typedef __int128 aegis_c11_i128;
static inline int64_t aegis_c11_mul_div_i64(int64_t a, int64_t b, int64_t d) {
    if (d == 0) { aegis_c11_trap(); }
    aegis_c11_i128 q = ((aegis_c11_i128)a * (aegis_c11_i128)b) / (aegis_c11_i128)d;
    if (q < (aegis_c11_i128)INT64_MIN || q > (aegis_c11_i128)INT64_MAX) { aegis_c11_trap(); }
    return (int64_t)q;
}
static inline int64_t aegis_c11_mul_div_round_i64(int64_t a, int64_t b, int64_t d) {
    if (d == 0) { aegis_c11_trap(); }
    aegis_c11_i128 prod = (aegis_c11_i128)a * (aegis_c11_i128)b;
    aegis_c11_i128 q = prod / (aegis_c11_i128)d;
    aegis_c11_i128 rem = prod % (aegis_c11_i128)d;
    aegis_c11_i128 abs_rem2 = (rem < 0 ? -rem : rem) * 2;
    aegis_c11_i128 abs_d = d < 0 ? -(aegis_c11_i128)d : (aegis_c11_i128)d;
    if (abs_rem2 >= abs_d) {
        if ((prod > 0 && d > 0) || (prod < 0 && d < 0)) {
            q += 1;
        } else if (prod != 0) {
            q -= 1;
        }
    }
    if (q < (aegis_c11_i128)INT64_MIN || q > (aegis_c11_i128)INT64_MAX) { aegis_c11_trap(); }
    return (int64_t)q;
}
#else
static inline int64_t aegis_c11_mul_div_i64(int64_t a, int64_t b, int64_t d) {
    return aegis_c11_div_i64(aegis_c11_mul_i64(a, b), d);
}
static inline int64_t aegis_c11_mul_div_round_i64(int64_t a, int64_t b, int64_t d) {
    return aegis_c11_div_i64(aegis_c11_mul_i64(a, b), d);
}
#endif
static inline uint64_t aegis_c11_assert_eq(int64_t a, int64_t b) {
    if (a != b) { aegis_c11_trap(); }
    return 1ULL;
}
#endif /* AEGIS_C11_CHECKED_RUNTIME_GUARD */


#ifdef __cplusplus
#define AEGIS_C11_ALIGNAS(n) alignas(n)
#else
#define AEGIS_C11_ALIGNAS(n) _Alignas(n)
#endif

typedef struct TestudoCapacityLensState64 {
    AEGIS_C11_ALIGNAS(64) uint64_t merged_windows_u64;
    uint64_t total_ok_samples_u64;
    uint64_t total_fail_samples_u64;
    uint64_t littles_law_milli_vus_u64;
    uint64_t predicted_n_star_vus_u64;
    uint64_t autopilot_stage_u64;
    int64_t last_generator_verdict_i64;
    int64_t last_autopilot_verdict_i64;
} TestudoCapacityLensState64;
#ifndef __cplusplus
_Static_assert(sizeof(TestudoCapacityLensState64) == 64, "TestudoCapacityLensState64 slot size mismatch");
#endif

static inline int64_t testudo_eval_littles_law_concurrency_milli_spec(int64_t inflight_request_us, int64_t window_duration_us, int64_t max_vus_cap) {
    (void)inflight_request_us;
    (void)window_duration_us;
    (void)max_vus_cap;
    if (((((int64_t)(inflight_request_us)) < ((int64_t)(0LL))) || (((int64_t)(window_duration_us)) <= ((int64_t)(0LL))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9991LL))));
    }
    const int64_t raw_milli = ((int64_t)(aegis_c11_div_i64((int64_t)(aegis_c11_mul_i64((int64_t)(inflight_request_us), (int64_t)(1000LL))), (int64_t)(window_duration_us))));
    (void)raw_milli;
    const int64_t cap_milli = ((int64_t)(aegis_c11_mul_i64((int64_t)(max_vus_cap), (int64_t)(1000LL))));
    (void)cap_milli;
    if ((((int64_t)(raw_milli)) > ((int64_t)(cap_milli)))) {
        return ((int64_t)(cap_milli));
    }
    return ((int64_t)(raw_milli));
    return (int64_t)0;
}

static inline int64_t testudo_eval_littles_law_concurrency_milli(int64_t inflight_request_us, int64_t window_duration_us, int64_t max_vus_cap) {
    (void)inflight_request_us;
    (void)window_duration_us;
    (void)max_vus_cap;
    if ((((int64_t)(window_duration_us)) <= ((int64_t)(0LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9991LL))));
    }
    if ((((int64_t)(inflight_request_us)) < ((int64_t)(0LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9991LL))));
    }
    const int64_t cap_milli = ((int64_t)(aegis_c11_mul_i64((int64_t)(max_vus_cap), (int64_t)(1000LL))));
    (void)cap_milli;
    const int64_t computed = ((int64_t)(aegis_c11_div_i64((int64_t)(aegis_c11_mul_i64((int64_t)(inflight_request_us), (int64_t)(1000LL))), (int64_t)(window_duration_us))));
    (void)computed;
    if ((((int64_t)(computed)) >= ((int64_t)(cap_milli)))) {
        return ((int64_t)(cap_milli));
    }
    return ((int64_t)(computed));
    return (int64_t)0;
}

static inline int64_t testudo_eval_generator_health_gate_spec(int64_t cpu_pct_bps, int64_t schedule_lag_bps, int64_t dropped_samples) {
    (void)cpu_pct_bps;
    (void)schedule_lag_bps;
    (void)dropped_samples;
    if ((((((int64_t)(cpu_pct_bps)) > ((int64_t)(8500LL))) || (((int64_t)(schedule_lag_bps)) > ((int64_t)(500LL)))) || (((int64_t)(dropped_samples)) > ((int64_t)(0LL))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9992LL))));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

static inline int64_t testudo_eval_generator_health_gate(int64_t cpu_pct_bps, int64_t schedule_lag_bps, int64_t dropped_samples) {
    (void)cpu_pct_bps;
    (void)schedule_lag_bps;
    (void)dropped_samples;
    if ((((int64_t)(dropped_samples)) != ((int64_t)(0LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9992LL))));
    }
    if ((((int64_t)(cpu_pct_bps)) > ((int64_t)(8500LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9992LL))));
    }
    if ((((int64_t)(schedule_lag_bps)) > ((int64_t)(500LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9992LL))));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

static inline int64_t testudo_eval_usl_autopilot_stage_gate_spec(int64_t stage_code, int64_t measured_rps, int64_t prev_rps, int64_t slo_p99_breached) {
    (void)stage_code;
    (void)measured_rps;
    (void)prev_rps;
    (void)slo_p99_breached;
    if (((((int64_t)(stage_code)) < ((int64_t)(1LL))) || (((int64_t)(stage_code)) > ((int64_t)(4LL))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9990LL))));
    }
    if ((((int64_t)(slo_p99_breached)) != ((int64_t)(0LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9994LL))));
    }
    if ((((((int64_t)(stage_code)) >= ((int64_t)(2LL))) && (((int64_t)(prev_rps)) > ((int64_t)(0LL)))) && (((int64_t)(aegis_c11_mul_i64((int64_t)(measured_rps), (int64_t)(100LL)))) < ((int64_t)(aegis_c11_mul_i64((int64_t)(prev_rps), (int64_t)(95LL))))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9993LL))));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

static inline int64_t testudo_eval_usl_autopilot_stage_gate(int64_t stage_code, int64_t measured_rps, int64_t prev_rps, int64_t slo_p99_breached) {
    (void)stage_code;
    (void)measured_rps;
    (void)prev_rps;
    (void)slo_p99_breached;
    if (((((int64_t)(stage_code)) == ((int64_t)(0LL))) || (((int64_t)(stage_code)) > ((int64_t)(4LL))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9990LL))));
    }
    if ((((int64_t)(slo_p99_breached)) == ((int64_t)(1LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(9994LL))));
    }
    if (((((int64_t)(stage_code)) >= ((int64_t)(2LL))) && (((int64_t)(prev_rps)) > ((int64_t)(0LL))))) {
        if ((((int64_t)(aegis_c11_mul_i64((int64_t)(measured_rps), (int64_t)(100LL)))) < ((int64_t)(aegis_c11_mul_i64((int64_t)(prev_rps), (int64_t)(95LL)))))) {
            return ((int64_t)(aegis_c11_neg_i64((int64_t)(9993LL))));
        }
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

#endif /* AEGIS_C11_TESTUDO_CAPACITY_LENS_MONOID_AUTOPILOT_KERNEL_H_INCLUDED */
