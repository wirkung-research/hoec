/*
 * mobius_usage105.c — Species S2: MobiusUsage105
 *   Rational Q24 Mobius Hyperbolic Usage-Attention (Zero exp/softmax) +
 *   Usage-105 Structural Order-2 Cone Router & Prefix-Free Bitstream Codec.
 *
 * Owner & Author: David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 */
#include "hoec.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t count[WIRKUNG_HOEC_USAGE105_ALPHA];
} UsageRow;

static const uint8_t USAGE_PAIRS[6][2] = {
    {':', ':'}, {'-', '>'}, {'s', 'u'}, {'e', '8'}, {'h', '1'}, {'_', '_'}
};

static inline uint32_t usage_ctx(uint32_t a, uint32_t b) {
    return (195u * a + 17u * b) & 4095u;
}

static HoecUsageCone build_cone(const UsageRow *r) {
    HoecUsageCone c;
    memset(&c, 0, sizeof(c));
    for (uint32_t t = 0u; t < WIRKUNG_HOEC_USAGE105_ALPHA; ++t) {
        if (r->count[t] == 0u) continue;
        uint32_t i = 0u;
        while (i < (uint32_t)c.len && r->count[c.atom[i]] >= r->count[t]) {
            ++i;
        }
        if (i == WIRKUNG_HOEC_USAGE105_K) continue;
        if (c.len < WIRKUNG_HOEC_USAGE105_K) c.len++;
        if (c.len > i + 1u) {
            memmove(c.atom + i + 1u, c.atom + i, (size_t)(c.len - i - 1u));
        }
        c.atom[i] = (uint8_t)t;
    }
    return c;
}

typedef struct {
    const HoecUsage105Model *model;
    UsageRow                *counts;
    uint8_t                 *out_buf;
    size_t                   out_cap;
    size_t                   out_len;
    uint32_t                 a;
    uint32_t                 b;
    uint32_t                 bits;
    uint32_t                 partial;
    size_t                   atoms;
    int                      overflow;
} UsageEmitter;

static void emit_token(UsageEmitter *e, uint32_t token) {
    uint32_t row = usage_ctx(e->a, e->b);
    if (e->counts) {
        e->counts[e->b].count[token]++;
        e->counts[WIRKUNG_HOEC_USAGE105_ALPHA + row].count[token]++;
    } else {
        const HoecUsageCone *c = &e->model->second[row];
        if (c->len == 0u) c = &e->model->first[e->b];
        uint32_t rank = 0u;
        while (rank < (uint32_t)c->len && c->atom[rank] != token) ++rank;
        uint32_t bits = 0u, code = 0u;
        if (rank == (uint32_t)c->len) {
            bits = 12u;
            code = 31u | (token << 5);
        } else if (rank < 2u) {
            bits = rank + 1u;
            code = rank;
        } else if (rank < 4u) {
            bits = 4u;
            code = 3u | ((rank - 2u) << 3);
        } else if (rank < 8u) {
            bits = 6u;
            code = 7u | ((rank - 4u) << 4);
        } else {
            bits = 8u;
            code = 15u | ((rank - 8u) << 5);
        }
        e->partial |= code << e->bits;
        e->bits += bits;
        while (e->bits >= 8u) {
            if (e->out_len >= e->out_cap) {
                e->overflow = 1;
                e->bits = 0u;
                break;
            }
            e->out_buf[e->out_len++] = (uint8_t)(e->partial & 0xFFu);
            e->partial >>= 8;
            e->bits -= 8u;
        }
    }
    e->atoms++;
    e->a = e->b;
    e->b = token;
}

static void encode_key(UsageEmitter *e, const uint8_t *p, size_t n) {
    e->a = 0u;
    e->b = 0u;
    for (size_t i = 0u; i < n; ++i) {
        uint8_t ch = p[i];
        uint32_t k = 0u;
        if (i + 1u < n) {
            while (k < 6u && memcmp(p + i, USAGE_PAIRS[k], 2u) != 0) ++k;
            if (k < 6u) {
                emit_token(e, 99u + k);
                ++i;
                continue;
            }
        }
        if (ch >= 32u && ch <= 126u) {
            emit_token(e, (uint32_t)ch - 31u);
        } else if (ch == '\n' || ch == '\t') {
            emit_token(e, (ch == '\n') ? 96u : 97u);
        } else {
            emit_token(e, 98u);
            emit_token(e, 1u + (uint32_t)(ch >> 4));
            emit_token(e, 1u + (uint32_t)(ch & 15u));
        }
    }
    emit_token(e, 0u);
}

static int take_bits(const uint8_t *p, size_t nbits, size_t *pos, uint32_t bits) {
    if (*pos > nbits || bits > nbits - *pos) return -1;
    uint32_t v = 0u;
    for (uint32_t i = 0u; i < bits; ++i, ++(*pos)) {
        v |= ((uint32_t)((p[*pos / 8u] >> (*pos % 8u)) & 1u)) << i;
    }
    return (int)v;
}

static int next_token(const uint8_t *p, size_t nbits, size_t *pos, const HoecUsageCone *c) {
    int ones = 0;
    while (ones < 5) {
        int bit = take_bits(p, nbits, pos, 1u);
        if (bit < 0) return -1;
        if (bit == 0) break;
        ++ones;
    }
    if (ones == 5) {
        int t = take_bits(p, nbits, pos, 7u);
        return (t >= 0 && t < (int)WIRKUNG_HOEC_USAGE105_ALPHA) ? t : -1;
    }
    int extra = take_bits(p, nbits, pos, (ones > 1) ? (uint32_t)(ones - 1) : 0u);
    if (extra < 0) return -1;
    uint32_t rank = (ones ? (1u << (ones - 1)) : 0u) + (uint32_t)extra;
    return (rank < (uint32_t)c->len) ? (int)c->atom[rank] : -1;
}

static bool decode_verify_one(const uint8_t *p, size_t nbits, size_t *pos,
                              const HoecUsage105Model *m, const uint8_t *key, size_t len) {
    uint32_t a = 0u, b = 0u, esc = 0u, hi = 0u;
    size_t used = 0u;
    for (;;) {
        const HoecUsageCone *c = &m->second[usage_ctx(a, b)];
        if (c->len == 0u) c = &m->first[b];
        int t = next_token(p, nbits, pos, c);
        if (t < 0) return false;
        a = b;
        b = (uint32_t)t;
        if (esc) {
            if (t < 1 || t > 16) return false;
            if (esc == 1u) {
                hi = (uint32_t)(t - 1) << 4;
                esc = 2u;
                continue;
            }
            if (used >= len || key[used++] != (uint8_t)(hi | (uint32_t)(t - 1))) return false;
            esc = 0u;
        } else if (t == 0) {
            return used == len;
        } else if (t == 98) {
            esc = 1u;
        } else if (t >= 99) {
            if (len - used < 2u || memcmp(key + used, USAGE_PAIRS[t - 99], 2u) != 0) return false;
            used += 2u;
        } else {
            uint8_t expected = (uint8_t)((t == 96) ? '\n' : (t == 97) ? '\t' : (31 + t));
            if (used >= len || key[used++] != expected) return false;
        }
    }
}

void hoec_mobius_bank_init(HoecMobiusBank *bank) {
    if (!bank) return;
    memset(bank, 0, sizeof(*bank));
}

int64_t hoec_mobius_route_update(
    HoecMobiusBank *bank,
    uint32_t route_id,
    int64_t delta_q24,
    int64_t keep_permil
) {
    if (!bank) return 0;
    uint32_t idx = route_id & 15u;
    int64_t decayed = hoec_moebius_decay_q24(bank->route_u_q24[idx], keep_permil);
    int64_t sum = hoec_moebius_add_q24(decayed, delta_q24);
    if (sum >= WIRKUNG_HOEC_MOEBIUS_MAX_Q24 || sum <= -WIRKUNG_HOEC_MOEBIUS_MAX_Q24) {
        bank->anti_crowd_clamps++;
    }
    bank->route_u_q24[idx] = sum;
    bank->route_hits[idx]++;
    bank->total_updates++;
    return sum;
}

int64_t hoec_mobius_organ_update(
    HoecMobiusBank *bank,
    uint32_t organ_id,
    int64_t delta_q24,
    int64_t keep_permil
) {
    if (!bank) return 0;
    uint32_t idx = organ_id & 63u;
    int64_t decayed = hoec_moebius_decay_q24(bank->organ_u_q24[idx], keep_permil);
    int64_t sum = hoec_moebius_add_q24(decayed, delta_q24);
    if (sum >= WIRKUNG_HOEC_MOEBIUS_MAX_Q24 || sum <= -WIRKUNG_HOEC_MOEBIUS_MAX_Q24) {
        bank->anti_crowd_clamps++;
    }
    bank->organ_u_q24[idx] = sum;
    bank->total_updates++;
    return sum;
}

int64_t hoec_mobius_attention_score_q16(int64_t u_q24, int64_t v_q24) {
    int64_t ou = hoec_moebius_odds_q24(u_q24);
    int64_t ov = hoec_moebius_odds_q24(v_q24);
    __int128 prod = ((__int128)ou * (__int128)ov) >> 32;
    if (prod > (1LL << 40)) prod = (1LL << 40);
    return (int64_t)prod;
}

int hoec_usage105_train(
    HoecUsage105Model *m,
    const uint8_t *const *keys,
    const size_t *lens,
    size_t n,
    uint32_t *out_distinct_atoms
) {
    if (!m || !keys || !lens || n == 0u) return -1;
    UsageRow *rows = (UsageRow *)calloc(WIRKUNG_HOEC_USAGE105_ALPHA + WIRKUNG_HOEC_USAGE105_ORDER2,
                                        sizeof(UsageRow));
    if (!rows) return -1;
    UsageEmitter e;
    memset(&e, 0, sizeof(e));
    e.counts = rows;
    for (size_t i = 0u; i < n; ++i) {
        if (!keys[i] && lens[i] > 0u) {
            free(rows);
            return -1;
        }
        encode_key(&e, keys[i], lens[i]);
    }
    memset(m, 0, sizeof(*m));
    uint32_t distinct = 0u;
    for (uint32_t i = 0u; i < WIRKUNG_HOEC_USAGE105_ALPHA; ++i) {
        m->first[i] = build_cone(&rows[i]);
        bool seen = false;
        for (uint32_t j = 0u; j < WIRKUNG_HOEC_USAGE105_ALPHA; ++j) {
            if (rows[j].count[i] != 0u) { seen = true; break; }
        }
        if (seen) distinct++;
    }
    for (uint32_t i = 0u; i < WIRKUNG_HOEC_USAGE105_ORDER2; ++i) {
        m->second[i] = build_cone(&rows[WIRKUNG_HOEC_USAGE105_ALPHA + i]);
    }
    free(rows);
    if (out_distinct_atoms) *out_distinct_atoms = distinct;
    return 0;
}

int hoec_usage105_encode(
    const HoecUsage105Model *m,
    const uint8_t *const *keys,
    const size_t *lens,
    size_t n,
    uint8_t *out_buf,
    size_t out_cap,
    size_t *out_bytes,
    size_t *out_bits,
    size_t *out_atoms
) {
    if (!m || !keys || !lens || !out_buf || n == 0u) return -1;
    UsageEmitter e;
    memset(&e, 0, sizeof(e));
    e.model   = m;
    e.out_buf = out_buf;
    e.out_cap = out_cap;
    for (size_t i = 0u; i < n; ++i) {
        encode_key(&e, keys[i], lens[i]);
        if (e.overflow) return -2;
    }
    size_t total_bits = e.out_len * 8u + (size_t)e.bits;
    if (e.bits > 0u) {
        if (e.out_len >= e.out_cap) return -2;
        e.out_buf[e.out_len++] = (uint8_t)(e.partial & 0xFFu);
    }
    if (out_bytes) *out_bytes = e.out_len;
    if (out_bits)  *out_bits  = total_bits;
    if (out_atoms) *out_atoms = e.atoms;
    return 0;
}

int hoec_usage105_decode_verify(
    const HoecUsage105Model *m,
    const uint8_t *buf,
    size_t bits,
    const uint8_t *const *keys,
    const size_t *lens,
    size_t n,
    uint32_t *out_mismatches
) {
    if (!m || !buf || !keys || !lens) return -1;
    size_t pos = 0u;
    uint32_t mismatches = 0u;
    for (size_t i = 0u; i < n; ++i) {
        if (!decode_verify_one(buf, bits, &pos, m, keys[i], lens[i])) {
            mismatches++;
            break;
        }
    }
    if (pos != bits) mismatches++;
    if (out_mismatches) *out_mismatches = mismatches;
    return (mismatches == 0u) ? 0 : -1;
}

int hoec_usage105_route_key(
    const HoecUsage105Model *m,
    const uint8_t *key,
    size_t len,
    HoecMobiusBank *bank,
    uint32_t route_id,
    int64_t *out_u_q24,
    uint32_t *out_top2_hits,
    uint32_t *out_tokens
) {
    if (!m || !key || !bank) return -1;
    uint32_t a = 0u, b = 0u, top2_hits = 0u, tokens = 0u;
    for (size_t i = 0u; i <= len; ++i) {
        uint32_t tok = 0u;
        if (i < len) {
            uint8_t ch = key[i];
            uint32_t k = 0u;
            if (i + 1u < len) {
                while (k < 6u && memcmp(key + i, USAGE_PAIRS[k], 2u) != 0) ++k;
            }
            if (k < 6u) {
                tok = 99u + k;
                ++i;
            } else if (ch >= 32u && ch <= 126u) {
                tok = (uint32_t)ch - 31u;
            } else if (ch == '\n' || ch == '\t') {
                tok = (ch == '\n') ? 96u : 97u;
            } else {
                tok = 98u;
            }
        }
        const HoecUsageCone *c = &m->second[usage_ctx(a, b)];
        if (c->len == 0u) c = &m->first[b];
        uint32_t rank = 0u;
        while (rank < (uint32_t)c->len && c->atom[rank] != tok) ++rank;
        int64_t step_delta_q24;
        if (rank < 2u) {
            top2_hits++;
            step_delta_q24 = (rank == 0u) ? (WIRKUNG_HOEC_Q24_ONE / 4LL) : (WIRKUNG_HOEC_Q24_ONE / 8LL);
        } else if (rank < (uint32_t)c->len) {
            step_delta_q24 = WIRKUNG_HOEC_Q24_ONE / 16LL;
        } else {
            step_delta_q24 = -(WIRKUNG_HOEC_Q24_ONE / 8LL);
        }
        hoec_mobius_route_update(bank, route_id, step_delta_q24, 985LL);
        tokens++;
        a = b;
        b = tok;
    }
    if (out_u_q24)     *out_u_q24 = bank->route_u_q24[route_id & 15u];
    if (out_top2_hits) *out_top2_hits = top2_hits;
    if (out_tokens)    *out_tokens = tokens;
    return 0;
}

int hoec_mobius_usage105_bench(
    const uint8_t *const *keys,
    const size_t *lens,
    size_t n,
    HoecUsage105Report *rep
) {
    if (!keys || !lens || n == 0u || !rep) return -1;
    memset(rep, 0, sizeof(*rep));
    rep->keys = (uint32_t)n;
    rep->codec_table_bytes = (uint32_t)sizeof(HoecUsage105Model);

    uint64_t t0 = hoec_now_ns();
    HoecUsage105Model *m = (HoecUsage105Model *)calloc(1u, sizeof(HoecUsage105Model));
    if (!m) return -1;
    if (hoec_usage105_train(m, keys, lens, n, &rep->distinct_atoms) != 0) {
        free(m);
        return -1;
    }

    size_t cap = 64u;
    for (size_t i = 0u; i < n; ++i) cap += lens[i] * 3u + 4u;
    uint8_t *buf = (uint8_t *)calloc(1u, cap);
    if (!buf) {
        free(m);
        return -1;
    }

    size_t bytes = 0u, bits = 0u, atoms = 0u;
    if (hoec_usage105_encode(m, keys, lens, n, buf, cap, &bytes, &bits, &atoms) != 0) {
        free(buf);
        free(m);
        return -1;
    }
    rep->bitstream_bytes = (uint32_t)bytes;
    rep->bitstream_bits = (uint32_t)bits;
    rep->total_atoms_emitted = (uint32_t)atoms;
    hoec_sha256(buf, bytes, rep->bitstream_sha256);

    uint32_t mismatches = 0u;
    hoec_usage105_decode_verify(m, buf, bits, keys, lens, n, &mismatches);
    rep->mismatches = mismatches;

    HoecMobiusBank bank;
    hoec_mobius_bank_init(&bank);
    /* Stress crowd saturation: 128 positive pulses on route 0 */
    for (uint32_t s = 0u; s < 128u; ++s) {
        hoec_mobius_route_update(&bank, 0u, WIRKUNG_HOEC_Q24_ONE / 2LL, 1000LL);
    }
    for (size_t i = 0u; i < n; ++i) {
        uint32_t rid = (uint32_t)(i & 15u);
        if (rid == 0u) rid = 1u;
        int64_t u_q24 = 0;
        hoec_usage105_route_key(m, keys[i], lens[i], &bank, rid, &u_q24, NULL, NULL);
    }

    rep->min_odds_q24 = INT64_MAX;
    rep->max_odds_q24 = INT64_MIN;
    for (uint32_t r = 0u; r < 16u; ++r) {
        int64_t u = bank.route_u_q24[r];
        int64_t au = (u >= 0) ? u : -u;
        if ((uint32_t)au > rep->max_abs_u_q24) rep->max_abs_u_q24 = (uint32_t)au;
        if (au >= WIRKUNG_HOEC_Q24_ONE) rep->polarity_violations++;
        int64_t odds = hoec_moebius_odds_q24(u);
        if (odds < rep->min_odds_q24) rep->min_odds_q24 = odds;
        if (odds > rep->max_odds_q24) rep->max_odds_q24 = odds;
    }
    rep->crowd_clamps = (uint32_t)bank.anti_crowd_clamps;
    rep->elapsed_ns = hoec_now_ns() - t0;

    free(buf);
    free(m);
    return 0;
}
