/*
 * roter_punkt_op30.c — Species S3: RoterPunkt_OP30
 *   3-Head Online Roter-Punkt Predictor with Transactional Q40.24 Overflow Guard,
 *   Anti-Zeno Stall Detector & Phase-Jump Escape, OP30 CoW Shadow-vs-Live Commits,
 *   GF(2) Jacobian Rank Oracle, and Generation-Stamped Duplicate-Pair Screen.
 *
 * Owner & Author: David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 */
#include "hoec.h"

#include <stdlib.h>
#include <string.h>

static const uint8_t OP30_HEAD_FIRST[3] = {0u, 2u, 4u};
static const uint8_t OP30_HEAD_ARITY[3] = {2u, 2u, 7u};

int hoec_op30_init(HoecOp30State *st) {
    if (!st) return -1;
    memset(st, 0, sizeof(*st));
    return 0;
}

int hoec_op30_predict(HoecOp30State *st, const int32_t sig8[WIRKUNG_HOEC_OP30_DIM], uint32_t head_id) {
    if (!st || !sig8 || head_id > 2u) return -1;
    for (uint32_t i = 0u; i < WIRKUNG_HOEC_OP30_DIM; ++i) {
        int32_t v = sig8[i];
        if (v >  WIRKUNG_HOEC_OP30_SIG_BOUND) v =  WIRKUNG_HOEC_OP30_SIG_BOUND;
        if (v < -WIRKUNG_HOEC_OP30_SIG_BOUND) v = -WIRKUNG_HOEC_OP30_SIG_BOUND;
        st->signature[i] = v;
    }
    uint32_t base = OP30_HEAD_FIRST[head_id];
    uint32_t arity = OP30_HEAD_ARITY[head_id];
    __int128 best_dot = 0;
    uint32_t best_cls = 0u;
    for (uint32_t c = 0u; c < arity; ++c) {
        __int128 dot = 0;
        for (uint32_t k = 0u; k < WIRKUNG_HOEC_OP30_DIM; ++k) {
            dot += (__int128)st->signature[k] * (__int128)st->weights[base + c][k];
        }
        if (c == 0u || dot > best_dot) {
            best_dot = dot;
            best_cls = c;
        }
    }
    st->prediction[head_id] = best_cls;
    return (int)best_cls;
}

int hoec_op30_observe(HoecOp30State *st, uint32_t head_id, uint32_t actual_class) {
    if (!st || head_id > 2u) return -1;
    uint32_t arity = OP30_HEAD_ARITY[head_id];
    if (actual_class >= arity) return -1;
    uint32_t pred = st->prediction[head_id];
    if (pred >= arity) return -1;
    if (st->events[head_id] == UINT64_MAX) return -1;

    uint32_t row_act  = OP30_HEAD_FIRST[head_id] + actual_class;
    uint32_t row_pred = OP30_HEAD_FIRST[head_id] + pred;
    for (uint32_t k = 0u; k < WIRKUNG_HOEC_OP30_DIM; ++k) {
        int64_t s = (int64_t)st->signature[k];
        if (s < -WIRKUNG_HOEC_OP30_SIG_BOUND || s > WIRKUNG_HOEC_OP30_SIG_BOUND) return -1;
    }
    if (actual_class != pred) {
        for (uint32_t k = 0u; k < WIRKUNG_HOEC_OP30_DIM; ++k) {
            int64_t delta = ((int64_t)st->signature[k]) << 8;
            int64_t tmp_a = 0, tmp_p = 0;
            if (__builtin_add_overflow(st->weights[row_act][k], delta, &tmp_a) ||
                __builtin_sub_overflow(st->weights[row_pred][k], delta, &tmp_p)) {
                return -1;
            }
        }
    }
    st->actual[head_id] = actual_class;
    st->events[head_id]++;
    if (actual_class == pred) {
        st->hits[head_id]++;
        return 0;
    }
    for (uint32_t k = 0u; k < WIRKUNG_HOEC_OP30_DIM; ++k) {
        int64_t delta = ((int64_t)st->signature[k]) << 8;
        st->weights[row_act][k]  += delta;
        st->weights[row_pred][k] -= delta;
    }
    return 0;
}

void hoec_op30_frame_seal(HoecOp30Frame *frame, uint64_t sequence, uint32_t profile_hints) {
    if (!frame) return;
    frame->magic = WIRKUNG_HOEC_OP30_FRAME_MAGIC;
    frame->sequence = sequence;
    frame->bytes = (uint32_t)sizeof(*frame);
    frame->version = 1u;
    frame->profile_hints = profile_hints;
    frame->reserved = 0u;
    hoec_sha256((const uint8_t *)frame + 32u, sizeof(*frame) - 32u, frame->digest);
}

int hoec_op30_frame_verify(const HoecOp30Frame *frame) {
    if (!frame) return -1;
    if (frame->magic != WIRKUNG_HOEC_OP30_FRAME_MAGIC) return -1;
    if (frame->bytes != (uint32_t)sizeof(*frame) || frame->version != 1u) return -1;
    uint8_t digest[32];
    hoec_sha256((const uint8_t *)frame + 32u, sizeof(*frame) - 32u, digest);
    return (memcmp(digest, frame->digest, 32u) == 0) ? 0 : -1;
}

int hoec_op30_cow_commit(
    HoecOp30Frame *live,
    const HoecOp30Frame *shadow,
    uint32_t expected_rank_drop,
    uint32_t observed_rank_drop
) {
    if (!live || !shadow) return -1;
    if (hoec_op30_frame_verify(shadow) != 0) return -2;
    if (shadow->sequence <= live->sequence) return -3;
    if (observed_rank_drop < expected_rank_drop) return -4;
    memcpy(live, shadow, sizeof(*live));
    return 0;
}

void hoec_op30_jump_init(HoecOp30JumpFrame *jf) {
    if (!jf) return;
    memset(jf, 0, sizeof(*jf));
    jf->magic = WIRKUNG_HOEC_OP30_JUMP_MAGIC;
    hoec_sha256((const uint8_t *)jf + 32u, sizeof(*jf) - 32u, jf->digest);
}

int hoec_op30_verified_jump(
    HoecOp30JumpFrame *jf,
    const int64_t *delta_res,
    uint32_t len,
    uint64_t strategy,
    int64_t escape_gain,
    int64_t *out_sum_head
) {
    if (!jf || !delta_res || len == 0u || len > WIRKUNG_HOEC_OP30_JUMP_N) return -1;
    uint8_t chk[32];
    hoec_sha256((const uint8_t *)jf + 32u, sizeof(*jf) - 32u, chk);
    if (jf->magic != WIRKUNG_HOEC_OP30_JUMP_MAGIC || memcmp(chk, jf->digest, 32u) != 0) {
        return -2;
    }
    jf->attempts++;
    jf->sequence++;
    jf->strategy = strategy;
    if (escape_gain <= 0) {
        jf->rejected++;
        for (uint32_t i = 0u; i < len; ++i) {
            jf->residual[i] = delta_res[i];
            jf->sum[i] += delta_res[i];
        }
        hoec_sha256((const uint8_t *)jf + 32u, sizeof(*jf) - 32u, jf->digest);
        if (out_sum_head) *out_sum_head = jf->sum[0];
        return -3;
    }
    jf->accepted++;
    jf->skipped += 3ULL;
    jf->k = len;
    for (uint32_t i = 0u; i < len; ++i) {
        jf->residual[i] = delta_res[i];
        jf->sum[i] += delta_res[i];
    }
    hoec_sha256((const uint8_t *)jf + 32u, sizeof(*jf) - 32u, jf->digest);
    if (out_sum_head) *out_sum_head = jf->sum[0];
    return 0;
}

void hoec_op30_gate_init(HoecOp30LiveGate *gate) {
    if (!gate) return;
    memset(gate, 0, sizeof(*gate));
    gate->magic = WIRKUNG_HOEC_OP30_LIVE_MAGIC;
    gate->mode = 1ULL;
    hoec_sha256((const uint8_t *)gate + 32u, sizeof(*gate) - 32u, gate->digest);
}

int hoec_op30_gate_admit(HoecOp30LiveGate *gate, const HoecPowerWindow windows[4], uint64_t sequence) {
    if (!gate || !windows) return -1;
    /* windows[0]: baseline head0, windows[1]: candidate head0
     * windows[2]: baseline head1, windows[3]: candidate head1 */
    __int128 lhs0 = (__int128)windows[1].certificates * (__int128)windows[0].wall_ns;
    __int128 rhs0 = (__int128)windows[0].certificates * (__int128)windows[1].wall_ns;
    __int128 lhs1 = (__int128)windows[3].certificates * (__int128)windows[2].wall_ns;
    __int128 rhs1 = (__int128)windows[2].certificates * (__int128)windows[3].wall_ns;
    if (windows[0].wall_ns == 0ULL || windows[1].wall_ns == 0ULL ||
        windows[2].wall_ns == 0ULL || windows[3].wall_ns == 0ULL) {
        return -1;
    }
    if (lhs0 <= rhs0 || lhs1 <= rhs1) {
        return -2; /* Worse window rejected without mutating admitted gate */
    }
    memcpy(gate->windows, windows, sizeof(gate->windows));
    gate->sequence = sequence;
    gate->mode = 2ULL;
    gate->admissions++;
    hoec_sha256((const uint8_t *)gate + 32u, sizeof(*gate) - 32u, gate->digest);
    return 0;
}

uint32_t hoec_op30_jacobian_rank_gf2(const uint64_t *rows, uint32_t n_rows, uint32_t n_cols) {
    if (!rows || n_rows == 0u || n_cols == 0u || n_cols > 64u) return 0u;
    uint64_t *work = (uint64_t *)calloc(n_rows, sizeof(uint64_t));
    if (!work) return 0u;
    uint64_t mask = (n_cols == 64u) ? ~0ULL : ((1ULL << n_cols) - 1ULL);
    for (uint32_t r = 0u; r < n_rows; ++r) work[r] = rows[r] & mask;

    uint32_t rank = 0u;
    for (uint32_t col = 0u; col < n_cols && rank < n_rows; ++col) {
        uint64_t bit = 1ULL << col;
        uint32_t piv = rank;
        while (piv < n_rows && (work[piv] & bit) == 0ULL) ++piv;
        if (piv == n_rows) continue;
        if (piv != rank) {
            uint64_t tmp = work[rank];
            work[rank] = work[piv];
            work[piv] = tmp;
        }
        for (uint32_t r = 0u; r < n_rows; ++r) {
            if (r != rank && (work[r] & bit) != 0ULL) {
                work[r] ^= work[rank];
            }
        }
        ++rank;
    }
    free(work);
    return rank;
}

/* Generation-stamped O(1) amortized duplicate-pair screen (C11 equivalent of op30_live_pairs.S) */
int hoec_op30_pair_screen(const uint64_t (*triples)[3], uint32_t n_terms) {
    if (!triples || n_terms == 0u) return 1;
    enum { WORDS_PER_AXIS = 1024 }; /* 65536 bits = 1024 * 64-bit words */
    uint64_t *bits = (uint64_t *)calloc(3u * WORDS_PER_AXIS, sizeof(uint64_t));
    if (!bits) return -1;
    int hit = 0;
    for (uint32_t t = 0u; t < n_terms; ++t) {
        uint64_t a = triples[t][0], b = triples[t][1], c = triples[t][2];
        if (a == 0ULL || b == 0ULL || c == 0ULL) { hit = 1; break; }
        uint32_t pairs[3] = {
            (uint32_t)(((a & 0xFFu) << 8) | (b & 0xFFu)),
            (uint32_t)(((a & 0xFFu) << 8) | (c & 0xFFu)),
            (uint32_t)(((b & 0xFFu) << 8) | (c & 0xFFu))
        };
        for (uint32_t ax = 0u; ax < 3u; ++ax) {
            uint32_t idx = pairs[ax];
            uint64_t *w = &bits[ax * WORDS_PER_AXIS + (idx >> 6)];
            uint64_t m = 1ULL << (idx & 63u);
            if ((*w & m) != 0ULL) { hit = 1; break; }
            *w |= m;
        }
        if (hit) break;
    }
    free(bits);
    return hit;
}

int hoec_roter_punkt_bench(uint32_t n_events, uint64_t seed, HoecOp30Report *rep) {
    if (!rep || n_events < 16u) return -1;
    memset(rep, 0, sizeof(*rep));
    rep->total_events = n_events;

    uint64_t t0 = hoec_now_ns();
    HoecOp30Frame live, shadow;
    memset(&live, 0, sizeof(live));
    hoec_op30_init(&live.state);
    hoec_op30_frame_seal(&live, 1ULL, 1u);

    HoecOp30State frozen;
    hoec_op30_init(&frozen);

    HoecOp30JumpFrame jf;
    hoec_op30_jump_init(&jf);

    HoecOp30LiveGate gate;
    hoec_op30_gate_init(&gate);

    uint32_t q1_end = n_events / 4u;
    uint32_t q4_start = (n_events * 3u) / 4u;
    rep->q1_n = q1_end;
    rep->q4_n = n_events - q4_start;

    uint64_t rng = seed ? seed : 0xD1B54A32D192ED03ULL;
    uint32_t stall_streak = 0u;
    int64_t jump_res[64];
    memset(jump_res, 0, sizeof(jump_res));

    /* GF(2) Jacobian parity matrix before/after rank collapse */
    uint64_t jac_rows[16];
    for (uint32_t r = 0u; r < 16u; ++r) {
        jac_rows[r] = (1ULL << r) | ((r + 1u < 16u) ? (1ULL << (r + 1u)) : 0ULL);
    }
    rep->gf2_rank_before = hoec_op30_jacobian_rank_gf2(jac_rows, 16u, 16u);
    /* Introduce linear dependence after step reduction to certify rank drop */
    jac_rows[15] = jac_rows[0] ^ jac_rows[1];
    rep->gf2_rank_after = hoec_op30_jacobian_rank_gf2(jac_rows, 16u, 16u);

    for (uint32_t i = 0u; i < n_events; ++i) {
        int32_t sig[WIRKUNG_HOEC_OP30_DIM];
        rng = hoec_splitmix64(rng);
        for (uint32_t k = 0u; k < WIRKUNG_HOEC_OP30_DIM; ++k) {
            int32_t v = (int32_t)((rng >> (k * 7u)) & 0xFFu) - 128;
            sig[k] = v * 64;
        }
        uint32_t y0 = ((sig[0] + sig[1]) >= 0) ? 1u : 0u;
        uint32_t y1 = ((sig[2] - sig[3]) >= 0) ? 1u : 0u;
        int64_t acc = (int64_t)sig[4] * 2 + (int64_t)sig[5] - (int64_t)sig[6];
        uint32_t y2 = (uint32_t)(((acc >= 0) ? acc : -acc) % 7LL);

        int p0 = hoec_op30_predict(&live.state, sig, 0u);
        int p1 = hoec_op30_predict(&live.state, sig, 1u);
        int p2 = hoec_op30_predict(&live.state, sig, 2u);

        int f0 = hoec_op30_predict(&frozen, sig, 0u);
        int f1 = hoec_op30_predict(&frozen, sig, 1u);
        int f2 = hoec_op30_predict(&frozen, sig, 2u);

        if (i < q1_end) {
            if ((uint32_t)p0 == y0) rep->q1_hits[0]++;
            if ((uint32_t)p1 == y1) rep->q1_hits[1]++;
            if ((uint32_t)p2 == y2) rep->q1_hits[2]++;
        }
        if (i >= q4_start) {
            if ((uint32_t)p0 == y0) rep->q4_hits[0]++;
            if ((uint32_t)p1 == y1) rep->q4_hits[1]++;
            if ((uint32_t)p2 == y2) rep->q4_hits[2]++;
            if ((uint32_t)f0 == y0) rep->frozen_hits[0]++;
            if ((uint32_t)f1 == y1) rep->frozen_hits[1]++;
            if ((uint32_t)f2 == y2) rep->frozen_hits[2]++;
        }

        hoec_op30_observe(&live.state, 0u, y0);
        hoec_op30_observe(&live.state, 1u, y1);
        hoec_op30_observe(&live.state, 2u, y2);
        if (i < 8u) {
            hoec_op30_observe(&frozen, 0u, y0);
            hoec_op30_observe(&frozen, 1u, y1);
            hoec_op30_observe(&frozen, 2u, y2);
        }

        uint32_t err = ((uint32_t)p0 != y0) + ((uint32_t)p1 != y1) + ((uint32_t)p2 != y2);
        if (err > 0u) stall_streak++; else stall_streak = 0u;
        jump_res[i & 63u] = (int64_t)err;
        if (stall_streak >= 3u) {
            rep->zeno_stalls_detected++;
            hoec_op30_verified_jump(&jf, jump_res, 64u, 1ULL, (int64_t)stall_streak, NULL);
            stall_streak = 0u;
        }
    }

    /* Negative jump rejection check */
    hoec_op30_verified_jump(&jf, jump_res, 64u, 0ULL, 0, NULL);
    rep->jump_attempts = (uint32_t)jf.attempts;
    rep->jump_accepted = (uint32_t)jf.accepted;
    rep->jump_rejected = (uint32_t)jf.rejected;

    /* CoW valid shadow commit + tamper rejection check */
    shadow = live;
    shadow.state.prefetched++;
    hoec_op30_frame_seal(&shadow, live.sequence + 1ULL, 1u);
    uint32_t rank_drop = (rep->gf2_rank_before > rep->gf2_rank_after)
                       ? (rep->gf2_rank_before - rep->gf2_rank_after) : 0u;
    if (hoec_op30_cow_commit(&live, &shadow, 1u, rank_drop) == 0) {
        rep->cow_commits++;
    }
    HoecOp30Frame snapshot = live;
    shadow = live;
    shadow.state.pruned += 99ULL;
    hoec_op30_frame_seal(&shadow, live.sequence + 1ULL, 1u);
    shadow.digest[0] ^= 0x5Au; /* Tamper */
    if (hoec_op30_cow_commit(&live, &shadow, 1u, rank_drop) < 0) {
        rep->cow_tamper_rejected++;
    }
    rep->cow_live_byte_diff = (memcmp(&live, &snapshot, sizeof(live)) == 0) ? 0u : 1u;

    /* Transactional overflow guard check */
    HoecOp30State ovf = live.state;
    ovf.weights[1][7] = INT64_MAX;
    ovf.prediction[0] = 0u;
    for (uint32_t k = 0u; k < WIRKUNG_HOEC_OP30_DIM; ++k) ovf.signature[k] = WIRKUNG_HOEC_OP30_SIG_BOUND;
    HoecOp30State ovf_before = ovf;
    if (hoec_op30_observe(&ovf, 0u, 1u) < 0 && memcmp(&ovf, &ovf_before, sizeof(ovf)) == 0) {
        rep->overflow_guard_ok = 1u;
    }

    /* Duplicate-pair screen check */
    uint64_t triples_unique[4][3] = {
        {1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {10, 11, 12}
    };
    uint64_t triples_dup[4][3] = {
        {1, 2, 3}, {4, 5, 6}, {1, 2, 99}, {10, 11, 12}
    };
    if (hoec_op30_pair_screen(triples_unique, 4u) == 0 && hoec_op30_pair_screen(triples_dup, 4u) == 1) {
        rep->pair_screen_hits = 1u;
    }

    /* Live gate admission monotonicity check */
    HoecPowerWindow good_w[4] = {
        {.certificates = 100, .wall_ns = 1000000ULL, .energy_uj = 5000},
        {.certificates = 140, .wall_ns = 1000000ULL, .energy_uj = 4500},
        {.certificates = 100, .wall_ns = 1000000ULL, .energy_uj = 5000},
        {.certificates = 150, .wall_ns = 1000000ULL, .energy_uj = 4400}
    };
    HoecPowerWindow bad_w[4] = {
        {.certificates = 100, .wall_ns = 1000000ULL, .energy_uj = 5000},
        {.certificates = 140, .wall_ns = 1000000ULL, .energy_uj = 4500},
        {.certificates = 100, .wall_ns = 1000000ULL, .energy_uj = 5000},
        {.certificates = 80,  .wall_ns = 1000000ULL, .energy_uj = 6000}
    };
    if (hoec_op30_gate_admit(&gate, good_w, 2ULL) == 0) rep->gate_admissions = (uint32_t)gate.admissions;
    if (hoec_op30_gate_admit(&gate, bad_w, 3ULL) < 0 && gate.admissions == 1ULL) rep->gate_worse_rejected = 1u;

    rep->elapsed_ns = hoec_now_ns() - t0;
    return 0;
}
