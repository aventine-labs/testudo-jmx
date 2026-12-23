/* ==========================================================================
 * AEGIS STAGE-2 C11 SHARED-MEMORY & SPSC HEADER (bin/aegisc v2.2.0)
 * Source File: testudo_jmh_microbench_gate_kernel.aeg
 * ABI Schema SHA-256: 17e390cfe302d15045ae087baa49ecf250b06b5a8a5a1469959d640fcea74003
 * Strict Rule 6: Zero em-dashes and zero en-dashes.
 * ========================================================================== */

#ifndef AEGIS_C11_TESTUDO_JMH_MICROBENCH_GATE_KERNEL_H_INCLUDED
#define AEGIS_C11_TESTUDO_JMH_MICROBENCH_GATE_KERNEL_H_INCLUDED

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>
#include <limits.h>
#ifndef __cplusplus
#include <stdatomic.h>
#endif

#define AEGIS_ABI_SCHEMA_HASH_TESTUDO_JMH_MICROBENCH_GATE_KERNEL "17e390cfe302d15045ae087baa49ecf250b06b5a8a5a1469959d640fcea74003"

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

#ifndef AEGIS_C11_CONST_ORACLE_JMH_GATE_PASS
#define AEGIS_C11_CONST_ORACLE_JMH_GATE_PASS ((int64_t)(1LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_JMH_FALSE_SHARING_LAYOUT
#define AEGIS_C11_CONST_ERR_JMH_FALSE_SHARING_LAYOUT ((int64_t)(-9660LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_JMH_BENCH_UNWARMED
#define AEGIS_C11_CONST_ERR_JMH_BENCH_UNWARMED ((int64_t)(-9661LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_JMH_BENCH_DCE_BLACKHOLE_ZERO
#define AEGIS_C11_CONST_ERR_JMH_BENCH_DCE_BLACKHOLE_ZERO ((int64_t)(-9662LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_JMH_QUANTILE_INVERSION
#define AEGIS_C11_CONST_ERR_JMH_QUANTILE_INVERSION ((int64_t)(-9663LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_JMH_SEMANTIC_DIGEST_MISMATCH
#define AEGIS_C11_CONST_ERR_JMH_SEMANTIC_DIGEST_MISMATCH ((int64_t)(-9664LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_JMH_THROUGHPUT_REGRESSION
#define AEGIS_C11_CONST_ERR_JMH_THROUGHPUT_REGRESSION ((int64_t)(-9665LL))
#endif
#ifndef AEGIS_C11_CONST_ERR_JMH_ALLOC_REGRESSION
#define AEGIS_C11_CONST_ERR_JMH_ALLOC_REGRESSION ((int64_t)(-9666LL))
#endif

#ifdef __cplusplus
#define AEGIS_C11_ALIGNAS(n) alignas(n)
#else
#define AEGIS_C11_ALIGNAS(n) _Alignas(n)
#endif

typedef struct TestudoVuSlot64 {
    AEGIS_C11_ALIGNAS(64) uint64_t vu_id_u64;
    uint64_t iter_counter_u64;
    uint64_t rng_state_u64;
    uint64_t last_latency_ns_u64;
    uint64_t csrf_hash_u64;
    uint64_t ticket_hash_u64;
    uint64_t grant_hash_u64;
    uint64_t flags_and_epoch_u64;
} TestudoVuSlot64;
#ifndef __cplusplus
_Static_assert(sizeof(TestudoVuSlot64) == 64, "TestudoVuSlot64 slot size mismatch");
#endif

static inline int64_t testudo_jmh_verify_cacheline_slot_layout_spec(int64_t slot_bytes, int64_t align_bytes, int64_t adjacent_stride_bytes, int64_t vu_count) {
    (void)slot_bytes;
    (void)align_bytes;
    (void)adjacent_stride_bytes;
    (void)vu_count;
    if ((((((int64_t)(vu_count)) < ((int64_t)(1LL))) || (((int64_t)(slot_bytes)) != ((int64_t)(64LL)))) || (((int64_t)(align_bytes)) != ((int64_t)(64LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_FALSE_SHARING_LAYOUT));
    }
    if (((((int64_t)(adjacent_stride_bytes)) < ((int64_t)(64LL))) || (((int64_t)(aegis_c11_rem_i64((int64_t)(adjacent_stride_bytes), (int64_t)(64LL)))) != ((int64_t)(0LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_FALSE_SHARING_LAYOUT));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_JMH_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t testudo_jmh_verify_cacheline_slot_layout(int64_t slot_bytes, int64_t align_bytes, int64_t adjacent_stride_bytes, int64_t vu_count) {
    (void)slot_bytes;
    (void)align_bytes;
    (void)adjacent_stride_bytes;
    (void)vu_count;
    const bool valid_geom = ((bool)((((((((int64_t)(vu_count)) >= ((int64_t)(1LL))) && (((int64_t)(slot_bytes)) == ((int64_t)(64LL)))) && (((int64_t)(align_bytes)) == ((int64_t)(64LL)))) && (((int64_t)(adjacent_stride_bytes)) >= ((int64_t)(64LL)))) && (((int64_t)(aegis_c11_rem_i64((int64_t)(adjacent_stride_bytes), (int64_t)(64LL)))) == ((int64_t)(0LL))))));
    (void)valid_geom;
    if ((!valid_geom)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_FALSE_SHARING_LAYOUT));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_JMH_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t testudo_jmh_verify_benchmark_harness_integrity_spec(int64_t warmup_iters, int64_t measure_iters, int64_t total_ops, int64_t blackhole_checksum_nonzero, int64_t p50_ns, int64_t p95_ns, int64_t p99_ns, int64_t p9999_ns) {
    (void)warmup_iters;
    (void)measure_iters;
    (void)total_ops;
    (void)blackhole_checksum_nonzero;
    (void)p50_ns;
    (void)p95_ns;
    (void)p99_ns;
    (void)p9999_ns;
    if ((((((int64_t)(warmup_iters)) < ((int64_t)(3LL))) || (((int64_t)(measure_iters)) < ((int64_t)(5LL)))) || (((int64_t)(total_ops)) < ((int64_t)(1LL))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_BENCH_UNWARMED));
    }
    if ((((int64_t)(blackhole_checksum_nonzero)) != ((int64_t)(1LL)))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_BENCH_DCE_BLACKHOLE_ZERO));
    }
    if (((((((int64_t)(p50_ns)) <= ((int64_t)(0LL))) || (((int64_t)(p50_ns)) > ((int64_t)(p95_ns)))) || (((int64_t)(p95_ns)) > ((int64_t)(p99_ns)))) || (((int64_t)(p99_ns)) > ((int64_t)(p9999_ns))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_QUANTILE_INVERSION));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_JMH_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t testudo_jmh_verify_benchmark_harness_integrity(int64_t warmup_iters, int64_t measure_iters, int64_t total_ops, int64_t blackhole_checksum_nonzero, int64_t p50_ns, int64_t p95_ns, int64_t p99_ns, int64_t p9999_ns) {
    (void)warmup_iters;
    (void)measure_iters;
    (void)total_ops;
    (void)blackhole_checksum_nonzero;
    (void)p50_ns;
    (void)p95_ns;
    (void)p99_ns;
    (void)p9999_ns;
    const bool warmed_ok = ((bool)((((((int64_t)(warmup_iters)) >= ((int64_t)(3LL))) && (((int64_t)(measure_iters)) >= ((int64_t)(5LL)))) && (((int64_t)(total_ops)) >= ((int64_t)(1LL))))));
    (void)warmed_ok;
    if ((!warmed_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_BENCH_UNWARMED));
    }
    if ((((int64_t)(blackhole_checksum_nonzero)) != ((int64_t)(1LL)))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_BENCH_DCE_BLACKHOLE_ZERO));
    }
    const bool quant_ok = ((bool)(((((((int64_t)(p50_ns)) > ((int64_t)(0LL))) && (((int64_t)(p50_ns)) <= ((int64_t)(p95_ns)))) && (((int64_t)(p95_ns)) <= ((int64_t)(p99_ns)))) && (((int64_t)(p99_ns)) <= ((int64_t)(p9999_ns))))));
    (void)quant_ok;
    if ((!quant_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_QUANTILE_INVERSION));
    }
    return ((int64_t)(AEGIS_C11_CONST_ORACLE_JMH_GATE_PASS));
    return (int64_t)0;
}

static inline int64_t testudo_jmh_evaluate_contention_advantage_gate_spec(int64_t java_semantic_digest, int64_t go_semantic_digest, int64_t jmeter_jvm_ops_per_sec, int64_t testudo_ops_per_sec, int64_t jmeter_jvm_alloc_bytes_per_op, int64_t testudo_alloc_bytes_per_op) {
    (void)java_semantic_digest;
    (void)go_semantic_digest;
    (void)jmeter_jvm_ops_per_sec;
    (void)testudo_ops_per_sec;
    (void)jmeter_jvm_alloc_bytes_per_op;
    (void)testudo_alloc_bytes_per_op;
    if (((((int64_t)(java_semantic_digest)) == ((int64_t)(0LL))) || (((int64_t)(java_semantic_digest)) != ((int64_t)(go_semantic_digest))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_SEMANTIC_DIGEST_MISMATCH));
    }
    if (((((int64_t)(jmeter_jvm_ops_per_sec)) < ((int64_t)(1LL))) || (((int64_t)(testudo_ops_per_sec)) <= ((int64_t)(jmeter_jvm_ops_per_sec))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_THROUGHPUT_REGRESSION));
    }
    if ((((((int64_t)(testudo_alloc_bytes_per_op)) < ((int64_t)(0LL))) || (((int64_t)(jmeter_jvm_alloc_bytes_per_op)) < ((int64_t)(0LL)))) || (((int64_t)(testudo_alloc_bytes_per_op)) > ((int64_t)(jmeter_jvm_alloc_bytes_per_op))))) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_ALLOC_REGRESSION));
    }
    if ((((int64_t)(testudo_ops_per_sec)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(jmeter_jvm_ops_per_sec), (int64_t)(10LL)))))) {
        return ((int64_t)(10LL));
    }
    if ((((int64_t)(testudo_ops_per_sec)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(jmeter_jvm_ops_per_sec), (int64_t)(5LL)))))) {
        return ((int64_t)(5LL));
    }
    if ((((int64_t)(testudo_ops_per_sec)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(jmeter_jvm_ops_per_sec), (int64_t)(2LL)))))) {
        return ((int64_t)(2LL));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

static inline int64_t testudo_jmh_evaluate_contention_advantage_gate(int64_t java_semantic_digest, int64_t go_semantic_digest, int64_t jmeter_jvm_ops_per_sec, int64_t testudo_ops_per_sec, int64_t jmeter_jvm_alloc_bytes_per_op, int64_t testudo_alloc_bytes_per_op) {
    (void)java_semantic_digest;
    (void)go_semantic_digest;
    (void)jmeter_jvm_ops_per_sec;
    (void)testudo_ops_per_sec;
    (void)jmeter_jvm_alloc_bytes_per_op;
    (void)testudo_alloc_bytes_per_op;
    const bool digest_ok = ((bool)(((((int64_t)(java_semantic_digest)) != ((int64_t)(0LL))) && (((int64_t)(java_semantic_digest)) == ((int64_t)(go_semantic_digest))))));
    (void)digest_ok;
    if ((!digest_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_SEMANTIC_DIGEST_MISMATCH));
    }
    const bool tput_ok = ((bool)(((((int64_t)(jmeter_jvm_ops_per_sec)) >= ((int64_t)(1LL))) && (((int64_t)(testudo_ops_per_sec)) > ((int64_t)(jmeter_jvm_ops_per_sec))))));
    (void)tput_ok;
    if ((!tput_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_THROUGHPUT_REGRESSION));
    }
    const bool alloc_ok = ((bool)((((((int64_t)(testudo_alloc_bytes_per_op)) >= ((int64_t)(0LL))) && (((int64_t)(jmeter_jvm_alloc_bytes_per_op)) >= ((int64_t)(0LL)))) && (((int64_t)(testudo_alloc_bytes_per_op)) <= ((int64_t)(jmeter_jvm_alloc_bytes_per_op))))));
    (void)alloc_ok;
    if ((!alloc_ok)) {
        return ((int64_t)(AEGIS_C11_CONST_ERR_JMH_ALLOC_REGRESSION));
    }
    const bool is_10x = ((bool)((((int64_t)(testudo_ops_per_sec)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(jmeter_jvm_ops_per_sec), (int64_t)(10LL)))))));
    (void)is_10x;
    if (is_10x) {
        return ((int64_t)(10LL));
    }
    const bool is_5x = ((bool)((((int64_t)(testudo_ops_per_sec)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(jmeter_jvm_ops_per_sec), (int64_t)(5LL)))))));
    (void)is_5x;
    if (is_5x) {
        return ((int64_t)(5LL));
    }
    const bool is_2x = ((bool)((((int64_t)(testudo_ops_per_sec)) >= ((int64_t)(aegis_c11_mul_i64((int64_t)(jmeter_jvm_ops_per_sec), (int64_t)(2LL)))))));
    (void)is_2x;
    if (is_2x) {
        return ((int64_t)(2LL));
    }
    return ((int64_t)(1LL));
    return (int64_t)0;
}

#endif /* AEGIS_C11_TESTUDO_JMH_MICROBENCH_GATE_KERNEL_H_INCLUDED */
