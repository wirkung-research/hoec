---
license: other
license_name: polyform-noncommercial-1.0.0-no-claude
license_link: LICENSE
---

# `hoec` — Exact Prime-Field Holographic Lenses, Rational Mobius Attention, and Copy-on-Write Phase-Jump Transactions

[![License: PolyForm-NC-1.0.0 + No Claude](https://img.shields.io/badge/License-PolyForm--NC--1.0.0--NoClaude-red.svg)](LICENSE)

**Author:** David Tom Foss (`DT-Foss`)  
**Affiliation:** Wirkung Inc. (`wirku.ng`)  
**Contact / Commercial Licensing:** `david@wirku.ng`  
**License:** `PolyForm-Noncommercial-1.0.0` + **No Claude / Anthropic Exclusion** (`LicenseRef-PolyForm-NC-1.0.0-NoClaude`, see [`LICENSE`](LICENSE); EU DSM Directive 2019/790 Art. 4(3) TDM opt-out)  
**Monograph:** [`paper/HOEC.pdf`](paper/HOEC.pdf) (17 pages, 5 standalone TikZ vector figures)  
**Zenodo Preprint DOI (CERN):** [`10.5281/zenodo.25182471`](https://doi.org/10.5281/zenodo.25182471)  
**Zenodo Archive DOI (CERN):** [`10.5281/zenodo.25182473`](https://doi.org/10.5281/zenodo.25182473)

`hoec` provides a standalone C11 Zero-FP (`HW_FP === 0`, `BLAS === 0`) library uniting three constructive algebraic species and their verified transformation morphisms: exact $64\times 64$ prime-field 2D Number-Theoretic Transform holographic lenses over $\mathbb{F}_{998244353}$ (`HOEC2_NTT64`), rational Q24 Mobius hyperbolic usage-attention coupled to the order-2 `Usage-105` structural router (`MobiusUsage105`), and the three-head `RoterPunkt_OP30` online predictor with anti-Zeno phase-jump escape, SHA-256 Copy-on-Write shadow-to-live commits, and `GF(2)` Jacobian rank certification.

---

## 1. Three-Fold Structural Obstruction

1. **Floating-Point FFT Rounding Drift**: Binary floating-point or finite-precision sinusoidal FFT twiddles accumulate rounding error across forward/inverse passes (`max_drift = 73` across `512/512` trials under Q24 sinusoidal evaluation). Working over the prime field $\mathbb{F}_{998244353}$ with primitive root $g=3$ ($64 \mid p-1$) diagonalizes cyclic convolution and multi-lens deconvolution with `0` ULP error (`512/512` exact) alongside an exact `256`-lane signed coset butterfly (`U^T U = wI`).
2. **Exponential `softmax` Crowd Saturation**: Standard `exp`/`softmax` normalization couples each route weight to duplicate competitors (`1 / (1 + m exp(b - a))`), diluting fixed-score routes as multiplicity $m$ grows. Rational Q24 Mobius addition (`u (+) v = (u + v) / (1 + uv)`, stored magnitude bounded by `M_24 = 16,777,200 < 2^24`) and rational odds `(1+u)/(1-u)` preserve strict sub-unit bounds under 128 saturated pulses (`115` clamps, `0` polarity violations) while feeding `Usage-105` top-15 context cones (`105`-symbol alphabet, `4,096` order-2 rows).
3. **Iterative Zeno Stall & Non-Atomic State Writes**: Local predictors trapped in repetitive residual basins stall without phase-jump escapes, and unguarded updates corrupt live state on arithmetic overflow or tampered shadow frames. A three-error stall counter triggers SHA-256-sealed `HoecOp30JumpFrame` escapes (`11,840 B`), pre-mutation `__builtin_add_overflow` / `__builtin_sub_overflow` guards protect `HoecOp30State` (`824 B`), and Copy-on-Write shadow commits (`HoecOp30Frame`, `896 B`) require a valid SHA-256 digest, monotonic sequence, and `GF(2)` Jacobian rank drop (`16 -> 15`), leaving live state byte-for-byte intact on tampered proposals (`live_diff = 0`).

---

## 2. Constructive Executable Species & Verified Morphisms

| Component | Header / Source | Measured Struct Sizes & Verified Invariants |
|---|---|---|
| **Species S1** (`HOEC2_NTT64`) | [`include/hoec.h`](include/hoec.h), [`src/ntt64_lens.c`](src/ntt64_lens.c) | `HoecNtt64Field` (`17,408 B`), `HoecCosetPlan` (`1,028 B`); `trials=512`, `conv=512/512`, `deconv=512/512`, `ntt2d=512/512`, `coset=512/512`, `max_ulp=0`; sinusoidal Q24 contrast `drift=73` (`512/512` nonzero); `283,713,808 ns`. |
| **Species S2** (`MobiusUsage105`) | [`include/hoec.h`](include/hoec.h), [`src/mobius_usage105.c`](src/mobius_usage105.c) | `HoecUsageCone` (`16 B`), `HoecUsage105Model` (`67,216 B`), `HoecMobiusBank` (`784 B`); `keys=256`, `distinct=46`, `bitstream=2,140 B` (`17,113 bits`), `atoms=8,856`, `mismatches=0`, `max_abs_u=16,777,200`, `crowd_clamps=115`, `pol_viol=0`; `925,501 ns`. |
| **Species S3** (`RoterPunkt_OP30`) | [`include/hoec.h`](include/hoec.h), [`src/roter_punkt_op30.c`](src/roter_punkt_op30.c) | `HoecOp30State` (`824 B`), `HoecOp30Frame` (`896 B`), `HoecPowerWindow` (`64 B`), `HoecOp30LiveGate` (`384 B`), `HoecOp30JumpFrame` (`11,840 B`); `events=256`, `q1=114/192`, `q4=117/192`, `frozen=96/192`, `zeno_stalls=64`, `jumps=64/65` (`rej=1`), `rank=16->15`, `cow=1`, `tamper_rej=1`, `live_diff=0`, `ovf_guard=1`, `gate=1/rej=1`; `3,884,641 ns`. |
| **Morphisms** ($\Phi_{1\to 2}, \Phi_{2\to 3}, \Phi_{1\leftrightarrow 3}$) | [`include/hoec.h`](include/hoec.h), [`src/morphisms.c`](src/morphisms.c) | $\Phi_{1\to 2}$: `lenses=64`, `ntt_err=0`, `usage105_mismatches=0`, `encoded=505 B`, `pol_viol=0`, `mean_u_q24=15730476` (`2,844,558 ns`); $\Phi_{2\to 3}$: `steps=128`, `zeno_escapes=34`, `cow_commits=34`, `tamper_rej=1`, `live_diff=0`, `pol_viol=0`, `rank=16->14` (`2,194,136 ns`); $\Phi_{1\leftrightarrow 3}$: `steps=64`, `ntt_fwd_err=0`, `ntt_rt_err=0`, `rank=16->15`, `cow=1`, `replay_diff=0`, `parity=1` (`156,028 ns`). |

---

## 3. Quickstart: Zero-FP Build & Verification (`libc`)

Compiles cleanly with `gcc` under strict general-register integer flags (`-mno-sse -mno-avx`, x87/SSE/AVX suppressed) in [`Makefile`](Makefile) with zero floating-point instructions and zero BLAS imports:

```sh
make clean && make test && make verify
```

Verified receipts (`x86_64` Linux):

```text
[STRUCTS] sizeof(HoecNtt64Field)=17408 B | sizeof(HoecCosetPlan)=1028 B
[STRUCTS] sizeof(HoecUsageCone)=16 B | sizeof(HoecUsage105Model)=67216 B | sizeof(HoecMobiusBank)=784 B
[STRUCTS] sizeof(HoecOp30State)=824 B | sizeof(HoecOp30Frame)=896 B | sizeof(HoecOp30LiveGate)=384 B | sizeof(HoecOp30JumpFrame)=11840 B
[PASS S1] HOEC2_NTT64: trials=512 conv=512/512 deconv=512/512 ntt2d=512/512 coset=512/512 max_ulp=0 | sim_fp24_drift=73 (512/512 nonzero) | 283713808 ns
[PASS S2] MobiusUsage105: keys=256 distinct=46 table=67216 B bitstream=2140 B (17113 bits) atoms=8856 mismatches=0 | max_abs_u=16777200 crowd_clamps=115 pol_viol=0 | 925501 ns
[PASS S3] RoterPunkt_OP30: events=256 q1=114/192 q4=117/192 frozen=96/192 | zeno_stalls=64 jumps=64/65(rej=1) | rank=16->15 cow=1 tamper_rej=1 live_diff=0 ovf_guard=1 gate=1/rej=1 | 3884641 ns
[PASS MORPH 1->2] lenses=64 ntt_err=0 usage105_mismatches=0 encoded=505 B pol_viol=0 mean_u_q24=15730476 | 2844558 ns
[PASS MORPH 2->3] steps=128 zeno_escapes=34 cow_commits=34 tamper_rej=1 live_diff=0 pol_viol=0 rank=16->14 | 2194136 ns
[PASS MORPH 1<->3] steps=64 ntt_fwd_err=0 ntt_rt_err=0 rank=16->15 cow=1 replay_diff=0 parity=1 | 156028 ns
=== ALL HOEC TESTS PASSED ===
[ZERO-FP GATE] libhoec.so: HW_FP=0 BLAS=0
[ZERO-FP GATE] tests/verify_hoec: HW_FP=0 BLAS=0
```

---

## 4. Citation & License

```bibtex
@misc{foss2026hoec,
  author       = {Foss, David Tom},
  title        = {HOEC: Exact Prime-Field Holographic Lenses, Rational Mobius Attention, and Copy-on-Write Phase-Jump Transactions},
  year         = {2026},
  organization = {Wirkung Inc.},
  url          = {https://github.com/wirkung-research/hoec}
}
```

Licensed under **`PolyForm-Noncommercial-1.0.0`** + **No Claude / Anthropic Exclusion** (`LicenseRef-PolyForm-NC-1.0.0-NoClaude`, adapted from [`MITNC-1.0`](https://github.com/the-shop/mitnc); all rights reserved against Anthropic, PBC and its Affiliates, including EU DSM Directive 2019/790 Art. 4(3) TDM opt-out) — see [`LICENSE`](LICENSE). Commercial licensing and enterprise inquiries: **Wirkung Inc.** (`david@wirku.ng`).
