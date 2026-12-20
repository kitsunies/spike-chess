# Spike-64K decisions and open questions

## Shipped
- cpp/spike_submit.cpp: ft96 (kb1, H96) with the OLD output biases 352,309,415,250,214,172,133,185.
  The old biases measured +17.8 Elo over ft96's own trained biases. Pack with
  `--ob 352,309,415,250,214,172,133,185` to reproduce it.

## Compression results (2026-12-21, full 81.6M positions, Kaggle T4)
Target: fit in 65,536 B with val <= 0.003774 (ft96). Nothing beat ft96.

| net | val | total bytes |
|---|---|---|
| ft96 (shipped) | 0.003774 | 62,356 |
| kb2df, no penalty | 0.003638 | 104,888 |
| kb2df + rate 1e-4 | 0.003614 | 98,839 |
| kb2df + rate 5e-4 (last epoch, not exported) | 0.003719 | ~80,000 est |
| kb2df + rate 2e-3 (last epoch, not exported) | 0.004012 | ~63,500 est |
| kb2df step 6 + rate 5e-4 | 0.003818 | 80,222 |
| kb2df step 8 + rate 5e-4 | 0.003949 | 76,102 |

Conclusion: at the 64 KB point the kb2 rate-distortion curve lands around val 0.0039, worse than ft96.
Rate-penalized QAT, coarser steps and codec work all trade accuracy for bytes at about the same rate.

## Known issues
- The trainer exported epoch 0 for rate runs with --init-pt (fixed: rate runs now export the last epoch).
- Kaggle runs need `--skip 3` on both spkd_convert calls; without it the filter is OOM-killed.
- H112 expansion step in run_rate.py fails: `import train_micro_nnue` needs the code dir on sys.path.
- Every Kaggle run spends about 45 min converting data; cache train.spkd as a dataset before more runs.

## Open questions for the owner
- How is the ladder's stockfish-3500 configured (full strength, node limit, or UCI_Elo)?
- GPL-3 Stockfish search port, or an MIT reimplementation?
- PR #4 is open: merge, then promote development to main?

## Untried ideas, ranked
1. Rate-penalized QAT on ft96 itself (kb1) to free bytes, then spend them on H112.
2. SPSA tuning of the 8 output biases (code constants, zero payload cost).
3. Larger training set (more of the 2.04B positions) at fixed size.

## Fixed decoder and codebook experiment (2026-12-21)
- `tools/pack_64k.py --fixed-decoder` specializes the loader to kb1, H64, screlu, and the existing six-stream Codec 4f layout. It saves 10 B on the H64 test net and matches the generic decoder on all 19 static-eval FENs.
- `--codebook 16` projects quantized symbols onto 16 learned-style scalar levels. On `m11_ft9019.spkm`, source size fell from 54,061 B to 43,080 B with the generic decoder, or 43,074 B with the fixed decoder.
- A 20-game 30 ms self-play match against the unprojected net scored 10-10 with no draws. The point estimate is 0 Elo, with a 95% binomial interval of about +/-148 Elo.
- This was a post-quantization proxy. PyTorch is not installed in this checkout, so no fresh gradient-trained codebook net or independent validation loss was produced.

## Real codebook fine-tune (2026-12-21)
- Installed isolated CPU PyTorch on the external NVMe and fine-tuned the H96 ft96 checkpoint with `--codebook-size 16` for four epochs on the 300,678-position local SPKD set.
- On the identical 6,013-position validation tail, the unmodified ft96 checkpoint scored 0.009058 and the codebook net scored 0.013720. Lower is better, so the codebook lost 0.004662 validation loss.
- Packed source was 60,568 B for ft96 and 58,129 B for the codebook net, saving 2,439 B.
- A 20-game alternating-color match at 30 ms per move scored 10 wins, 9 losses and 1 draw for the codebook net, an estimated +17 Elo. The sample is too small for a reliable rating claim.
- Do not ship this net. Its validation loss is materially worse despite the small source saving.

## H128 step 6 and template size check (2026-12-21)
- The full-corpus H128 step 6 artifact packs with the current Codec 4f tool to 65,270 B, leaving 266 B under the 65,536 B cap. It compiles cleanly and passes 19/19 NNUE parity.
- A 40-game alternating-color screen at 30 ms per move scored 5 wins, 16 losses and 19 draws for H128 step 6 against shipped H96. The point estimate was -98 Elo. Do not ship it.
- Removing nine unused standard-library includes from `cpp/spike_64k.cpp` reduced the generated H128 source by 146 B. The generated file remained warning-clean and passed the UCI checks. This is a template improvement only and does not change `cpp/spike_submit.cpp`.
- A first H128 fixed-decoder prototype did not preserve NNUE parity, so it remains unimplemented.

## Spare-byte follow-up (2026-12-21)
- H112 at 62,863 B initially scored +35 Elo in a 40-game screen against shipped H96, then scored 32 wins, 34 losses and 54 draws in 120 games, about -6 Elo. The short result was noise.
- An aggressively compressed H112 artifact at 53,357 B scored 12 wins, 15 losses and 13 draws in 40 games, about -26 Elo.
- An alternate H128 artifact at 65,034 B scored 5 wins, 16 losses and 19 draws in 40 games, about -98 Elo.
- The existing external search-optimization candidate was not accepted. It produced a non-UCI `static eval` line during the protocol check and lost 0-38-2 in a short match against the shipped engine.
- There is no measured 50 Elo gain from using the current 3,180-byte headroom. Keep the H96 submission.
