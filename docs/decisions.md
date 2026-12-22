# Spike-64K decisions and open questions

## Current file
- `cpp/spike_submit.cpp` since 2026-12-22: 128/32 net with counts, 64,745 bytes of the 65,536 allowed. The integer weights
  (`final4.npz`) are kept outside the repo; the tuned constants are in the template.
  Rebuild: `python3 tools/pack_64k.py --npz final4.npz --out cpp/spike_submit.cpp --verify`.
- Before that: ft96 (kb1, H96) with the OLD output biases 352,309,415,250,214,172,133,185, which measured +17.8 Elo over its own
  trained biases. That build is in git history; the template still packs such nets with `--spkm` and `--ob`.

## Strength of the current file (2026-12-22, 10+0.1)
- Against the ft96 bot: +143.3 [+122.0, +165.7], 384 games on Colab Xeons.
- Against Stockfish 19 at UCI_Elo 3190: 75.5%, +195 [+172, +220], 742 games, about 3385 on that scale. 3400 is not proven.
  The first long-run net scored +198 [+171, +228] in 554 games, so the later training and tuning gained nothing this match
  can resolve.
- Count only games that end normally. Stockfish loses on time when a host stalls (its move overhead is 10 ms, ours 50 ms): 36 of
  229 games on one host and 46 of 98 on another had to be thrown out. Read `[Termination]` in the PGN, not a filtered log.
- The faster the CPU, the lower our score against limited Stockfish, so compare engines on the same hosts.

## Net with counts and a hidden layer (2026-12-22)
Shape: 768 inputs, a mirrored SCReLU feature layer, 48 counts per side (mobility, who attacks whom, king pressure, pawn terms),
a small hidden layer fed by both, 8 output buckets. "96/16" is 96 feature units per side and 16 hidden units.
All nets below saw 600M samples; loss is after quantization, bytes are the packed net.

| net | loss | bytes, Codec 4f | bytes, net_walk |
|---|---|---|---|
| 96/16, all weights rounded at the end | 0.003203 | 35,093 | 32,270 |
| 96/16, progressive freezing | 0.003099 | 34,348 | 31,476 |
| 112/16 | 0.003090 | 35,780 | 32,632 |
| 96/32 | 0.003063 | 36,268 | 33,076 |
| 96/48 | 0.003056 | 36,272 | |
| 112/32 | 0.003030 | 38,394 | 34,883 |
| 128/32 | 0.003016 | | 31,430 |
| 160/32 | 0.002985 | | 32,394 |

What the games said (8,000 fixed nodes unless noted):
- **Samples pay.** The same 128/32 net after 10B instead of 600M samples (loss 0.002807): +35.9 [+23.6, +48.3], no slowdown.
- **Width hardly pays.** 128/32 against 96/16 at equal bytes: +6.2 [-6.9, +19.4], and -27.1 [-43.3, -11.1] at 3+0.03 on Kaggle.
  96/32 against 96/16: +7.0 [-6.3, +20.3]. 128/32 against 96/32 at 3+0.03 on Kaggle: +0.3 [-14.5, +15.2]. Node rates against 96/16: 96/32 0.92 (0.87 on a Colab Xeon), 128/32 0.88 (0.85).
  Compare shapes in timed games, not by loss.
- The size penalty costs no strength beyond its loss: without it +2.4 [-8.3, +13.2] for 5 KB more.
- Game-result weight 0.35 instead of 0.15: +4.9 [-5.7, +15.5] with a net 5.5 KB larger, so no gain per byte. 0.15 stays.

How it is built:
- Weights are frozen on their integer grids a few at a time, nearest first (`Snap`). That removed most of the
  quantization loss.
- The penalty is the estimated code length: 2 log2(1 + |residual|) bits per feature weight, 1.6 log2(1 + |w|) in the hidden
  layer. `--kb` steers it to a target until freezing starts; the size then still drops a little.
- Six adaptive context models mixed in the logistic domain replaced six static contexts: 8.8% smaller nets for 629 B of code.
- The hidden layer uses `vpmaddubsw` through a run-time dispatched function. Time any change to `hid()` in the real engine:
  a harmless looking rewrite of its last loop did not vectorize and cost 30% of the speed.
- The linear part alone is far off (the hidden part averages 700 cp), so evaluations cannot stop early.

Search, tested on top at 2+0.02:
- In: quiet direct checks are exempt from pruning +11.5 [+1.8, +21.1], softer fail-high scores +3.5 [-5.9, +12.9].
- Out, no gain: all evasions in quiescence -0.5 [-8.5, +7.6], null move only at cut nodes -1.5 [-11.3, +8.3], internal iterative
  reduction only at PV and cut nodes +6.5 [-9.3, +22.3] (undecided), history split by attacked squares -4 [-17, +8] at 3+0.03.
- Out, probably worse: no killer moves -12.2 [-24.6, +0.2], check extensions -8.9 [-22.1, +4.3].

The shipped net came from three runs of `train/fast_train.py` on the data below, each continuing the one before:
1. `--samples 1e10 --rate 8e-6 --kb 21.6`: loss 0.002807, 62,345 bytes in all.
2. `--init 1.pt --lr 1e-3 --samples 4e9 --qat 0.4 --freeze 0.97 --rate 6e-6 --kb 21.3 --seed 2`: 0.002791.
3. `--init 2.pt --lr 1e-3 --lr-end 1.5e-4 --samples 7.5e9 --qat 0.4 --freeze 0.97 --rate 6e-6 --kb 22.9 --seed 3`: 0.002783.

Training data: the Stockfish binpack `farseerT76.binpack` in four parts (K = 0..3), 324M positions after filtering:
`spkd_convert farseerT76.binpack fK.spkd --shard K/4 --filter <33 keep probabilities by piece count>` with
0,0,0,0.0372,0.0474,0.1244,0.1640,0.1763,0.2155,0.2156,0.2625,0.2930,0.3390,0.3800,0.4333,0.4957,0.4827,0.5601,0.5139,0.6063,
0.5084,0.6136,0.4569,0.6155,0.3789,0.6377,0.3020,0.7271,0.2244,0.8878,0.1671,1,0.0762.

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
- How is the ladder's stockfish-3500 configured (full strength, node limit, or UCI_Elo)? Without this "past 3400" has no fixed meaning.

## Ideas left, with honest expectations
1. SPSA at the real time control (10+0.1) with the final net, unattended for a night: perhaps +5 to +15. All tuning so far ran at
   2+0.02 and 3+0.03. The second and third pass gave +5.9 [-2.3, +14.1] and +10.9 [-11.4, +33.2].
2. Net polishing: repeatedly free part of the frozen weights and freeze them again. Rounding still costs 0.00004 of loss, up to
   +7 Elo. More samples at this size: a few Elo.
3. Speed: every 1% is about 1 Elo; evaluation is a third of the time, no single hot spot is left.
4. A stronger teacher or other data was not tried in this round.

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
