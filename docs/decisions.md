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
