/*
 * hoec.h — Sovereign Clean-Room C11 Zero-FP HOEC Engine
 *   Species S1: HOEC2_NTT64 (64x64 Prime-Field 2D NTT over F_998244353 + Coset Butterfly)
 *   Species S2: MobiusUsage105 (Rational Q24 Mobius Attention + Usage-105 Structural Router)
 *   Species S3: RoterPunkt_OP30 (Anti-Zeno Phase-Jump + OP30 CoW Shadow-vs-Live + GF(2) Rank Oracle)
 *   Morphisms:  Phi_{1->2}, Phi_{2->3}, Phi_{1<->3}
 *
 * Owner & Author: David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 */
#ifndef WIRKUNG_HOEC_H
#define WIRKUNG_HOEC_H

#include "hoec_abi.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Species S1: HOEC2_NTT64 (Prime-Field 64x64 2D NTT & Multi-Lens Deconv)
 * ============================================================================ */
typedef struct {
    uint32_t data[WIRKUNG_HOEC_NTT_N];
    uint32_t op[WIRKUNG_HOEC_NTT_N];
    uint32_t field[WIRKUNG_HOEC_NTT_N][WIRKUNG_HOEC_NTT_N];
    uint32_t conv[WIRKUNG_HOEC_NTT_N];
    uint32_t deconv[WIRKUNG_HOEC_NTT_N];
} HoecNtt64Field;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecNtt64Field) == 17408u, "HoecNtt64Field exact layout");

typedef struct {
    uint32_t width;
    uint8_t  rows[256];
    uint8_t  cols[256];
    int8_t   in_sign[256];
    int8_t   out_sign[256];
} HoecCosetPlan;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecCosetPlan) == 1028u, "HoecCosetPlan exact layout");

typedef struct {
    uint32_t n_trials;
    uint32_t n_exact_conv;
    uint32_t n_exact_deconv;
    uint32_t n_exact_2d;
    uint32_t n_exact_coset;
    uint32_t max_ulp_err;
    uint32_t sim_fp24_max_drift;
    uint32_t sim_fp24_nonzero_drift_trials;
    uint64_t elapsed_ns;
} HoecNtt64Report;

uint32_t hoec_ntt_modpow(uint32_t base, uint32_t exp);
void     hoec_ntt64_1d(uint32_t a[WIRKUNG_HOEC_NTT_N], int invert);
void     hoec_ntt64_2d(uint32_t grid[WIRKUNG_HOEC_NTT_N][WIRKUNG_HOEC_NTT_N], int invert);
int      hoec_ntt64_apply_lens(const uint32_t data[WIRKUNG_HOEC_NTT_N],
                               const uint32_t op[WIRKUNG_HOEC_NTT_N],
                               uint32_t *out_field,
                               uint32_t out_conv[WIRKUNG_HOEC_NTT_N],
                               uint32_t *out_max_err);
int      hoec_ntt64_deconvolve_lens(const uint32_t conv[WIRKUNG_HOEC_NTT_N],
                                    const uint32_t op[WIRKUNG_HOEC_NTT_N],
                                    uint32_t out_recovered[WIRKUNG_HOEC_NTT_N],
                                    uint32_t *out_zero_bins);
void     hoec_ntt64_syndrome(const uint32_t *field,
                             int32_t out_sig8[WIRKUNG_HOEC_OP30_DIM],
                             uint32_t out_bins16[16]);

int      hoec_coset_plan_init(HoecCosetPlan *plan, uint32_t width, uint64_t seed);
void     hoec_coset_forward(const HoecCosetPlan *plan, const int32_t x[256], int64_t y[256]);
void     hoec_coset_backward(const HoecCosetPlan *plan, const int64_t y[256], int32_t x[256]);
int      hoec_ntt64_bench(uint32_t n_trials, uint64_t seed, HoecNtt64Report *rep);

/* ============================================================================
 * Species S2: MobiusUsage105 (Rational Q24 Mobius Attention + Usage-105)
 * ============================================================================ */
typedef struct {
    uint8_t atom[WIRKUNG_HOEC_USAGE105_K];
    uint8_t len;
} HoecUsageCone;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecUsageCone) == 16u, "HoecUsageCone is 16 B");

typedef struct {
    HoecUsageCone first[WIRKUNG_HOEC_USAGE105_ALPHA];
    HoecUsageCone second[WIRKUNG_HOEC_USAGE105_ORDER2];
} HoecUsage105Model;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecUsage105Model) == 67216u, "HoecUsage105Model exact layout");

typedef struct {
    int64_t  route_u_q24[16];
    int64_t  organ_u_q24[64];
    uint64_t route_hits[16];
    uint64_t total_updates;
    uint64_t anti_crowd_clamps;
} HoecMobiusBank;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecMobiusBank) == 784u, "HoecMobiusBank exact layout");

typedef struct {
    uint32_t keys;
    uint32_t distinct_atoms;
    uint32_t codec_table_bytes;
    uint32_t bitstream_bytes;
    uint32_t bitstream_bits;
    uint32_t total_atoms_emitted;
    uint32_t mismatches;
    uint32_t max_abs_u_q24;
    uint32_t crowd_clamps;
    uint32_t polarity_violations;
    int64_t  min_odds_q24;
    int64_t  max_odds_q24;
    uint8_t  bitstream_sha256[32];
    uint64_t elapsed_ns;
} HoecUsage105Report;

void    hoec_mobius_bank_init(HoecMobiusBank *bank);
int64_t hoec_mobius_route_update(HoecMobiusBank *bank, uint32_t route_id,
                                 int64_t delta_q24, int64_t keep_permil);
int64_t hoec_mobius_organ_update(HoecMobiusBank *bank, uint32_t organ_id,
                                 int64_t delta_q24, int64_t keep_permil);
int64_t hoec_mobius_attention_score_q16(int64_t u_q24, int64_t v_q24);

int     hoec_usage105_train(HoecUsage105Model *m,
                            const uint8_t *const *keys, const size_t *lens, size_t n,
                            uint32_t *out_distinct_atoms);
int     hoec_usage105_encode(const HoecUsage105Model *m,
                             const uint8_t *const *keys, const size_t *lens, size_t n,
                             uint8_t *out_buf, size_t out_cap,
                             size_t *out_bytes, size_t *out_bits, size_t *out_atoms);
int     hoec_usage105_decode_verify(const HoecUsage105Model *m,
                                    const uint8_t *buf, size_t bits,
                                    const uint8_t *const *keys, const size_t *lens, size_t n,
                                    uint32_t *out_mismatches);
int     hoec_usage105_route_key(const HoecUsage105Model *m,
                                const uint8_t *key, size_t len,
                                HoecMobiusBank *bank, uint32_t route_id,
                                int64_t *out_u_q24, uint32_t *out_top2_hits, uint32_t *out_tokens);
int     hoec_mobius_usage105_bench(const uint8_t *const *keys, const size_t *lens, size_t n,
                                   HoecUsage105Report *rep);

/* ============================================================================
 * Species S3: RoterPunkt_OP30 (Anti-Zeno Phase-Jump + OP30 CoW + Rank Oracle)
 * ============================================================================ */
typedef struct {
    int64_t  weights[WIRKUNG_HOEC_OP30_ROWS][WIRKUNG_HOEC_OP30_DIM];
    uint64_t events[3];
    uint64_t hits[3];
    int32_t  signature[WIRKUNG_HOEC_OP30_DIM];
    uint32_t prediction[3];
    uint32_t actual[3];
    uint64_t prefetched;
    uint64_t pruned;
} HoecOp30State;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecOp30State) == 824u, "HoecOp30State fixed-point layout");

typedef struct {
    WIRKUNG_HOEC_ALIGNAS(64) uint8_t digest[32];
    uint64_t      magic;
    uint64_t      sequence;
    uint32_t      bytes;
    uint32_t      version;
    uint32_t      profile_hints;
    uint32_t      reserved;
    HoecOp30State state;
} HoecOp30Frame;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecOp30Frame) == 896u, "HoecOp30Frame wire ABI");

typedef struct {
    WIRKUNG_HOEC_ALIGNAS(64) uint8_t digest[32];
    uint64_t certificates;
    uint64_t energy_uj;
    uint64_t wall_ns;
    uint32_t peak_uw;
    uint32_t samples;
} HoecPowerWindow;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecPowerWindow) == 64u, "HoecPowerWindow is 64 B");

typedef struct {
    WIRKUNG_HOEC_ALIGNAS(64) uint8_t digest[32];
    uint64_t        magic;
    uint64_t        sequence;
    uint64_t        jacobian_hits;
    uint64_t        row_hits;
    uint64_t        mode;
    uint64_t        admissions;
    uint64_t        events[3];
    uint64_t        move_hits;
    uint64_t        reduce_hits;
    uint64_t        reserved;
    HoecPowerWindow windows[4];
} HoecOp30LiveGate;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecOp30LiveGate) == 384u, "HoecOp30LiveGate is 384 B");

typedef struct {
    WIRKUNG_HOEC_ALIGNAS(64) uint8_t digest[32];
    uint64_t magic;
    uint64_t sequence;
    uint64_t attempts;
    uint64_t accepted;
    uint64_t rejected;
    uint64_t skipped;
    uint64_t cycles;
    uint64_t k;
    uint64_t source_mod;
    uint64_t strategy;
    uint64_t reserved[2];
    int64_t  residual[WIRKUNG_HOEC_OP30_JUMP_N];
    int64_t  sum[WIRKUNG_HOEC_OP30_JUMP_N];
    uint8_t  padding[48];
} HoecOp30JumpFrame;

WIRKUNG_HOEC_STATIC_ASSERT(sizeof(HoecOp30JumpFrame) == 11840u, "HoecOp30JumpFrame jump ABI");

typedef struct {
    uint32_t total_events;
    uint32_t q1_hits[3];
    uint32_t q1_n;
    uint32_t q4_hits[3];
    uint32_t q4_n;
    uint32_t frozen_hits[3];
    uint32_t zeno_stalls_detected;
    uint32_t jump_attempts;
    uint32_t jump_accepted;
    uint32_t jump_rejected;
    uint32_t cow_commits;
    uint32_t cow_tamper_rejected;
    uint32_t cow_live_byte_diff;
    uint32_t gf2_rank_before;
    uint32_t gf2_rank_after;
    uint32_t pair_screen_hits;
    uint32_t overflow_guard_ok;
    uint32_t gate_admissions;
    uint32_t gate_worse_rejected;
    uint64_t elapsed_ns;
} HoecOp30Report;

int  hoec_op30_init(HoecOp30State *st);
int  hoec_op30_predict(HoecOp30State *st, const int32_t sig8[WIRKUNG_HOEC_OP30_DIM], uint32_t head_id);
int  hoec_op30_observe(HoecOp30State *st, uint32_t head_id, uint32_t actual_class);
void hoec_op30_frame_seal(HoecOp30Frame *frame, uint64_t sequence, uint32_t profile_hints);
int  hoec_op30_frame_verify(const HoecOp30Frame *frame);
int  hoec_op30_cow_commit(HoecOp30Frame *live, const HoecOp30Frame *shadow,
                          uint32_t expected_rank_drop, uint32_t observed_rank_drop);

void hoec_op30_jump_init(HoecOp30JumpFrame *jf);
int  hoec_op30_verified_jump(HoecOp30JumpFrame *jf, const int64_t *delta_res, uint32_t len,
                             uint64_t strategy, int64_t escape_gain, int64_t *out_sum_head);
void hoec_op30_gate_init(HoecOp30LiveGate *gate);
int  hoec_op30_gate_admit(HoecOp30LiveGate *gate, const HoecPowerWindow windows[4], uint64_t sequence);

uint32_t hoec_op30_jacobian_rank_gf2(const uint64_t *rows, uint32_t n_rows, uint32_t n_cols);
int      hoec_op30_pair_screen(const uint64_t (*triples)[3], uint32_t n_terms);
int      hoec_roter_punkt_bench(uint32_t n_events, uint64_t seed, HoecOp30Report *rep);

/* ============================================================================
 * Explicit Transformation Morphisms: Phi_{1->2}, Phi_{2->3}, Phi_{1<->3}
 * ============================================================================ */
typedef struct {
    uint32_t n_lenses;
    uint32_t ntt_max_err;
    uint32_t usage105_mismatches;
    uint32_t encoded_bytes;
    uint32_t polarity_violations;
    int64_t  mean_route_u_q24;
    uint64_t elapsed_ns;
} HoecMorph12Report;

typedef struct {
    uint32_t steps;
    uint32_t zeno_escapes;
    uint32_t cow_commits;
    uint32_t tamper_rejected;
    uint32_t live_byte_diff;
    uint32_t polarity_violations;
    uint32_t rank_before;
    uint32_t rank_after;
    uint64_t elapsed_ns;
} HoecMorph23Report;

typedef struct {
    uint32_t steps;
    uint32_t ntt_forward_err;
    uint32_t ntt_roundtrip_err;
    uint32_t rank_before;
    uint32_t rank_after;
    uint32_t cow_commits;
    uint32_t cow_replay_diff;
    uint32_t parity_ok;
    uint64_t elapsed_ns;
} HoecMorph13Report;

int hoec_morph_s1_to_s2(uint32_t n_lenses, uint64_t seed,
                        HoecMobiusBank *out_bank, HoecUsage105Model *out_model,
                        HoecMorph12Report *rep);
int hoec_morph_s2_to_s3(const HoecMobiusBank *bank, const HoecUsage105Model *model,
                        uint32_t steps, uint64_t seed,
                        HoecOp30Frame *out_live, HoecOp30JumpFrame *out_jump,
                        HoecMorph23Report *rep);
int hoec_morph_s1_bi_s3(uint32_t steps, uint64_t seed,
                        HoecNtt64Field *out_field, HoecOp30Frame *out_live,
                        HoecOp30JumpFrame *out_jump, HoecMorph13Report *rep);

#ifdef __cplusplus
}
#endif

#endif /* WIRKUNG_HOEC_H */
