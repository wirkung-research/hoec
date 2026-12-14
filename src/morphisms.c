/*
 * morphisms.c — Explicit Transformation Morphisms Uniting Species S1, S2, S3
 *   Phi_{1->2}: HOEC2_NTT64 Spectral Syndromes -> Usage-105 & Q24 Mobius Routing
 *   Phi_{2->3}: MobiusUsage105 Polarity -> Roter-Punkt 8D Signatures & OP30 CoW Jumps
 *   Phi_{1<->3}: Bi-directional Coupling between 64x64 NTT Lenses & OP30 Jacobian/Jump CoW
 *
 * Owner & Author: David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 */
#include "hoec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void format_spectral_key(const uint32_t bins16[16], const int32_t sig8[8], uint32_t idx,
                                char *out, size_t cap) {
    snprintf(out, cap, "spec::%02u->su_%04x__e8_%04x__h1_%02x",
             idx & 63u,
             (unsigned)(bins16[idx & 15u] & 0xFFFFu),
             (unsigned)((uint32_t)sig8[idx & 7u] & 0xFFFFu),
             (unsigned)(bins16[(idx + 3u) & 15u] & 0xFFu));
}

int hoec_morph_s1_to_s2(
    uint32_t n_lenses,
    uint64_t seed,
    HoecMobiusBank *out_bank,
    HoecUsage105Model *out_model,
    HoecMorph12Report *rep
) {
    if (!out_bank || !out_model || !rep || n_lenses == 0u || n_lenses > 256u) return -1;
    memset(rep, 0, sizeof(*rep));
    rep->n_lenses = n_lenses;
    uint64_t t0 = hoec_now_ns();

    uint32_t *field = (uint32_t *)calloc(WIRKUNG_HOEC_NTT_N2, sizeof(uint32_t));
    char (*key_buf)[64] = (char (*)[64])calloc(n_lenses, 64u);
    const uint8_t **key_ptrs = (const uint8_t **)calloc(n_lenses, sizeof(uint8_t *));
    size_t *key_lens = (size_t *)calloc(n_lenses, sizeof(size_t));
    uint8_t *enc_buf = (uint8_t *)calloc(n_lenses * 128u + 64u, 1u);
    if (!field || !key_buf || !key_ptrs || !key_lens || !enc_buf) {
        free(field); free(key_buf); free(key_ptrs); free(key_lens); free(enc_buf);
        return -1;
    }

    hoec_mobius_bank_init(out_bank);
    uint64_t rng = seed ? seed : 0x123456789ABCDEF0ULL;
    int32_t sig8_all[256][8];

    for (uint32_t i = 0u; i < n_lenses; ++i) {
        uint32_t data[WIRKUNG_HOEC_NTT_N];
        uint32_t op[WIRKUNG_HOEC_NTT_N];
        uint32_t conv[WIRKUNG_HOEC_NTT_N];
        for (uint32_t k = 0u; k < WIRKUNG_HOEC_NTT_N; ++k) {
            rng = hoec_splitmix64(rng);
            data[k] = (uint32_t)(rng % WIRKUNG_HOEC_NTT_MOD);
            rng = hoec_splitmix64(rng);
            op[k] = (uint32_t)(rng % WIRKUNG_HOEC_NTT_MOD);
        }
        uint32_t err = 0u;
        hoec_ntt64_apply_lens(data, op, field, conv, &err);
        if (err > rep->ntt_max_err) rep->ntt_max_err = err;
        uint32_t bins16[16];
        hoec_ntt64_syndrome(field, sig8_all[i], bins16);
        format_spectral_key(bins16, sig8_all[i], i, key_buf[i], 64u);
        key_ptrs[i] = (const uint8_t *)key_buf[i];
        key_lens[i] = strlen(key_buf[i]);
    }

    uint32_t distinct = 0u;
    hoec_usage105_train(out_model, key_ptrs, key_lens, n_lenses, &distinct);
    size_t enc_bytes = 0u, enc_bits = 0u, enc_atoms = 0u;
    hoec_usage105_encode(out_model, key_ptrs, key_lens, n_lenses,
                         enc_buf, n_lenses * 128u + 64u, &enc_bytes, &enc_bits, &enc_atoms);
    rep->encoded_bytes = (uint32_t)enc_bytes;
    hoec_usage105_decode_verify(out_model, enc_buf, enc_bits, key_ptrs, key_lens,
                                n_lenses, &rep->usage105_mismatches);

    for (uint32_t i = 0u; i < n_lenses; ++i) {
        int64_t u_q24 = 0;
        hoec_usage105_route_key(out_model, key_ptrs[i], key_lens[i], out_bank, i & 15u,
                                &u_q24, NULL, NULL);
        int64_t sy_q24 = ((int64_t)sig8_all[i][0] * WIRKUNG_HOEC_Q24_ONE) / (65536LL * 4LL);
        hoec_mobius_organ_update(out_bank, i & 63u, sy_q24, 990LL);
    }

    int64_t sum_u = 0;
    for (uint32_t r = 0u; r < 16u; ++r) {
        int64_t u = out_bank->route_u_q24[r];
        int64_t au = (u >= 0) ? u : -u;
        if (au >= WIRKUNG_HOEC_Q24_ONE) rep->polarity_violations++;
        sum_u += u;
    }
    rep->mean_route_u_q24 = sum_u / 16LL;
    rep->elapsed_ns = hoec_now_ns() - t0;

    free(field); free(key_buf); free(key_ptrs); free(key_lens); free(enc_buf);
    return 0;
}

int hoec_morph_s2_to_s3(
    const HoecMobiusBank *bank,
    const HoecUsage105Model *model,
    uint32_t steps,
    uint64_t seed,
    HoecOp30Frame *out_live,
    HoecOp30JumpFrame *out_jump,
    HoecMorph23Report *rep
) {
    if (!bank || !model || !out_live || !out_jump || !rep || steps == 0u) return -1;
    memset(rep, 0, sizeof(*rep));
    rep->steps = steps;
    uint64_t t0 = hoec_now_ns();

    memset(out_live, 0, sizeof(*out_live));
    hoec_op30_init(&out_live->state);
    hoec_op30_frame_seal(out_live, 1ULL, 1u);
    hoec_op30_jump_init(out_jump);

    uint64_t rng = seed ? seed : 0xCAFEBABE13572468ULL;
    uint64_t jac[16];
    for (uint32_t r = 0u; r < 16u; ++r) {
        jac[r] = (1ULL << r) | ((r + 2u < 16u) ? (1ULL << (r + 2u)) : 0ULL);
    }
    rep->rank_before = hoec_op30_jacobian_rank_gf2(jac, 16u, 16u);
    jac[14] = jac[0] ^ jac[2];
    jac[15] = jac[1] ^ jac[3];
    rep->rank_after = hoec_op30_jacobian_rank_gf2(jac, 16u, 16u);
    uint32_t rank_drop = (rep->rank_before > rep->rank_after)
                       ? (rep->rank_before - rep->rank_after) : 0u;

    HoecMobiusBank local_bank = *bank;
    uint32_t stall_streak = 0u;
    int64_t jump_res[64];
    memset(jump_res, 0, sizeof(jump_res));

    for (uint32_t s = 0u; s < steps; ++s) {
        int32_t sig[WIRKUNG_HOEC_OP30_DIM];
        for (uint32_t k = 0u; k < WIRKUNG_HOEC_OP30_DIM; ++k) {
            int64_t u = local_bank.route_u_q24[(s + k) & 15u];
            int64_t v = local_bank.organ_u_q24[(s * 3u + k) & 63u];
            int64_t mob = hoec_moebius_add_q24(u, v);
            if (mob >= WIRKUNG_HOEC_Q24_ONE || mob <= -WIRKUNG_HOEC_Q24_ONE) {
                rep->polarity_violations++;
            }
            rng = hoec_splitmix64(rng);
            int32_t mix = (int32_t)((mob >> 10) + ((int64_t)(rng & 1023ULL) - 512LL));
            if (mix >  WIRKUNG_HOEC_OP30_SIG_BOUND) mix =  WIRKUNG_HOEC_OP30_SIG_BOUND;
            if (mix < -WIRKUNG_HOEC_OP30_SIG_BOUND) mix = -WIRKUNG_HOEC_OP30_SIG_BOUND;
            sig[k] = mix;
        }
        uint32_t y0 = (sig[0] >= 0) ? 1u : 0u;
        uint32_t y1 = (sig[1] + sig[2] >= 0) ? 1u : 0u;
        uint32_t y2 = (uint32_t)(((sig[3] < 0) ? -sig[3] : sig[3]) % 7);

        int p0 = hoec_op30_predict(&out_live->state, sig, 0u);
        int p1 = hoec_op30_predict(&out_live->state, sig, 1u);
        int p2 = hoec_op30_predict(&out_live->state, sig, 2u);

        hoec_op30_observe(&out_live->state, 0u, y0);
        hoec_op30_observe(&out_live->state, 1u, y1);
        hoec_op30_observe(&out_live->state, 2u, y2);

        uint32_t err = ((uint32_t)p0 != y0) + ((uint32_t)p1 != y1) + ((uint32_t)p2 != y2);
        jump_res[s & 63u] = (int64_t)err;
        if (err > 0u) stall_streak++; else stall_streak = 0u;
        if (stall_streak >= 3u) {
            if (hoec_op30_verified_jump(out_jump, jump_res, 64u, 1ULL, (int64_t)stall_streak, NULL) == 0) {
                rep->zeno_escapes++;
                HoecOp30Frame shadow = *out_live;
                shadow.state.prefetched++;
                hoec_op30_frame_seal(&shadow, out_live->sequence + 1ULL, 1u);
                if (hoec_op30_cow_commit(out_live, &shadow, 1u, rank_drop) == 0) {
                    rep->cow_commits++;
                }
            }
            stall_streak = 0u;
        }
    }

    HoecOp30Frame snap = *out_live;
    HoecOp30Frame bad = *out_live;
    bad.state.pruned += 77ULL;
    hoec_op30_frame_seal(&bad, out_live->sequence + 1ULL, 1u);
    bad.digest[3] ^= 0x11u;
    if (hoec_op30_cow_commit(out_live, &bad, 1u, rank_drop) < 0) {
        rep->tamper_rejected++;
    }
    rep->live_byte_diff = (memcmp(out_live, &snap, sizeof(snap)) == 0) ? 0u : 1u;
    rep->elapsed_ns = hoec_now_ns() - t0;
    return 0;
}

int hoec_morph_s1_bi_s3(
    uint32_t steps,
    uint64_t seed,
    HoecNtt64Field *out_field,
    HoecOp30Frame *out_live,
    HoecOp30JumpFrame *out_jump,
    HoecMorph13Report *rep
) {
    if (!out_field || !out_live || !out_jump || !rep || steps == 0u) return -1;
    memset(rep, 0, sizeof(*rep));
    rep->steps = steps;
    uint64_t t0 = hoec_now_ns();

    memset(out_field, 0, sizeof(*out_field));
    memset(out_live, 0, sizeof(*out_live));
    hoec_op30_init(&out_live->state);
    hoec_op30_frame_seal(out_live, 1ULL, 1u);
    hoec_op30_jump_init(out_jump);

    uint64_t rng = seed ? seed : 0x89ABCDEF01234567ULL;
    for (uint32_t k = 0u; k < WIRKUNG_HOEC_NTT_N; ++k) {
        rng = hoec_splitmix64(rng);
        out_field->data[k] = (uint32_t)(rng % WIRKUNG_HOEC_NTT_MOD);
        rng = hoec_splitmix64(rng);
        out_field->op[k] = (uint32_t)((rng % (WIRKUNG_HOEC_NTT_MOD - 1u)) + 1u);
    }
    /* Ensure invertible operator in F_p NTT space */
    uint32_t o_hat[WIRKUNG_HOEC_NTT_N];
    for (uint32_t a = 0u; a < 8u; ++a) {
        memcpy(o_hat, out_field->op, sizeof(o_hat));
        hoec_ntt64_1d(o_hat, 0);
        int zero = 0;
        for (uint32_t k = 0u; k < WIRKUNG_HOEC_NTT_N; ++k) if (o_hat[k] == 0u) { zero = 1; break; }
        if (!zero) break;
        out_field->op[0] = (out_field->op[0] + 1u) % WIRKUNG_HOEC_NTT_MOD;
    }

    uint32_t fwd_err = 0u;
    hoec_ntt64_apply_lens(out_field->data, out_field->op,
                          (uint32_t *)out_field->field, out_field->conv, &fwd_err);
    rep->ntt_forward_err = fwd_err;

    /* Forward S1 -> S3: Project 64x64 spectral syndrome into OP30 + Jacobian rows */
    int32_t sig8[8];
    uint32_t bins16[16];
    hoec_ntt64_syndrome((const uint32_t *)out_field->field, sig8, bins16);

    uint64_t jac[16];
    for (uint32_t r = 0u; r < 16u; ++r) {
        jac[r] = (((uint64_t)(bins16[r] & 0xFFFFu)) << 16) | (1ULL << r);
    }
    rep->rank_before = hoec_op30_jacobian_rank_gf2(jac, 16u, 32u);
    jac[15] = jac[0] ^ jac[1];
    rep->rank_after = hoec_op30_jacobian_rank_gf2(jac, 16u, 32u);
    uint32_t rank_drop = (rep->rank_before > rep->rank_after)
                       ? (rep->rank_before - rep->rank_after) : 0u;

    int64_t jump_res[64];
    for (uint32_t s = 0u; s < steps; ++s) {
        int32_t step_sig[8];
        for (uint32_t k = 0u; k < 8u; ++k) {
            int64_t val = (int64_t)sig8[k] + (int64_t)((s * 131u + k * 17u) & 255u) - 128LL;
            if (val >  WIRKUNG_HOEC_OP30_SIG_BOUND) val =  WIRKUNG_HOEC_OP30_SIG_BOUND;
            if (val < -WIRKUNG_HOEC_OP30_SIG_BOUND) val = -WIRKUNG_HOEC_OP30_SIG_BOUND;
            step_sig[k] = (int32_t)val;
        }
        uint32_t y0 = (step_sig[0] >= 0) ? 1u : 0u;
        uint32_t y1 = (step_sig[2] >= 0) ? 1u : 0u;
        uint32_t y2 = (uint32_t)(((step_sig[4] < 0) ? -step_sig[4] : step_sig[4]) % 7);
        hoec_op30_predict(&out_live->state, step_sig, 0u);
        hoec_op30_predict(&out_live->state, step_sig, 1u);
        hoec_op30_predict(&out_live->state, step_sig, 2u);
        hoec_op30_observe(&out_live->state, 0u, y0);
        hoec_op30_observe(&out_live->state, 1u, y1);
        hoec_op30_observe(&out_live->state, 2u, y2);
    }

    for (uint32_t k = 0u; k < 64u; ++k) {
        jump_res[k] = (int64_t)out_field->conv[k];
    }
    if (hoec_op30_verified_jump(out_jump, jump_res, 64u, 1ULL, 1LL, NULL) == 0) {
        HoecOp30Frame shadow = *out_live;
        shadow.state.prefetched++;
        hoec_op30_frame_seal(&shadow, out_live->sequence + 1ULL, 1u);
        if (hoec_op30_cow_commit(out_live, &shadow, 1u, rank_drop) == 0) {
            rep->cow_commits++;
        }
    }

    /* Replay CoW check */
    HoecOp30Frame shadow_copy = *out_live;
    hoec_op30_frame_seal(&shadow_copy, out_live->sequence + 1ULL, 1u);
    HoecOp30Frame live_a = *out_live;
    HoecOp30Frame live_b = *out_live;
    hoec_op30_cow_commit(&live_a, &shadow_copy, 1u, rank_drop);
    hoec_op30_cow_commit(&live_b, &shadow_copy, 1u, rank_drop);
    rep->cow_replay_diff = (memcmp(&live_a, &live_b, sizeof(live_a)) == 0) ? 0u : 1u;

    /* Backward S3 -> S1: Lift committed OP30 jump residual back into F_p NTT deconvolution */
    uint32_t lifted_conv[WIRKUNG_HOEC_NTT_N];
    for (uint32_t k = 0u; k < WIRKUNG_HOEC_NTT_N; ++k) {
        int64_t v = out_jump->residual[k] % (int64_t)WIRKUNG_HOEC_NTT_MOD;
        if (v < 0) v += (int64_t)WIRKUNG_HOEC_NTT_MOD;
        lifted_conv[k] = (uint32_t)v;
    }
    uint32_t zero_bins = 0u;
    hoec_ntt64_deconvolve_lens(lifted_conv, out_field->op, out_field->deconv, &zero_bins);
    uint32_t rt_err = 0u;
    for (uint32_t k = 0u; k < WIRKUNG_HOEC_NTT_N; ++k) {
        uint32_t d = (out_field->deconv[k] >= out_field->data[k])
                   ? (out_field->deconv[k] - out_field->data[k])
                   : (out_field->data[k] - out_field->deconv[k]);
        if (d > rt_err) rt_err = d;
    }
    rep->ntt_roundtrip_err = rt_err;
    rep->parity_ok = (fwd_err == 0u && rt_err == 0u && zero_bins == 0u && rep->cow_replay_diff == 0u) ? 1u : 0u;
    rep->elapsed_ns = hoec_now_ns() - t0;
    return 0;
}
