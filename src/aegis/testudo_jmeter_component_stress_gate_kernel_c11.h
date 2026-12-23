/* ==========================================================================
 * AEGIS STAGE-2 C11 SHARED-MEMORY & SPSC HEADER (bin/aegisc v2.2.0)
 * Source File: testudo_jmeter_component_stress_gate_kernel.aeg
 * ABI Schema SHA-256: b1763451058a0459eef40f3a1c2e16b482d8b1639fa5b676d693c0dd19c043bc
 * Strict Rule 6: Zero em-dashes and zero en-dashes.
 * ========================================================================== */

#ifndef AEGIS_C11_TESTUDO_JMETER_COMPONENT_STRESS_GATE_KERNEL_H_INCLUDED
#define AEGIS_C11_TESTUDO_JMETER_COMPONENT_STRESS_GATE_KERNEL_H_INCLUDED

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>
#include <limits.h>
#ifndef __cplusplus
#include <stdatomic.h>
#endif

#define AEGIS_ABI_SCHEMA_HASH_TESTUDO_JMETER_COMPONENT_STRESS_GATE_KERNEL "b1763451058a0459eef40f3a1c2e16b482d8b1639fa5b676d693c0dd19c043bc"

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

#ifndef AEGIS_C11_CONST_ORACLE_TJMX_GATE_PASS
#define AEGIS_C11_CONST_ORACLE_TJMX_GATE_PASS ((int64_t)(1LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_TJMX_SAMPLER_COUNT_MISMATCH
#define AEGIS_C11_CONST_ERR_TJMX_SAMPLER_COUNT_MISMATCH ((int64_t)(-9650LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_TJMX_EXTRACTOR_EQUIVALENCE_MISMATCH
#define AEGIS_C11_CONST_ERR_TJMX_EXTRACTOR_EQUIVALENCE_MISMATCH ((int64_t)(-9651LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_TJMX_ASSERTION_OR_HTTP_ERROR
#define AEGIS_C11_CONST_ERR_TJMX_ASSERTION_OR_HTTP_ERROR ((int64_t)(-9652LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_TJMX_VU_THREADGROUP_INCOMPLETE
#define AEGIS_C11_CONST_ERR_TJMX_VU_THREADGROUP_INCOMPLETE ((int64_t)(-9653LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_TJMX_DROPPED_ITER_OR_GC_STALL
#define AEGIS_C11_CONST_ERR_TJMX_DROPPED_ITER_OR_GC_STALL ((int64_t)(-9654LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_TJMX_QUANTILE_ORDER_INVALID
#define AEGIS_C11_CONST_ERR_TJMX_QUANTILE_ORDER_INVALID ((int64_t)(-9655LL))
#endif

#ifdef __cplusplus
#define AEGIS_C11_ALIGNAS(n) alignas(n)
#else
#define AEGIS_C11_ALIGNAS(n) _Alignas(n)
#endif

typedef struct TjmxComponentStressAuditFrame64 {
    AEGIS_C11_ALIGNAS(64) uint32_t magic_u32;
    uint32_t schema_ver_u32;
    int64_t component_verdict_i64;
    int64_t stress_verdict_i64;
    uint64_t samplers_executed_u64;
    uint64_t vu_completed_u64;
    uint64_t p50_ns_u64;
    uint64_t p99_ns_u64;
    uint64_t jtl_sha256_lo64;
} TjmxComponentStressAuditFrame64;
#ifndef __cplusplus
_Static_assert(sizeof(TjmxComponentStressAuditFrame64) == 64, "TjmxComponentStressAuditFrame64 slot size mismatch");
#endif

static inline int64_t tjmx_verify_batchtest_component_equivalence_gate_spec(int64_t samplers_expected, int64_t samplers_executed, int64_t regex_expected, int64_t regex_ok, int64_t boundary_expected, int64_t boundary_ok, int64_t json_expected, int64_t json_ok, int64_t assertions_failed, int64_t http_errors) {
    (void)samplers_expected;
    (void)samplers_executed;
    (void)regex_expected;
    (void)regex_ok;
    (void)boundary_expected;
    (void)boundary_ok;
    (void)json_expected;
    (void)json_ok;
    (void)assertions_failed;
    (void)http_errors;
    if (((((int64_t)(samplers_expected)) < ((int64_t)(1LL))) || (((int64_t)(samplers_executed)) != ((int64_t)(samplers_expected))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_SAMPLER_COUNT_MISMATCH));
    }
    if ((((((int64_t)(regex_ok)) != ((int64_t)(regex_expected))) || (((int64_t)(boundary_ok)) != ((int64_t)(boundary_expected)))) || (((int64_t)(json_ok)) != ((int64_t)(json_expected))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_EXTRACTOR_EQUIVALENCE_MISMATCH));
    }
    if (((((int64_t)(assertions_failed)) != ((int64_t)(0LL))) || (((int64_t)(http_errors)) != ((int64_t)(0LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_ASSERTION_OR_HTTP_ERROR));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_TJMX_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t tjmx_verify_batchtest_component_equivalence_gate(int64_t samplers_expected, int64_t samplers_executed, int64_t regex_expected, int64_t regex_ok, int64_t boundary_expected, int64_t boundary_ok, int64_t json_expected, int64_t json_ok, int64_t assertions_failed, int64_t http_errors) {
    (void)samplers_expected;
    (void)samplers_executed;
    (void)regex_expected;
    (void)regex_ok;
    (void)boundary_expected;
    (void)boundary_ok;
    (void)json_expected;
    (void)json_ok;
    (void)assertions_failed;
    (void)http_errors;
    const bool sampler_conservation_ok = ((bool)(((((int64_t)(samplers_expected)) >= ((int64_t)(1LL))) && (((int64_t)(samplers_executed)) == ((int64_t)(samplers_expected))))));
    (void)sampler_conservation_ok;
    if ((!sampler_conservation_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_SAMPLER_COUNT_MISMATCH));
    }
    const bool extractors_ok = ((bool)((((((int64_t)(regex_ok)) == ((int64_t)(regex_expected))) && (((int64_t)(boundary_ok)) == ((int64_t)(boundary_expected)))) && (((int64_t)(json_ok)) == ((int64_t)(json_expected))))));
    (void)extractors_ok;
    if ((!extractors_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_EXTRACTOR_EQUIVALENCE_MISMATCH));
    }
    const bool assertions_and_http_clean = ((bool)(((((int64_t)(assertions_failed)) == ((int64_t)(0LL))) && (((int64_t)(http_errors)) == ((int64_t)(0LL))))));
    (void)assertions_and_http_clean;
    if ((!assertions_and_http_clean)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_ASSERTION_OR_HTTP_ERROR));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_TJMX_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t tjmx_verify_threadgroup_stress_gate_spec(int64_t vu_target, int64_t vu_completed, int64_t dropped_iterations, int64_t gc_safepoint_stalls, int64_t p50_ns, int64_t p95_ns, int64_t p99_ns, int64_t p9999_ns) {
    (void)vu_target;
    (void)vu_completed;
    (void)dropped_iterations;
    (void)gc_safepoint_stalls;
    (void)p50_ns;
    (void)p95_ns;
    (void)p99_ns;
    (void)p9999_ns;
    if ((((((int64_t)(vu_target)) < ((int64_t)(100LL))) || (((int64_t)(vu_target)) > ((int64_t)(100000LL)))) || (((int64_t)(vu_completed)) != ((int64_t)(vu_target))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_VU_THREADGROUP_INCOMPLETE));
    }
    if (((((int64_t)(dropped_iterations)) != ((int64_t)(0LL))) || (((int64_t)(gc_safepoint_stalls)) != ((int64_t)(0LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_DROPPED_ITER_OR_GC_STALL));
    }
    if (((((((int64_t)(p50_ns)) <= ((int64_t)(0LL))) || (((int64_t)(p50_ns)) > ((int64_t)(p95_ns)))) || (((int64_t)(p95_ns)) > ((int64_t)(p99_ns)))) || (((int64_t)(p99_ns)) > ((int64_t)(p9999_ns))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_QUANTILE_ORDER_INVALID));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_TJMX_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t tjmx_verify_threadgroup_stress_gate(int64_t vu_target, int64_t vu_completed, int64_t dropped_iterations, int64_t gc_safepoint_stalls, int64_t p50_ns, int64_t p95_ns, int64_t p99_ns, int64_t p9999_ns) {
    (void)vu_target;
    (void)vu_completed;
    (void)dropped_iterations;
    (void)gc_safepoint_stalls;
    (void)p50_ns;
    (void)p95_ns;
    (void)p99_ns;
    (void)p9999_ns;
    const bool vu_bounds_and_completion_ok = ((bool)((((((int64_t)(vu_target)) >= ((int64_t)(100LL))) && (((int64_t)(vu_target)) <= ((int64_t)(100000LL)))) && (((int64_t)(vu_completed)) == ((int64_t)(vu_target))))));
    (void)vu_bounds_and_completion_ok;
    if ((!vu_bounds_and_completion_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_VU_THREADGROUP_INCOMPLETE));
    }
    const bool zero_drops_and_stalls = ((bool)(((((int64_t)(dropped_iterations)) == ((int64_t)(0LL))) && (((int64_t)(gc_safepoint_stalls)) == ((int64_t)(0LL))))));
    (void)zero_drops_and_stalls;
    if ((!zero_drops_and_stalls)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_DROPPED_ITER_OR_GC_STALL));
    }
    const bool quantile_monotone_ok = ((bool)(((((((int64_t)(p50_ns)) > ((int64_t)(0LL))) && (((int64_t)(p50_ns)) <= ((int64_t)(p95_ns)))) && (((int64_t)(p95_ns)) <= ((int64_t)(p99_ns)))) && (((int64_t)(p99_ns)) <= ((int64_t)(p9999_ns))))));
    (void)quantile_monotone_ok;
    if ((!quantile_monotone_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_TJMX_QUANTILE_ORDER_INVALID));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_TJMX_GATE_PASS));
    return (int64_t)0;
}

#endif /* AEGIS_C11_TESTUDO_JMETER_COMPONENT_STRESS_GATE_KERNEL_H_INCLUDED */
