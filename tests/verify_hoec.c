/*
 * verify_hoec.c — Exhaustive Zero-FP Verification Suite for hoec
 * Owner & Author: David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 */
#include "hoec.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void build_usage105_corpus(const uint8_t **ptrs, size_t *lens, char (*buf)[96], size_t n) {
    static const char *stems[8] = {
        "hoec::ntt64->su_lens",
        "mobius::q24->e8_cone",
        "op30::cow->h1_jump",
        "roter::punkt__zeno_escape",
        "morph::s1->s2__route",
        "morph::s2->s3__shadow",
        "morph::s1<->s3__jacobian",
        "axiom::rank__e8_parity"
    };
    for (size_t i = 0u; i < n; ++i) {
        snprintf(buf[i], 96u, "%s::k%03zu->su_%02zu__e8_%02zu",
                 stems[i & 7u], i, (i * 7u) & 31u, (i * 13u) & 63u);
        if ((i % 19u) == 0u) {
            size_t len = strlen(buf[i]);
            buf[i][len] = '\n';
            buf[i][len + 1u] = (char)0x84u;
            buf[i][len + 2u] = '\0';
        }
        ptrs[i] = (const uint8_t *)buf[i];
        lens[i] = strlen(buf[i]);
    }
}

int main(void) {
    printf("=== hoec Zero-FP Verification Suite ===\n");

    /* 0. Exact C11 Struct Sizes */
    printf("[STRUCTS] sizeof(HoecNtt64Field)=%zu B | sizeof(HoecCosetPlan)=%zu B\n",
           sizeof(HoecNtt64Field), sizeof(HoecCosetPlan));
    printf("[STRUCTS] sizeof(HoecUsageCone)=%zu B | sizeof(HoecUsage105Model)=%zu B | sizeof(HoecMobiusBank)=%zu B\n",
           sizeof(HoecUsageCone), sizeof(HoecUsage105Model), sizeof(HoecMobiusBank));
    printf("[STRUCTS] sizeof(HoecOp30State)=%zu B | sizeof(HoecOp30Frame)=%zu B | sizeof(HoecOp30LiveGate)=%zu B | sizeof(HoecOp30JumpFrame)=%zu B\n",
           sizeof(HoecOp30State), sizeof(HoecOp30Frame), sizeof(HoecOp30LiveGate), sizeof(HoecOp30JumpFrame));

    assert(sizeof(HoecNtt64Field) == 17408u);
    assert(sizeof(HoecCosetPlan) == 1028u);
    assert(sizeof(HoecUsageCone) == 16u);
    assert(sizeof(HoecUsage105Model) == 67216u);
    assert(sizeof(HoecMobiusBank) == 784u);
    assert(sizeof(HoecOp30State) == 824u);
    assert(sizeof(HoecOp30Frame) == 896u);
    assert(sizeof(HoecPowerWindow) == 64u);
    assert(sizeof(HoecOp30LiveGate) == 384u);
    assert(sizeof(HoecOp30JumpFrame) == 11840u);

    /* 1. Species S1: HOEC2_NTT64 (512/512 0-ULP trials) */
    HoecNtt64Report s1_rep;
    assert(hoec_ntt64_bench(512u, 0x202612140101ULL, &s1_rep) == 0);
    assert(s1_rep.n_exact_conv == 512u);
    assert(s1_rep.n_exact_deconv == 512u);
    assert(s1_rep.n_exact_2d == 512u);
    assert(s1_rep.n_exact_coset == 512u);
    assert(s1_rep.max_ulp_err == 0u);
    assert(s1_rep.sim_fp24_nonzero_drift_trials > 0u);
    printf("[PASS S1] HOEC2_NTT64: trials=%u conv=%u/512 deconv=%u/512 ntt2d=%u/512 coset=%u/512 max_ulp=%u | sim_fp24_drift=%u (%u/512 nonzero) | %llu ns\n",
           s1_rep.n_trials, s1_rep.n_exact_conv, s1_rep.n_exact_deconv,
           s1_rep.n_exact_2d, s1_rep.n_exact_coset, s1_rep.max_ulp_err,
           s1_rep.sim_fp24_max_drift, s1_rep.sim_fp24_nonzero_drift_trials,
           (unsigned long long)s1_rep.elapsed_ns);

    /* 2. Species S2: MobiusUsage105 */
    enum { N_KEYS = 256 };
    char (*kbuf)[96] = (char (*)[96])calloc(N_KEYS, 96u);
    const uint8_t *kptrs[N_KEYS];
    size_t klens[N_KEYS];
    assert(kbuf != NULL);
    build_usage105_corpus(kptrs, klens, kbuf, N_KEYS);

    HoecUsage105Report s2_rep;
    assert(hoec_mobius_usage105_bench(kptrs, klens, N_KEYS, &s2_rep) == 0);
    assert(s2_rep.mismatches == 0u);
    assert(s2_rep.polarity_violations == 0u);
    assert(s2_rep.max_abs_u_q24 < (uint32_t)WIRKUNG_HOEC_Q24_ONE);
    assert(s2_rep.crowd_clamps > 0u);
    printf("[PASS S2] MobiusUsage105: keys=%u distinct=%u table=%u B bitstream=%u B (%u bits) atoms=%u mismatches=%u | max_abs_u=%u crowd_clamps=%u pol_viol=%u | %llu ns\n",
           s2_rep.keys, s2_rep.distinct_atoms, s2_rep.codec_table_bytes,
           s2_rep.bitstream_bytes, s2_rep.bitstream_bits, s2_rep.total_atoms_emitted,
           s2_rep.mismatches, s2_rep.max_abs_u_q24, s2_rep.crowd_clamps,
           s2_rep.polarity_violations, (unsigned long long)s2_rep.elapsed_ns);
    free(kbuf);

    /* 3. Species S3: RoterPunkt_OP30 */
    HoecOp30Report s3_rep;
    assert(hoec_roter_punkt_bench(256u, 0x202612140303ULL, &s3_rep) == 0);
    uint32_t q1_sum = s3_rep.q1_hits[0] + s3_rep.q1_hits[1] + s3_rep.q1_hits[2];
    uint32_t q4_sum = s3_rep.q4_hits[0] + s3_rep.q4_hits[1] + s3_rep.q4_hits[2];
    uint32_t fr_sum = s3_rep.frozen_hits[0] + s3_rep.frozen_hits[1] + s3_rep.frozen_hits[2];
    assert(q4_sum > q1_sum);
    assert(q4_sum > fr_sum);
    assert(s3_rep.zeno_stalls_detected > 0u);
    assert(s3_rep.jump_accepted > 0u && s3_rep.jump_rejected > 0u);
    assert(s3_rep.cow_commits == 1u && s3_rep.cow_tamper_rejected == 1u && s3_rep.cow_live_byte_diff == 0u);
    assert(s3_rep.gf2_rank_before == 16u && s3_rep.gf2_rank_after == 15u);
    assert(s3_rep.pair_screen_hits == 1u && s3_rep.overflow_guard_ok == 1u);
    assert(s3_rep.gate_admissions == 1u && s3_rep.gate_worse_rejected == 1u);
    printf("[PASS S3] RoterPunkt_OP30: events=%u q1=%u/%u q4=%u/%u frozen=%u/%u | zeno_stalls=%u jumps=%u/%u(rej=%u) | rank=%u->%u cow=%u tamper_rej=%u live_diff=%u ovf_guard=%u gate=%u/rej=%u | %llu ns\n",
           s3_rep.total_events, q1_sum, s3_rep.q1_n * 3u, q4_sum, s3_rep.q4_n * 3u,
           fr_sum, s3_rep.q4_n * 3u, s3_rep.zeno_stalls_detected,
           s3_rep.jump_accepted, s3_rep.jump_attempts, s3_rep.jump_rejected,
           s3_rep.gf2_rank_before, s3_rep.gf2_rank_after,
           s3_rep.cow_commits, s3_rep.cow_tamper_rejected, s3_rep.cow_live_byte_diff,
           s3_rep.overflow_guard_ok, s3_rep.gate_admissions, s3_rep.gate_worse_rejected,
           (unsigned long long)s3_rep.elapsed_ns);

    /* 4. Morphisms Phi_{1->2}, Phi_{2->3}, Phi_{1<->3} */
    HoecMobiusBank *mbank = (HoecMobiusBank *)calloc(1u, sizeof(HoecMobiusBank));
    HoecUsage105Model *umodel = (HoecUsage105Model *)calloc(1u, sizeof(HoecUsage105Model));
    HoecNtt64Field *nfield = (HoecNtt64Field *)calloc(1u, sizeof(HoecNtt64Field));
    HoecOp30Frame *op_live = (HoecOp30Frame *)calloc(1u, sizeof(HoecOp30Frame));
    HoecOp30JumpFrame *op_jump = (HoecOp30JumpFrame *)calloc(1u, sizeof(HoecOp30JumpFrame));
    assert(mbank && umodel && nfield && op_live && op_jump);

    HoecMorph12Report m12;
    assert(hoec_morph_s1_to_s2(64u, 0x11223344ULL, mbank, umodel, &m12) == 0);
    assert(m12.ntt_max_err == 0u && m12.usage105_mismatches == 0u && m12.polarity_violations == 0u);
    printf("[PASS MORPH 1->2] lenses=%u ntt_err=%u usage105_mismatches=%u encoded=%u B pol_viol=%u mean_u_q24=%lld | %llu ns\n",
           m12.n_lenses, m12.ntt_max_err, m12.usage105_mismatches, m12.encoded_bytes,
           m12.polarity_violations, (long long)m12.mean_route_u_q24, (unsigned long long)m12.elapsed_ns);

    HoecMorph23Report m23;
    assert(hoec_morph_s2_to_s3(mbank, umodel, 128u, 0x55667788ULL, op_live, op_jump, &m23) == 0);
    assert(m23.polarity_violations == 0u && m23.zeno_escapes > 0u && m23.cow_commits > 0u &&
           m23.tamper_rejected == 1u && m23.live_byte_diff == 0u);
    printf("[PASS MORPH 2->3] steps=%u zeno_escapes=%u cow_commits=%u tamper_rej=%u live_diff=%u pol_viol=%u rank=%u->%u | %llu ns\n",
           m23.steps, m23.zeno_escapes, m23.cow_commits, m23.tamper_rejected,
           m23.live_byte_diff, m23.polarity_violations, m23.rank_before, m23.rank_after,
           (unsigned long long)m23.elapsed_ns);

    HoecMorph13Report m13;
    assert(hoec_morph_s1_bi_s3(64u, 0x99AABBCCULL, nfield, op_live, op_jump, &m13) == 0);
    assert(m13.ntt_forward_err == 0u && m13.ntt_roundtrip_err == 0u &&
           m13.cow_replay_diff == 0u && m13.parity_ok == 1u);
    printf("[PASS MORPH 1<->3] steps=%u ntt_fwd_err=%u ntt_rt_err=%u rank=%u->%u cow=%u replay_diff=%u parity=%u | %llu ns\n",
           m13.steps, m13.ntt_forward_err, m13.ntt_roundtrip_err,
           m13.rank_before, m13.rank_after, m13.cow_commits,
           m13.cow_replay_diff, m13.parity_ok, (unsigned long long)m13.elapsed_ns);

    free(mbank);
    free(umodel);
    free(nfield);
    free(op_live);
    free(op_jump);

    printf("=== ALL HOEC TESTS PASSED ===\n");
    return 0;
}
