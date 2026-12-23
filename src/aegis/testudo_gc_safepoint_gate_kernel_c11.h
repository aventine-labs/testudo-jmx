/* ==========================================================================
 * AEGIS STAGE-2 C11 SHARED-MEMORY & SPSC HEADER (bin/aegisc v2.2.0)
 * Source File: testudo_gc_safepoint_gate_kernel.aeg
 * ABI Schema SHA-256: b08ae61269c61f87582b500163095195b7d258b6244da490eba06c11444fbc64
 * Strict Rule 6: Zero em-dashes and zero en-dashes.
 * ========================================================================== */

#ifndef AEGIS_C11_TESTUDO_GC_SAFEPOINT_GATE_KERNEL_H_INCLUDED
#define AEGIS_C11_TESTUDO_GC_SAFEPOINT_GATE_KERNEL_H_INCLUDED

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>
#include <limits.h>
#ifndef __cplusplus
#include <stdatomic.h>
#endif

#define AEGIS_ABI_SCHEMA_HASH_TESTUDO_GC_SAFEPOINT_GATE_KERNEL "b08ae61269c61f87582b500163095195b7d258b6244da490eba06c11444fbc64"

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

#ifndef AEGIS_C11_CONST_ORACLE_GC_GATE_PASS
#define AEGIS_C11_CONST_ORACLE_GC_GATE_PASS ((int64_t)(1LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_MOCK_REQUEST_OR_HTTP_ERROR
#define AEGIS_C11_CONST_ERR_GC_MOCK_REQUEST_OR_HTTP_ERROR ((int64_t)(-9670LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_MOCK_SUT_TOO_SLOW
#define AEGIS_C11_CONST_ERR_GC_MOCK_SUT_TOO_SLOW ((int64_t)(-9671LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_SAFEPOINT_LOG_EMPTY
#define AEGIS_C11_CONST_ERR_GC_SAFEPOINT_LOG_EMPTY ((int64_t)(-9672LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_SAFEPOINT_DURATION_INVALID
#define AEGIS_C11_CONST_ERR_GC_SAFEPOINT_DURATION_INVALID ((int64_t)(-9673LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_PROC_STATUS_INVALID
#define AEGIS_C11_CONST_ERR_GC_PROC_STATUS_INVALID ((int64_t)(-9674LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_RSS_REGRESSION
#define AEGIS_C11_CONST_ERR_GC_RSS_REGRESSION ((int64_t)(-9675LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_THREAD_COUNT_REGRESSION
#define AEGIS_C11_CONST_ERR_GC_THREAD_COUNT_REGRESSION ((int64_t)(-9676LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_CTXT_SWITCH_REGRESSION
#define AEGIS_C11_CONST_ERR_GC_CTXT_SWITCH_REGRESSION ((int64_t)(-9677LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_GC_TAIL_P99_REGRESSION
#define AEGIS_C11_CONST_ERR_GC_TAIL_P99_REGRESSION ((int64_t)(-9678LL))
#endif

#ifdef __cplusplus
#define AEGIS_C11_ALIGNAS(n) alignas(n)
#else
#define AEGIS_C11_ALIGNAS(n) _Alignas(n)
#endif

typedef struct TestudoGcSafepointAuditFrame64 {
    AEGIS_C11_ALIGNAS(64) uint64_t safepoint_events_u64;
    uint64_t max_safepoint_total_ns_u64;
    uint64_t jvm_rss_kb_u64;
    uint64_t testudo_rss_kb_u64;
    uint64_t jvm_ctxt_switches_u64;
    uint64_t testudo_ctxt_switches_u64;
    uint64_t jvm_p99_ns_u64;
    uint64_t testudo_p99_ns_u64;
} TestudoGcSafepointAuditFrame64;
#ifndef __cplusplus
_Static_assert(sizeof(TestudoGcSafepointAuditFrame64) == 64, "TestudoGcSafepointAuditFrame64 slot size mismatch");
#endif

static inline int64_t testudo_gc_verify_mock_sut_isolation_gate_spec(int64_t requests_completed, int64_t http_errors, int64_t mock_p50_us) {
    (void)requests_completed;
    (void)http_errors;
    (void)mock_p50_us;
    if (((((int64_t)(requests_completed)) < ((int64_t)(1000LL))) || (((int64_t)(http_errors)) != ((int64_t)(0LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_MOCK_REQUEST_OR_HTTP_ERROR));
    }
    if (((((int64_t)(mock_p50_us)) < ((int64_t)(1LL))) || (((int64_t)(mock_p50_us)) > ((int64_t)(5000LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_MOCK_SUT_TOO_SLOW));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_GC_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t testudo_gc_verify_mock_sut_isolation_gate(int64_t requests_completed, int64_t http_errors, int64_t mock_p50_us) {
    (void)requests_completed;
    (void)http_errors;
    (void)mock_p50_us;
    const bool req_ok = ((bool)(((((int64_t)(requests_completed)) >= ((int64_t)(1000LL))) && (((int64_t)(http_errors)) == ((int64_t)(0LL))))));
    (void)req_ok;
    if ((!req_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_MOCK_REQUEST_OR_HTTP_ERROR));
    }
    const bool p50_ok = ((bool)(((((int64_t)(mock_p50_us)) >= ((int64_t)(1LL))) && (((int64_t)(mock_p50_us)) <= ((int64_t)(5000LL))))));
    (void)p50_ok;
    if ((!p50_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_MOCK_SUT_TOO_SLOW));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_GC_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t testudo_gc_verify_safepoint_log_telemetry_gate_spec(int64_t gc_log_bytes, int64_t safepoint_events, int64_t max_at_safepoint_ns, int64_t max_safepoint_total_ns, int64_t jvm_rss_kb, int64_t testudo_rss_kb, int64_t jvm_os_threads, int64_t testudo_os_threads) {
    (void)gc_log_bytes;
    (void)safepoint_events;
    (void)max_at_safepoint_ns;
    (void)max_safepoint_total_ns;
    (void)jvm_rss_kb;
    (void)testudo_rss_kb;
    (void)jvm_os_threads;
    (void)testudo_os_threads;
    if (((((int64_t)(gc_log_bytes)) < ((int64_t)(1LL))) || (((int64_t)(safepoint_events)) < ((int64_t)(1LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_SAFEPOINT_LOG_EMPTY));
    }
    if ((((((int64_t)(max_at_safepoint_ns)) < ((int64_t)(0LL))) || (((int64_t)(max_safepoint_total_ns)) < ((int64_t)(1LL)))) || (((int64_t)(max_safepoint_total_ns)) < ((int64_t)(max_at_safepoint_ns))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_SAFEPOINT_DURATION_INVALID));
    }
    if (((((((int64_t)(jvm_rss_kb)) < ((int64_t)(1LL))) || (((int64_t)(testudo_rss_kb)) < ((int64_t)(1LL)))) || (((int64_t)(jvm_os_threads)) < ((int64_t)(1LL)))) || (((int64_t)(testudo_os_threads)) < ((int64_t)(1LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_PROC_STATUS_INVALID));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_GC_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t testudo_gc_verify_safepoint_log_telemetry_gate(int64_t gc_log_bytes, int64_t safepoint_events, int64_t max_at_safepoint_ns, int64_t max_safepoint_total_ns, int64_t jvm_rss_kb, int64_t testudo_rss_kb, int64_t jvm_os_threads, int64_t testudo_os_threads) {
    (void)gc_log_bytes;
    (void)safepoint_events;
    (void)max_at_safepoint_ns;
    (void)max_safepoint_total_ns;
    (void)jvm_rss_kb;
    (void)testudo_rss_kb;
    (void)jvm_os_threads;
    (void)testudo_os_threads;
    const bool log_ok = ((bool)(((((int64_t)(gc_log_bytes)) >= ((int64_t)(1LL))) && (((int64_t)(safepoint_events)) >= ((int64_t)(1LL))))));
    (void)log_ok;
    if ((!log_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_SAFEPOINT_LOG_EMPTY));
    }
    const bool dur_ok = ((bool)((((((int64_t)(max_at_safepoint_ns)) >= ((int64_t)(0LL))) && (((int64_t)(max_safepoint_total_ns)) >= ((int64_t)(1LL)))) && (((int64_t)(max_safepoint_total_ns)) >= ((int64_t)(max_at_safepoint_ns))))));
    (void)dur_ok;
    if ((!dur_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_SAFEPOINT_DURATION_INVALID));
    }
    const bool proc_ok = ((bool)(((((((int64_t)(jvm_rss_kb)) >= ((int64_t)(1LL))) && (((int64_t)(testudo_rss_kb)) >= ((int64_t)(1LL)))) && (((int64_t)(jvm_os_threads)) >= ((int64_t)(1LL)))) && (((int64_t)(testudo_os_threads)) >= ((int64_t)(1LL))))));
    (void)proc_ok;
    if ((!proc_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_PROC_STATUS_INVALID));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_GC_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t testudo_gc_evaluate_breaking_point_advantage_gate_spec(int64_t jvm_rss_kb, int64_t testudo_rss_kb, int64_t jvm_os_threads, int64_t testudo_os_threads, int64_t jvm_ctxt_switches, int64_t testudo_ctxt_switches, int64_t jvm_p99_ns, int64_t testudo_p99_ns) {
    (void)jvm_rss_kb;
    (void)testudo_rss_kb;
    (void)jvm_os_threads;
    (void)testudo_os_threads;
    (void)jvm_ctxt_switches;
    (void)testudo_ctxt_switches;
    (void)jvm_p99_ns;
    (void)testudo_p99_ns;
    if (((((int64_t)(testudo_rss_kb)) < ((int64_t)(1LL))) || (((int64_t)(jvm_rss_kb)) <= ((int64_t)(testudo_rss_kb))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_RSS_REGRESSION));
    }
    if (((((int64_t)(testudo_os_threads)) < ((int64_t)(1LL))) || (((int64_t)(jvm_os_threads)) <= ((int64_t)(testudo_os_threads))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_THREAD_COUNT_REGRESSION));
    }
    if (((((int64_t)(testudo_ctxt_switches)) < ((int64_t)(0LL))) || (((int64_t)(jvm_ctxt_switches)) <= ((int64_t)(testudo_ctxt_switches))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_CTXT_SWITCH_REGRESSION));
    }
    if (((((int64_t)(testudo_p99_ns)) < ((int64_t)(1LL))) || (((int64_t)(jvm_p99_ns)) < ((int64_t)(testudo_p99_ns))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_TAIL_P99_REGRESSION));
    }
    if ((((int64_t)(jvm_rss_kb)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(testudo_rss_kb), (int64_t)(10LL)))))) {
        return ((int64_t)(10LL));
    }
    if ((((int64_t)(jvm_rss_kb)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(testudo_rss_kb), (int64_t)(5LL)))))) {
        return ((int64_t)(5LL));
    }
    if ((((int64_t)(jvm_rss_kb)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(testudo_rss_kb), (int64_t)(2LL)))))) {
        return ((int64_t)(2LL));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

static inline int64_t testudo_gc_evaluate_breaking_point_advantage_gate(int64_t jvm_rss_kb, int64_t testudo_rss_kb, int64_t jvm_os_threads, int64_t testudo_os_threads, int64_t jvm_ctxt_switches, int64_t testudo_ctxt_switches, int64_t jvm_p99_ns, int64_t testudo_p99_ns) {
    (void)jvm_rss_kb;
    (void)testudo_rss_kb;
    (void)jvm_os_threads;
    (void)testudo_os_threads;
    (void)jvm_ctxt_switches;
    (void)testudo_ctxt_switches;
    (void)jvm_p99_ns;
    (void)testudo_p99_ns;
    const bool rss_ok = ((bool)(((((int64_t)(testudo_rss_kb)) >= ((int64_t)(1LL))) && (((int64_t)(jvm_rss_kb)) > ((int64_t)(testudo_rss_kb))))));
    (void)rss_ok;
    if ((!rss_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_RSS_REGRESSION));
    }
    const bool thr_ok = ((bool)(((((int64_t)(testudo_os_threads)) >= ((int64_t)(1LL))) && (((int64_t)(jvm_os_threads)) > ((int64_t)(testudo_os_threads))))));
    (void)thr_ok;
    if ((!thr_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_THREAD_COUNT_REGRESSION));
    }
    const bool cs_ok = ((bool)(((((int64_t)(testudo_ctxt_switches)) >= ((int64_t)(0LL))) && (((int64_t)(jvm_ctxt_switches)) > ((int64_t)(testudo_ctxt_switches))))));
    (void)cs_ok;
    if ((!cs_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_CTXT_SWITCH_REGRESSION));
    }
    const bool p99_ok = ((bool)(((((int64_t)(testudo_p99_ns)) >= ((int64_t)(1LL))) && (((int64_t)(jvm_p99_ns)) >= ((int64_t)(testudo_p99_ns))))));
    (void)p99_ok;
    if ((!p99_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_GC_TAIL_P99_REGRESSION));
    }
    const bool rss_10x = ((bool)((((int64_t)(jvm_rss_kb)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(testudo_rss_kb), (int64_t)(10LL)))))));
    (void)rss_10x;
    if (rss_10x) {
        return ((int64_t)(10LL));
    }
    const bool rss_5x = ((bool)((((int64_t)(jvm_rss_kb)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(testudo_rss_kb), (int64_t)(5LL)))))));
    (void)rss_5x;
    if (rss_5x) {
        return ((int64_t)(5LL));
    }
    const bool rss_2x = ((bool)((((int64_t)(jvm_rss_kb)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(testudo_rss_kb), (int64_t)(2LL)))))));
    (void)rss_2x;
    if (rss_2x) {
        return ((int64_t)(2LL));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

#endif /* AEGIS_C11_TESTUDO_GC_SAFEPOINT_GATE_KERNEL_H_INCLUDED */
