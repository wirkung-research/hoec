/*
 * hoec_abi.h — Zero-FP Binary ABI Contract for hoec
 * Owner & Author: David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 */
#ifndef WIRKUNG_HOEC_ABI_H
#define WIRKUNG_HOEC_ABI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#define WIRKUNG_HOEC_STATIC_ASSERT(cond, msg) static_assert((cond), msg)
#define WIRKUNG_HOEC_ALIGNAS(n) alignas(n)
#else
#include <assert.h>
#define WIRKUNG_HOEC_STATIC_ASSERT(cond, msg) _Static_assert((cond), msg)
#define WIRKUNG_HOEC_ALIGNAS(n) __attribute__((aligned(n)))
#endif

/* Exact fixed-point domains (zero IEEE-754 floats) */
#define WIRKUNG_HOEC_Q16_SHIFT        16u
#define WIRKUNG_HOEC_Q16_ONE          (1LL << 16)
#define WIRKUNG_HOEC_Q24_SHIFT        24u
#define WIRKUNG_HOEC_Q24_ONE          (1LL << 24)
#define WIRKUNG_HOEC_MOEBIUS_MAX_Q24  (WIRKUNG_HOEC_Q24_ONE - 16LL)

/* Prime-field 64x64 2D NTT constants over F_998244353 */
#define WIRKUNG_HOEC_NTT_N            64u
#define WIRKUNG_HOEC_NTT_N2           4096u
#define WIRKUNG_HOEC_NTT_MOD          998244353u
#define WIRKUNG_HOEC_NTT_PRIM         3u

/* Usage-105 structural router constants */
#define WIRKUNG_HOEC_USAGE105_ALPHA   105u
#define WIRKUNG_HOEC_USAGE105_ORDER2  4096u
#define WIRKUNG_HOEC_USAGE105_K       15u

/* OP30 / Roter-Punkt CoW shadow & phase-jump ABI constants */
#define WIRKUNG_HOEC_OP30_DIM         8u
#define WIRKUNG_HOEC_OP30_ROWS        11u
#define WIRKUNG_HOEC_OP30_SIG_BOUND   65536
#define WIRKUNG_HOEC_OP30_JUMP_N      729u
#define WIRKUNG_HOEC_OP30_FRAME_MAGIC UINT64_C(0x31304c444d303350)
#define WIRKUNG_HOEC_OP30_LIVE_MAGIC  UINT64_C(0x314556494c303350)
#define WIRKUNG_HOEC_OP30_JUMP_MAGIC  UINT64_C(0x31504d554a303350)

/* Zero-FP integer utilities */
uint64_t hoec_now_ns(void);
uint32_t hoec_crc32_ieee(const uint8_t *data, size_t len);
void     hoec_sha256(const uint8_t *msg, size_t len, uint8_t out[32]);
uint64_t hoec_fnv1a64(const void *data, size_t len);
uint64_t hoec_splitmix64(uint64_t x);
uint64_t hoec_isqrt(uint64_t x);

/* Rational Mobius hyperbolic operations in signed int64 Q24 (zero exp/softmax) */
static inline int64_t hoec_moebius_clamp_q24(int64_t u_q24) {
    if (u_q24 >  WIRKUNG_HOEC_MOEBIUS_MAX_Q24) return  WIRKUNG_HOEC_MOEBIUS_MAX_Q24;
    if (u_q24 < -WIRKUNG_HOEC_MOEBIUS_MAX_Q24) return -WIRKUNG_HOEC_MOEBIUS_MAX_Q24;
    return u_q24;
}

static inline int64_t hoec_moebius_add_q24(int64_t u_q24, int64_t v_q24) {
    u_q24 = hoec_moebius_clamp_q24(u_q24);
    v_q24 = hoec_moebius_clamp_q24(v_q24);
    __int128 prod_q24 = ((__int128)u_q24 * (__int128)v_q24) / (__int128)WIRKUNG_HOEC_Q24_ONE;
    __int128 den = (__int128)WIRKUNG_HOEC_Q24_ONE + prod_q24;
    if (den <= 16LL) {
        return (u_q24 + v_q24 >= 0) ? WIRKUNG_HOEC_MOEBIUS_MAX_Q24 : -WIRKUNG_HOEC_MOEBIUS_MAX_Q24;
    }
    __int128 num = ((__int128)(u_q24 + v_q24)) * (__int128)WIRKUNG_HOEC_Q24_ONE;
    return hoec_moebius_clamp_q24((int64_t)(num / den));
}

static inline int64_t hoec_moebius_odds_q24(int64_t u_q24) {
    u_q24 = hoec_moebius_clamp_q24(u_q24);
    int64_t den = WIRKUNG_HOEC_Q24_ONE - u_q24;
    if (den < 16LL) den = 16LL;
    __int128 num = ((__int128)(WIRKUNG_HOEC_Q24_ONE + u_q24)) * (__int128)WIRKUNG_HOEC_Q24_ONE;
    return (int64_t)(num / (__int128)den);
}

static inline int64_t hoec_moebius_decay_q24(int64_t u_q24, int64_t keep_permil) {
    if (keep_permil < 0) keep_permil = 0;
    if (keep_permil > 1000) keep_permil = 1000;
    return (u_q24 * keep_permil) / 1000LL;
}

#ifdef __cplusplus
}
#endif

#endif /* WIRKUNG_HOEC_ABI_H */
