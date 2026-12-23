# Spike-64K decisions and open questions

## Current file
- `cpp/spike_submit.cpp` since 2026-12-23: 65,240 of 65,536 bytes, 28,007 of them code. The integer weights (`m3.npz`) and every
  intermediate net are kept outside the repo, in the lab `/srv/storage/extnvme/home-claude/builds/spike-ladder`.
  Rebuild: `python3 tools/pack_64k.py --npz m3.npz --out cpp/spike_submit.cpp --verify` gives the same bytes.

## The ladder (csim.tyzren.com, read 2026-12-23)
- Compile: `g++ -O2 -std=c++20 -static`, g++ 14, baseline x86-64, 65,536 bytes of UTF-8. One hardware thread, 1024 MiB, 10+0.1.
- `stockfish-3500` is Stockfish at full strength on one thread with 16 MB hash and 100 ms Move Overhead. `stockfish-3100` and
  below use `UCI_LimitStrength`. House bot ratings never move.
- Pairing: a random bot within 250 points, else a house bot within 250. So below 3250 we never meet 3500, above 3350 we meet
  nobody else. K is 50, so the rating swings by about +-65 around its balance point.
- Balance point: the rating where the expected scores against both house bots add up to what we really score. Holding 3400 takes
  36% against full Stockfish, 3500 takes 50%, 3600 takes 64%.
- Openings: 2,031 lines, nearly all of them four random moves per side that end roughly level. Test on such a book
  (random legal moves, kept when Stockfish says at most 60 cp), not on UHO.
- Every game is a new process. Start-up commands are off the clock (10 s each), pondering is impossible.

## Where the strength is (2026-12-23)
- Equal nodes (20,000): Stockfish 19 beats the previous bot by 480. Stockfish's search with **our** evaluation beats our own search by
  77 [+51, +103]. So about 400 of the gap is evaluation. Speed is no problem: we search twice as many nodes per second.
- Stockfish's static evaluation scores a loss of 0.00155 on our validation set, the previous net 0.00278.
- Lost games against full Stockfish are decided early: its score passes +1.00 for good at move 22 (quartiles 16 and 32).

## Strength (2026-12-23)
At 10+0.1 with the ladder's opponent settings and a ladder-like book, on the Ryzen 5900X (18 or 19 games at a time) unless noted. No forfeits in the Stockfish matches; the Colab head-to-head log kept only scores, so forfeits were not checked there.

| opponent | new | bot of 2026-12-22 |
|---|---|---|
| `stockfish-3500` | **18.0%** (+8 -494 =258), -263 [-283, -244], 760 games | 13.5% (+5 -530 =185), -322 [-347, -300], 720 games |
| `stockfish-3100` | **86.7%** (+357 -19 =84), +326 [+292, +366], 460 games | 72.5% (+296 -89 =75), +168 [+139, +201], 460 games |
| bot of 2026-12-22, on two Colab CPUs | 58.1% (+378 -170 =734), +57 [+46, +68], 1,282 games | |

- Simulating the ladder's pairing and K rules with these scores gives an average rating of about 3310 for the new bot and 3270 for the
  old one (the site showed 3292, peak 3352). Stronger bots meet 3500 more often, so 60 Elo against it and 160 against 3100 become only about 40 points of rating.
- Stockfish's score passes +1.00 for good at move 25 instead of 22. Our own score at move 20 is -68 instead of -85.

## The net (2026-12-23)
Shape: 768 inputs, 192 squared units per side, 72 counts per side, 16 hidden units used plain and squared, 32 units in a second
hidden layer, 8 output buckets. Loss after 500M samples, everything else equal:

| change | loss |
|---|---|
| previous shape: 128 units, 48 counts, 32 hidden units | 0.002991 |
| + squares of the hidden units | 0.002945 |
| + second hidden layer of 16 | 0.002853 |
| second layer of 32, or one per output bucket, or 48 hidden units: no better | 0.002848, 0.002857, 0.002851 |
| 24 more counts per side (king shelter, weak squares, outposts, pins, passed pawns) | -1.8% |
| feature weights that depend on the own king through 16 low-rank factors, expanded at load | -1.6% |
| pairwise products instead of squares: worse for the same work | |

- Repeated runs differ by 0.3%. At one packed size 128, 160, 192 and 256 units end within 1.5%: bytes are the limit, so the cheapest
  shape wins. 16 hidden units instead of 32 cost nothing at equal size and halve the matrix that has to stay in the L1 cache.
- The king factors were dropped again: 0.8% of loss for 7% of speed and 250 bytes.
- One dot product per hidden unit, four units at a time with named accumulators, takes 380 cycles; broadcasting pairs of inputs took 960.
- An option that is parsed but never applied looks like a real result. Compare parameter counts, or assert that options arrived.

## Data (2026-12-23)
- Test80 2024 (`2tb7p.min-v2.v6`) alone is much worse for us than farseerT76: too quiet, 63% draws.
- `linrock/bullet-training-data` S1 (UHO openings, scored by Stockfish) alone plays as well as T76 alone (-4 +-20). Its scores are
  internal units: multiply by 0.55.
- T76 + 2x UHO + 2x our own pseudo-random-opening games with 30 or more pieces: **+19 [+5, +34]** over T76 alone at 10,000 nodes.
  The same games with fewer pieces hurt: their labels come from a weaker engine.
- The loss on ladder games labelled by Stockfish misled us: 14% better loss, no Elo. It rewards sharing the label maker's habits.
- `gen`: 5.2M opening positions made like the ladder's lines and labelled by Stockfish 19 at 5,000 nodes (`train/gen_openings.py`).

The shipped net came from three runs of `train/fast_train.py`, each continuing the one before. `f0` to `f3` are the four T76 parts described below,
`uho` 160M positions through `tools/bullet_to_spkd.cpp`, `early` the records with 30 or more pieces (byte 64) of our own `gen5.5` to `gen7` games:
1. `--data f0 f1 f2 f3 uho*2 early*2 --samples 2.6e10 --rate 8e-6 --kb 22.2 --reuse 8`: loss 0.002465, 90 minutes, but 2.7 KB too large.
2. `--init 1.pt --data f0 f1 f2 f3 uho*2 early gen*8 --lr 1e-3 --lr-end 1.5e-4 --samples 7.5e9 --qat 0.4 --freeze 0.97 --rate 6e-6 --kb 19.85
   --steer 6e-5 --steer-to 0.8`: fits, no loss of strength (the same with `--wdl 0.30`: -3 +-7 against the large one).
3. `--init 2.pt --lr 1.5e-3 --lr-end 2e-5 --samples 1.35e10 --qat 0.45 --freeze 0.96 --kb 19.8 --steer 5e-5 --steer-to 0.8 --wdl 0.22`, same data:
   +6 +-7 in 6,036 games. A fourth run of 11.5B samples changed nothing.
- Size: `--kb` 19.8 ends at 20.6 after freezing and packs to 37,233 bytes. One unit of `--kb` is about 1,640 bytes.

## Speed and size (2026-12-23)
- Huge pages: all large arrays are static and `madvise(MADV_HUGEPAGE)` covers them. Same tree, **12.5% less time**. The hash table is a
  fixed 256 MB array now, 520 bytes less code.
- Accumulators are updated only when a position is evaluated (half of the nodes), history rows and checking squares are looked up once
  per node: another 8%. Checked against a full refresh in 300,000 evaluations of real searches.
- The command loop only knows what the referee and test tools send: 2,144 bytes less.
- The weights are UTF-8 text of one- and two-byte characters, 7.17 bits per byte instead of 6.97: 1 KB more net.
- 18 ideas for better models in the weight coder gave 0.25% at most. That lemon is squeezed.

## Search (2026-12-23): nothing new shipped
**Accept search changes and tune constants on the clock.** Today's screening ran at equal nodes (10,000), 2,200 to 3,800 games each, and
picked ten changes that added up to about +70. In timed games (3+0.03) all of it vanished:

| on the clock | result |
|---|---|
| first four changes: checks first, cutoff from deep hash bounds, history in futility margins, wider singular extensions | -4 +-7, 2,928 games |
| next six: hash cutoffs only where a cut is expected, "improving" above beta, plain razoring, 4x pawn history, deeper null move, main history learns from repeated searches | -6 +-12, 1,440 games; all ten against none: -2 +-12, 1,200 games |
| 86 constants tuned with 45,000 games at 25,000 equal nodes (+17 +-8 at equal nodes) | -10 +-10, 1,722 games |

The tuned engine searched 4.8% fewer nodes per second: at equal nodes it pays to swap cheap quiescence nodes for expensive ones. Picking the
best of thirty noisy tests did the rest. The search and its constants are therefore still those of 2026-12-22, which were tuned on a clock.
The rejected code is in the lab (`var/b8_template.cpp`, `sp1_final.json`).

Equal nodes, for the record. Above zero: checks first +10.6, main history from repeated searches +9.9, 4x pawn history +8.7, null move 3/8 of
the depth +7.7, plain razoring +7.6, hash cutoffs +6.5, history in futility margins +6.4, deep hash bounds +6.1, improving above beta +4.9,
wider singular extensions +3.8. No gain: cuckoo repetition detection +0.9 (and 550 bytes), capture history in exchange pruning +2.5, deeper null
move with score +1.2, PV flag for failed nodes +0.8, window size in reductions 0.0, decaying malus -0.7, move count limit in quiescence -1.2,
correction size in futility margins -1.5, en passant square only when capturable -1.9, reverse futility without quiet hash move -1.9 and -7.2,
null move only at cut nodes -3.4, low-ply history -3.4, ProbCut from depth 4 -5, extending the first evasion -5.7. Worse: continuation histories
3 and 6 plies back -8.6, reducing first moves -13, lower depth after raising alpha -15, history pruning by reduced depth -16, good-capture
threshold by score -22.

Draw policy: `go()` sets the value of a draw from the score of our last move. Below +0.40 a draw counts up to +80 for us, above it -15.
- Timed games against full Stockfish with the previous net: a fixed -60 to -100 gained 1 to 2.3 points of score.
- With the new net at equal nodes nothing separates the settings against a stronger opponent (13.1% to 13.8%, 2,400 games each): draws go up
  by a quarter, wins go down by as much. Against a weaker one always liking draws costs 1.3 points, the rule above nothing (8,400 games).
- Making the root side pay for every piece on the board, to steer into trades: no gain.

## Shipped before: 128/32 net (2026-12-22)
### The file
- `cpp/spike_submit.cpp` since 2026-12-22: 128/32 net with counts, 64,745 bytes of the 65,536 allowed. The integer weights
  (`final4.npz`) are kept outside the repo; the tuned constants are in the template.
  Rebuild: `python3 tools/pack_64k.py --npz final4.npz --out cpp/spike_submit.cpp --verify`.
- Before that: ft96 (kb1, H96) with the OLD output biases 352,309,415,250,214,172,133,185, which measured +17.8 Elo over its own
  trained biases. That build is in git history; the template still packs such nets with `--spkm` and `--ob`.

### Strength (2026-12-22, 10+0.1)
- Against the ft96 bot: +143.3 [+122.0, +165.7], 384 games on Colab Xeons.
- Against Stockfish 19 at UCI_Elo 3190: 75.5%, +195 [+172, +220], 742 games, about 3385 on that scale. 3400 is not proven.
  The first long-run net scored +198 [+171, +228] in 554 games, so the later training and tuning gained nothing this match
  can resolve.
- Count only games that end normally. Stockfish loses on time when a host stalls (its move overhead is 10 ms, ours 50 ms): 36 of
  229 games on one host and 46 of 98 on another had to be thrown out. Read `[Termination]` in the PGN, not a filtered log.
- The faster the CPU, the lower our score against limited Stockfish, so compare engines on the same hosts.

### Net with counts and a hidden layer (2026-12-22)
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
