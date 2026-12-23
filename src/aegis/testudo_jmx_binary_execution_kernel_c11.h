/* ==========================================================================
 * AEGIS STAGE-2 C11 SHARED-MEMORY & SPSC HEADER (bin/aegisc v2.2.0)
 * Source File: testudo_jmx_binary_execution_kernel.aeg
 * ABI Schema SHA-256: d35ca8fbe8baf30e53e1240fcbf9681e4cc44f1c9a67ec69ebbab6e9a89c087a
 * Strict Rule 6: Zero em-dashes and zero en-dashes.
 * ========================================================================== */

#ifndef AEGIS_C11_TESTUDO_JMX_BINARY_EXECUTION_KERNEL_H_INCLUDED
#define AEGIS_C11_TESTUDO_JMX_BINARY_EXECUTION_KERNEL_H_INCLUDED

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>
#include <limits.h>
#ifndef __cplusplus
#include <stdatomic.h>
#endif

#define AEGIS_ABI_SCHEMA_HASH_TESTUDO_JMX_BINARY_EXECUTION_KERNEL "d35ca8fbe8baf30e53e1240fcbf9681e4cc44f1c9a67ec69ebbab6e9a89c087a"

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

static inline int64_t testudo_jmx_validate_plan_and_ramp_gate(int64_t vu_count, int64_t loop_count, int64_t duration_ms, int64_t ramp_rate_vus_per_sec, int64_t keepalive_mode) {
    (void)vu_count;
    (void)loop_count;
    (void)duration_ms;
    (void)ramp_rate_vus_per_sec;
    (void)keepalive_mode;
    const int64_t max_vus = ((int64_t)(100000LL));
    (void)max_vus;
    if (((((int64_t)(vu_count)) < ((int64_t)(1LL))) || (((int64_t)(vu_count)) > ((int64_t)(max_vus))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628001LL))));
    }
    if (((((int64_t)(loop_count)) < ((int64_t)(1LL))) && (((int64_t)(duration_ms)) < ((int64_t)(1LL))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628002LL))));
    }
    if ((((int64_t)(ramp_rate_vus_per_sec)) < ((int64_t)(0LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628003LL))));
    }
    if (((((int64_t)(keepalive_mode)) < ((int64_t)(0LL))) || (((int64_t)(keepalive_mode)) > ((int64_t)(2LL))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628004LL))));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

static inline int64_t testudo_jmx_eval_response_assertion_gate(int64_t http_status, int64_t pattern_matched, int64_t negate_flag, int64_t assume_success, int64_t checks_status_code) {
    (void)http_status;
    (void)pattern_matched;
    (void)negate_flag;
    (void)assume_success;
    (void)checks_status_code;
    if ((((((int64_t)(assume_success)) == ((int64_t)(0LL))) && (((int64_t)(checks_status_code)) == ((int64_t)(0LL)))) && ((((int64_t)(http_status)) < ((int64_t)(200LL))) || (((int64_t)(http_status)) > ((int64_t)(399LL)))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628005LL))));
    }
    if (((((int64_t)(negate_flag)) == ((int64_t)(1LL))) && (((int64_t)(pattern_matched)) == ((int64_t)(1LL))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628005LL))));
    }
    if ((((int64_t)(negate_flag)) == ((int64_t)(1LL)))) {
        return ((int64_t)(1LL));
    }
    if ((((int64_t)(pattern_matched)) == ((int64_t)(0LL)))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628005LL))));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

static inline int64_t testudo_jmx_eval_saturation_knee_gate(int64_t total_reqs, int64_t failed_reqs, int64_t baseline_p50_us, int64_t current_p99_us) {
    (void)total_reqs;
    (void)failed_reqs;
    (void)baseline_p50_us;
    (void)current_p99_us;
    const int64_t p99_knee_threshold_us = ((int64_t)(aegis_c11_shl_i64((int64_t)(baseline_p50_us), (int64_t)(2LL), true)));
    (void)p99_knee_threshold_us;
    const int64_t failed_times_16 = ((int64_t)(aegis_c11_shl_i64((int64_t)(failed_reqs), (int64_t)(4LL), true)));
    (void)failed_times_16;
    const int64_t failed_times_4 = ((int64_t)(aegis_c11_shl_i64((int64_t)(failed_reqs), (int64_t)(2LL), true)));
    (void)failed_times_4;
    const int64_t failed_times_20 = ((int64_t)(aegis_c11_add_i64((int64_t)(failed_times_16), (int64_t)(failed_times_4))));
    (void)failed_times_20;
    if ((((((int64_t)(total_reqs)) < ((int64_t)(1LL))) || (((int64_t)(failed_reqs)) < ((int64_t)(0LL)))) || (((int64_t)(failed_reqs)) > ((int64_t)(total_reqs))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628006LL))));
    }
    if (((((int64_t)(baseline_p50_us)) < ((int64_t)(1LL))) || (((int64_t)(current_p99_us)) < ((int64_t)(1LL))))) {
        return ((int64_t)(aegis_c11_neg_i64((int64_t)(628006LL))));
    }
    if ((((int64_t)(current_p99_us)) >= ((int64_t)(p99_knee_threshold_us)))) {
        return ((int64_t)(2LL));
    }
    if ((((int64_t)(failed_times_20)) >= ((int64_t)(total_reqs)))) {
        return ((int64_t)(2LL));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

#endif /* AEGIS_C11_TESTUDO_JMX_BINARY_EXECUTION_KERNEL_H_INCLUDED */
