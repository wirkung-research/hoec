/*
 * ntt64_lens.c — Species S1: HOEC2_NTT64
 *   Exact Prime-Field 64x64 2D Number-Theoretic Transform over F_998244353,
 *   Multi-Lens Deconvolution, Spectral Syndrome Extraction, and Signed Coset Butterfly.
 *
 * Owner & Author: David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 */
#include "hoec.h"

#include <string.h>

uint32_t hoec_ntt_modpow(uint32_t base, uint32_t exp) {
    uint64_t res = 1ULL;
    uint64_t b = base % WIRKUNG_HOEC_NTT_MOD;
    while (exp > 0u) {
        if (exp & 1u) res = (res * b) % WIRKUNG_HOEC_NTT_MOD;
        b = (b * b) % WIRKUNG_HOEC_NTT_MOD;
        exp >>= 1u;
    }
    return (uint32_t)res;
}

void hoec_ntt64_1d(uint32_t a[WIRKUNG_HOEC_NTT_N], int invert) {
    for (uint32_t i = 1u, j = 0u; i < WIRKUNG_HOEC_NTT_N; ++i) {
        uint32_t bit = WIRKUNG_HOEC_NTT_N >> 1u;
        for (; j & bit; bit >>= 1u) j ^= bit;
        j ^= bit;
        if (i < j) {
            uint32_t t = a[i];
            a[i] = a[j];
            a[j] = t;
        }
    }

    for (uint32_t len = 2u; len <= WIRKUNG_HOEC_NTT_N; len <<= 1u) {
        uint32_t wlen = hoec_ntt_modpow(WIRKUNG_HOEC_NTT_PRIM, (WIRKUNG_HOEC_NTT_MOD - 1u) / len);
        if (invert) wlen = hoec_ntt_modpow(wlen, WIRKUNG_HOEC_NTT_MOD - 2u);
        uint32_t half = len >> 1u;
        for (uint32_t i = 0u; i < WIRKUNG_HOEC_NTT_N; i += len) {
            uint64_t w = 1ULL;
            for (uint32_t j = 0u; j < half; ++j) {
                uint32_t u = a[i + j];
                uint32_t v = (uint32_t)(((uint64_t)a[i + j + half] * w) % WIRKUNG_HOEC_NTT_MOD);
                uint32_t s = u + v;
                if (s >= WIRKUNG_HOEC_NTT_MOD) s -= WIRKUNG_HOEC_NTT_MOD;
                uint32_t d = (u >= v) ? (u - v) : (u + WIRKUNG_HOEC_NTT_MOD - v);
                a[i + j] = s;
                a[i + j + half] = d;
                w = (w * wlen) % WIRKUNG_HOEC_NTT_MOD;
            }
        }
    }

    if (invert) {
        uint32_t inv_n = hoec_ntt_modpow(WIRKUNG_HOEC_NTT_N, WIRKUNG_HOEC_NTT_MOD - 2u);
        for (uint32_t i = 0u; i < WIRKUNG_HOEC_NTT_N; ++i) {
            a[i] = (uint32_t)(((uint64_t)a[i] * inv_n) % WIRKUNG_HOEC_NTT_MOD);
        }
    }
}

void hoec_ntt64_2d(uint32_t grid[WIRKUNG_HOEC_NTT_N][WIRKUNG_HOEC_NTT_N], int invert) {
    uint32_t col[WIRKUNG_HOEC_NTT_N];
    if (!invert) {
        for (uint32_t r = 0u; r < WIRKUNG_HOEC_NTT_N; ++r) {
            for (uint32_t c = 0u; c < WIRKUNG_HOEC_NTT_N; ++c) {
                grid[r][c] %= WIRKUNG_HOEC_NTT_MOD;
            }
            hoec_ntt64_1d(grid[r], 0);
        }
        for (uint32_t c = 0u; c < WIRKUNG_HOEC_NTT_N; ++c) {
            for (uint32_t r = 0u; r < WIRKUNG_HOEC_NTT_N; ++r) col[r] = grid[r][c];
            hoec_ntt64_1d(col, 0);
            for (uint32_t r = 0u; r < WIRKUNG_HOEC_NTT_N; ++r) grid[r][c] = col[r];
        }
    } else {
        for (uint32_t c = 0u; c < WIRKUNG_HOEC_NTT_N; ++c) {
            for (uint32_t r = 0u; r < WIRKUNG_HOEC_NTT_N; ++r) col[r] = grid[r][c] % WIRKUNG_HOEC_NTT_MOD;
            hoec_ntt64_1d(col, 1);
            for (uint32_t r = 0u; r < WIRKUNG_HOEC_NTT_N; ++r) grid[r][c] = col[r];
        }
        for (uint32_t r = 0u; r < WIRKUNG_HOEC_NTT_N; ++r) {
            hoec_ntt64_1d(grid[r], 1);
        }
    }
}

int hoec_ntt64_apply_lens(
    const uint32_t data[WIRKUNG_HOEC_NTT_N],
    const uint32_t op[WIRKUNG_HOEC_NTT_N],
    uint32_t *out_field,
    uint32_t out_conv[WIRKUNG_HOEC_NTT_N],
    uint32_t *out_max_err
) {
    if (!data || !op || !out_field || !out_conv) return -1;
    uint32_t d_hat[WIRKUNG_HOEC_NTT_N];
    uint32_t o_hat[WIRKUNG_HOEC_NTT_N];
    for (uint32_t i = 0u; i < WIRKUNG_HOEC_NTT_N; ++i) {
        d_hat[i] = data[i] % WIRKUNG_HOEC_NTT_MOD;
        o_hat[i] = op[i] % WIRKUNG_HOEC_NTT_MOD;
    }
    hoec_ntt64_1d(d_hat, 0);
    hoec_ntt64_1d(o_hat, 0);

    for (uint32_t i = 0u; i < WIRKUNG_HOEC_NTT_N; ++i) {
        uint64_t di = d_hat[i];
        uint32_t *row = out_field + (size_t)i * WIRKUNG_HOEC_NTT_N;
        for (uint32_t j = 0u; j < WIRKUNG_HOEC_NTT_N; ++j) {
            row[j] = (uint32_t)((di * o_hat[j]) % WIRKUNG_HOEC_NTT_MOD);
        }
    }

    for (uint32_t k = 0u; k < WIRKUNG_HOEC_NTT_N; ++k) {
        out_conv[k] = out_field[k * WIRKUNG_HOEC_NTT_N + k];
    }
    hoec_ntt64_1d(out_conv, 1);

    uint32_t max_err = 0u;
    for (uint32_t t = 0u; t < WIRKUNG_HOEC_NTT_N; ++t) {
        uint64_t acc = 0ULL;
        for (uint32_t j = 0u; j < WIRKUNG_HOEC_NTT_N; ++j) {
            uint32_t dj = data[j] % WIRKUNG_HOEC_NTT_MOD;
            uint32_t oj = op[(t + WIRKUNG_HOEC_NTT_N - j) & (WIRKUNG_HOEC_NTT_N - 1u)] % WIRKUNG_HOEC_NTT_MOD;
            acc = (acc + (uint64_t)dj * oj) % WIRKUNG_HOEC_NTT_MOD;
        }
        uint32_t ref = (uint32_t)acc;
        uint32_t err = (out_conv[t] >= ref) ? (out_conv[t] - ref) : (ref - out_conv[t]);
        if (err > max_err) max_err = err;
    }
    if (out_max_err) *out_max_err = max_err;
    return (max_err == 0u) ? 0 : -1;
}

int hoec_ntt64_deconvolve_lens(
    const uint32_t conv[WIRKUNG_HOEC_NTT_N],
    const uint32_t op[WIRKUNG_HOEC_NTT_N],
    uint32_t out_recovered[WIRKUNG_HOEC_NTT_N],
    uint32_t *out_zero_bins
) {
    if (!conv || !op || !out_recovered) return -1;
    uint32_t c_hat[WIRKUNG_HOEC_NTT_N];
    uint32_t o_hat[WIRKUNG_HOEC_NTT_N];
    for (uint32_t i = 0u; i < WIRKUNG_HOEC_NTT_N; ++i) {
        c_hat[i] = conv[i] % WIRKUNG_HOEC_NTT_MOD;
        o_hat[i] = op[i] % WIRKUNG_HOEC_NTT_MOD;
    }
    hoec_ntt64_1d(c_hat, 0);
    hoec_ntt64_1d(o_hat, 0);

    uint32_t zero_bins = 0u;
    for (uint32_t k = 0u; k < WIRKUNG_HOEC_NTT_N; ++k) {
        if (o_hat[k] == 0u) {
            zero_bins++;
            out_recovered[k] = 0u;
        } else {
            uint32_t inv_o = hoec_ntt_modpow(o_hat[k], WIRKUNG_HOEC_NTT_MOD - 2u);
            out_recovered[k] = (uint32_t)(((uint64_t)c_hat[k] * inv_o) % WIRKUNG_HOEC_NTT_MOD);
        }
    }
    hoec_ntt64_1d(out_recovered, 1);
    if (out_zero_bins) *out_zero_bins = zero_bins;
    return (zero_bins == 0u) ? 0 : -2;
}

void hoec_ntt64_syndrome(
    const uint32_t *field,
    int32_t out_sig8[WIRKUNG_HOEC_OP30_DIM],
    uint32_t out_bins16[16]
) {
    if (!field) return;
    if (out_sig8) {
        for (uint32_t b = 0u; b < WIRKUNG_HOEC_OP30_DIM; ++b) {
            int64_t acc = 0;
            for (uint32_t r = 0u; r < 8u; ++r) {
                uint32_t row = b * 8u + r;
                for (uint32_t c = 0u; c < WIRKUNG_HOEC_NTT_N; ++c) {
                    uint32_t v = field[row * WIRKUNG_HOEC_NTT_N + c];
                    int64_t centered = (v > (WIRKUNG_HOEC_NTT_MOD / 2u))
                                     ? (int64_t)v - (int64_t)WIRKUNG_HOEC_NTT_MOD
                                     : (int64_t)v;
                    int64_t sgn = (((row ^ c) & 1u) == 0u) ? 1LL : -1LL;
                    acc += sgn * (centered % 4096LL);
                }
            }
            if (acc > 65536LL) acc = 65536LL;
            if (acc < -65536LL) acc = -65536LL;
            out_sig8[b] = (int32_t)acc;
        }
    }
    if (out_bins16) {
        for (uint32_t k = 0u; k < 16u; ++k) {
            uint64_t mix = 0ULL;
            for (uint32_t j = 0u; j < 256u; ++j) {
                mix = (mix * 131ULL + field[k * 256u + j]) % WIRKUNG_HOEC_NTT_MOD;
            }
            out_bins16[k] = (uint32_t)mix;
        }
    }
}

int hoec_coset_plan_init(HoecCosetPlan *plan, uint32_t width, uint64_t seed) {
    if (!plan) return -1;
    if (width != 4u && width != 8u && width != 16u && width != 32u && width != 64u) return -1;
    memset(plan, 0, sizeof(*plan));
    plan->width = width;

    uint8_t row_perm[256];
    uint8_t col_perm[256];
    for (uint32_t i = 0u; i < 256u; ++i) {
        row_perm[i] = (uint8_t)i;
        col_perm[i] = (uint8_t)i;
    }
    uint64_t st = seed ^ 0xA5A55A5A12345678ULL;
    for (uint32_t i = 255u; i > 0u; --i) {
        st = hoec_splitmix64(st);
        uint32_t j = (uint32_t)(st % (uint64_t)(i + 1u));
        uint8_t tmp = row_perm[i]; row_perm[i] = row_perm[j]; row_perm[j] = tmp;
        st = hoec_splitmix64(st);
        uint32_t k = (uint32_t)(st % (uint64_t)(i + 1u));
        tmp = col_perm[i]; col_perm[i] = col_perm[k]; col_perm[k] = tmp;
    }
    for (uint32_t i = 0u; i < 256u; ++i) {
        plan->rows[i] = row_perm[i];
        plan->cols[i] = col_perm[i];
        st = hoec_splitmix64(st);
        plan->in_sign[i]  = (st & 1ULL) ? -1 : 1;
        plan->out_sign[i] = (st & 2ULL) ? -1 : 1;
    }
    return 0;
}

void hoec_coset_forward(const HoecCosetPlan *plan, const int32_t x[256], int64_t y[256]) {
    if (!plan || !x || !y) return;
    int64_t d[256];
    for (uint32_t j = 0u; j < 256u; ++j) {
        d[j] = (int64_t)x[plan->cols[j]] * (int64_t)plan->in_sign[j];
    }
    for (uint32_t h = 1u; h < plan->width; h <<= 1u) {
        for (uint32_t i = 0u; i < 256u; i += (h << 1u)) {
            for (uint32_t j = i; j < i + h; ++j) {
                int64_t t = d[j];
                int64_t r = d[j + h];
                d[j]     = t + r;
                d[j + h] = t - r;
            }
        }
    }
    for (uint32_t j = 0u; j < 256u; ++j) {
        y[plan->rows[j]] = d[j] * (int64_t)plan->out_sign[j];
    }
}

void hoec_coset_backward(const HoecCosetPlan *plan, const int64_t y[256], int32_t x[256]) {
    if (!plan || !y || !x || plan->width == 0u) return;
    int64_t d[256];
    for (uint32_t j = 0u; j < 256u; ++j) {
        d[j] = y[plan->rows[j]] * (int64_t)plan->out_sign[j];
    }
    for (uint32_t h = 1u; h < plan->width; h <<= 1u) {
        for (uint32_t i = 0u; i < 256u; i += (h << 1u)) {
            for (uint32_t j = i; j < i + h; ++j) {
                int64_t v = d[j];
                int64_t r = d[j + h];
                d[j]     = v + r;
                d[j + h] = v - r;
            }
        }
    }
    int64_t w = (int64_t)plan->width;
    for (uint32_t j = 0u; j < 256u; ++j) {
        x[plan->cols[j]] = (int32_t)((d[j] * (int64_t)plan->in_sign[j]) / w);
    }
}

/* Pure integer Q24 approximation of radix-2 DFT drift over 64 points (contrast reference) */
static uint32_t sim_q24_fft_roundtrip_drift(const uint32_t data[64]) {
    /* Twiddle rounding in fixed 24-bit fractional precision:
     * Re(W^k) ~ integer Q24 cosine via 64-entry exact Q24 table using Taylor-free Chebyshev recurrences
     * yields truncation error accumulation on inverse scaling / twiddle products. */
    static const int32_t cos64_q24[16] = {
        16777216, 16696486, 16455075, 16055315, 15501053, 14797600, 13951672, 12971316,
        11865807, 10645547,  9321942,  7907271,  6414552,  4857396,  3249857,  1606301
    };
    int64_t re[64], im[64];
    for (uint32_t k = 0u; k < 64u; ++k) {
        int64_t acc_r = 0, acc_i = 0;
        for (uint32_t n = 0u; n < 64u; ++n) {
            uint32_t idx = (k * n) & 63u;
            uint32_t q = idx >> 4;
            uint32_t r = idx & 15u;
            int32_t c = 0, s = 0;
            if (q == 0u)      { c =  cos64_q24[r]; s = (r == 0u) ? 0 : -cos64_q24[16u - r]; }
            else if (q == 1u) { c = (r == 0u) ? 0 : -cos64_q24[16u - r]; s = -cos64_q24[r]; }
            else if (q == 2u) { c = -cos64_q24[r]; s = (r == 0u) ? 0 :  cos64_q24[16u - r]; }
            else              { c = (r == 0u) ? 0 :  cos64_q24[16u - r]; s =  cos64_q24[r]; }
            int64_t x = (int64_t)(data[n] & 0xFFFFu);
            acc_r += (x * c) >> 24;
            acc_i += (x * s) >> 24;
        }
        re[k] = acc_r;
        im[k] = acc_i;
    }
    uint32_t max_drift = 0u;
    for (uint32_t n = 0u; n < 64u; ++n) {
        int64_t acc = 0;
        for (uint32_t k = 0u; k < 64u; ++k) {
            uint32_t idx = (k * n) & 63u;
            uint32_t q = idx >> 4;
            uint32_t r = idx & 15u;
            int32_t c = 0, s = 0;
            if (q == 0u)      { c =  cos64_q24[r]; s = (r == 0u) ? 0 :  cos64_q24[16u - r]; }
            else if (q == 1u) { c = (r == 0u) ? 0 : -cos64_q24[16u - r]; s =  cos64_q24[r]; }
            else if (q == 2u) { c = -cos64_q24[r]; s = (r == 0u) ? 0 : -cos64_q24[16u - r]; }
            else              { c = (r == 0u) ? 0 :  cos64_q24[16u - r]; s = -cos64_q24[r]; }
            acc += ((re[k] * c - im[k] * s) >> 24);
        }
        int64_t rec = acc / 64;
        int64_t orig = (int64_t)(data[n] & 0xFFFFu);
        uint32_t diff = (uint32_t)((rec >= orig) ? (rec - orig) : (orig - rec));
        if (diff > max_drift) max_drift = diff;
    }
    return max_drift;
}

int hoec_ntt64_bench(uint32_t n_trials, uint64_t seed, HoecNtt64Report *rep) {
    if (!rep || n_trials == 0u) return -1;
    memset(rep, 0, sizeof(*rep));
    rep->n_trials = n_trials;

    uint64_t t0 = hoec_now_ns();
    uint64_t rng = seed ? seed : 0x517CC1B727220A95ULL;
    uint32_t field[WIRKUNG_HOEC_NTT_N2];
    uint32_t grid[WIRKUNG_HOEC_NTT_N][WIRKUNG_HOEC_NTT_N];
    uint32_t grid_ref[WIRKUNG_HOEC_NTT_N][WIRKUNG_HOEC_NTT_N];
    HoecCosetPlan plan;
    if (hoec_coset_plan_init(&plan, 16u, rng) != 0) return -1;

    for (uint32_t t = 0u; t < n_trials; ++t) {
        uint32_t data[WIRKUNG_HOEC_NTT_N];
        uint32_t op[WIRKUNG_HOEC_NTT_N];
        uint32_t conv[WIRKUNG_HOEC_NTT_N];
        uint32_t rec[WIRKUNG_HOEC_NTT_N];
        uint32_t o_hat[WIRKUNG_HOEC_NTT_N];

        for (uint32_t i = 0u; i < WIRKUNG_HOEC_NTT_N; ++i) {
            rng = hoec_splitmix64(rng);
            data[i] = (uint32_t)(rng % WIRKUNG_HOEC_NTT_MOD);
            rng = hoec_splitmix64(rng);
            op[i] = (uint32_t)(rng % WIRKUNG_HOEC_NTT_MOD);
        }
        /* Ensure invertible operator in F_p NTT space */
        for (uint32_t attempt = 0u; attempt < 8u; ++attempt) {
            memcpy(o_hat, op, sizeof(op));
            hoec_ntt64_1d(o_hat, 0);
            int has_zero = 0;
            for (uint32_t k = 0u; k < WIRKUNG_HOEC_NTT_N; ++k) {
                if (o_hat[k] == 0u) { has_zero = 1; break; }
            }
            if (!has_zero) break;
            op[0] = (op[0] + 1u) % WIRKUNG_HOEC_NTT_MOD;
        }

        uint32_t conv_err = 0u;
        if (hoec_ntt64_apply_lens(data, op, field, conv, &conv_err) == 0 && conv_err == 0u) {
            rep->n_exact_conv++;
        } else if (conv_err > rep->max_ulp_err) {
            rep->max_ulp_err = conv_err;
        }

        uint32_t zero_bins = 0u;
        if (hoec_ntt64_deconvolve_lens(conv, op, rec, &zero_bins) == 0 && zero_bins == 0u) {
            uint32_t diff = 0u;
            for (uint32_t i = 0u; i < WIRKUNG_HOEC_NTT_N; ++i) {
                uint32_t d = (rec[i] >= data[i]) ? (rec[i] - data[i]) : (data[i] - rec[i]);
                if (d > diff) diff = d;
            }
            if (diff == 0u) rep->n_exact_deconv++;
            if (diff > rep->max_ulp_err) rep->max_ulp_err = diff;
        }

        /* 2D 64x64 NTT round-trip */
        for (uint32_t r = 0u; r < WIRKUNG_HOEC_NTT_N; ++r) {
            for (uint32_t c = 0u; c < WIRKUNG_HOEC_NTT_N; ++c) {
                uint32_t val = field[r * WIRKUNG_HOEC_NTT_N + c];
                grid[r][c] = val;
                grid_ref[r][c] = val;
            }
        }
        hoec_ntt64_2d(grid, 0);
        hoec_ntt64_2d(grid, 1);
        if (memcmp(grid, grid_ref, sizeof(grid)) == 0) {
            rep->n_exact_2d++;
        } else {
            rep->max_ulp_err++;
        }

        /* Signed coset butterfly 256-lane round-trip */
        int32_t x_in[256], x_out[256];
        int64_t y_mid[256];
        for (uint32_t i = 0u; i < 256u; ++i) {
            rng = hoec_splitmix64(rng);
            x_in[i] = (int32_t)(rng & 0xFFFFULL) - 32768;
        }
        hoec_coset_forward(&plan, x_in, y_mid);
        hoec_coset_backward(&plan, y_mid, x_out);
        if (memcmp(x_in, x_out, sizeof(x_in)) == 0) {
            rep->n_exact_coset++;
        }

        /* Contrast drift under finite-precision Q24 sinusoidal FFT */
        uint32_t d24 = sim_q24_fft_roundtrip_drift(data);
        if (d24 > 0u) rep->sim_fp24_nonzero_drift_trials++;
        if (d24 > rep->sim_fp24_max_drift) rep->sim_fp24_max_drift = d24;
    }

    rep->elapsed_ns = hoec_now_ns() - t0;
    return 0;
}
