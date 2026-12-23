<p align="center">
  <img src="assets/spike.png" alt="Spike, the Spike-64K mascot" width="480">
</p>

# Spike-64K

A single-file C++20 UCI chess bot in **65,240 bytes of source**: an original
alpha-beta search engine plus a quantized micro-NNUE evaluation, trained
offline and entropy-coded into the same file. Built for the 10+0.1
tournament constraint: 64 KB max, one file, standard library only,
one CPU core, 1 GB RAM.

**Strength:** 18.0% against full-strength Stockfish 19 under the tournament's
conditions (previous version: 13.5%), 86.7% against Stockfish limited to 3100
(previous version: 72.5%), and +57 [+46, +68] Elo against the previous version, all from
our own matches at 10+0.1 ([details](#measured-strength-own-matches-dec-2026)).

Current file: `cpp/spike_submit.cpp` (65,240 bytes).

**What ships:** only `cpp/spike_submit.cpp`. The runner compiles that one file with `g++ -O2` and runs the resulting binary; nothing else in this repository reaches the tournament box. Python appears only in offline tooling (`tools/`, `train/`): training, packing a new submission, and protocol checks. None of it runs at game time, so none of it costs search speed. Runtime speed is the C++ binary alone.

## Build and run

```bash
g++ -O2 -std=c++20 -o spike-64k cpp/spike_submit.cpp
# or: ./scripts/build.sh
```

It also builds with a plain `g++ -O2` (no `-std` flag). Standard library
only; no external dependencies, no network use, no threads.

```
uci
isready
position startpos moves e2e4 e7e5 g1f3
go wtime 10000 btime 10000 winc 100 binc 100
```

Protocol self-check (stdout purity, low-clock answers, draw handling):

```bash
python3 tools/check_uci.py ./spike-64k
```

## What is inside

- **Search:** iterative-deepening PVS alpha-beta with aspiration windows,
  late-move reductions, null-move pruning with verification, futility /
  razoring / late-move pruning, internal iterative reductions, singular and
  negative extensions, ProbCut, SEE pruning, mate-distance pruning, and
  quiescence search. A 256 MB transposition table plus
  quiet/capture/continuation/pawn/correction histories. Its constants are tuned
  by SPSA. When its own score is level or worse it treats a draw as a good
  result, when it is clearly better it plays on.
- **Evaluation:** a perspective NNUE (768 inputs, 192 squared units per side,
  horizontal king mirroring) joined by 72 attack, mobility, king-safety and
  pawn counts per side computed from bitboards. Both feed the output layer and
  two hidden layers (16 units used plain and squared, then 32), with 8 output
  buckets. Integer inference only, with an AVX2 path chosen at run time.
- **Packing:** every weight is a few binary decisions, predicted by six
  adaptive context models mixed in the logistic domain and coded by one rANS
  state. A second rANS coder turns those bits into UTF-8 text of one- and
  two-byte characters, 7.17 bits per byte. Integers only, so every compiler
  decodes the same net. The packer enforces the 65,536-byte cap.
- **Memory:** everything large is static and asks for huge pages, which saves
  12% of the time per node where the system grants them.

## Tournament compliance notes

- Wall-clock time management: slowest answer 113 ms on a 500 ms clock and
  9 ms on a 50 ms clock; time is checked every 512 nodes, so a slower CPU gets
  a shallower search, never a flag.
- Single-threaded during search (measured), 275 MB peak memory, well under the
  1 GB limit.
- stdout carries UCI replies only (`id` / `option` / `uciok` / `readyok` /
  `info` / `bestmove`, all flushed); diagnostics go to stderr.
- Unknown commands are ignored; EOF exits cleanly. Castling, en passant,
  promotions (with piece letter) and game-history repetition from
  `position ... moves` are handled; verified over hundreds of
  fastchess games at 10+0.1 with no illegal moves or timeouts.

## Measured strength (own matches, Dec 2026)

At 10+0.1, one thread, openings like the tournament's (random 4-move lines that end
roughly level), each played from both sides. Stockfish 19 runs like the house bots
there: 16 MB hash, 100 ms Move Overhead.

| opponent | this version | previous version |
|---|---|---|
| Stockfish 19, full strength ("stockfish-3500") | 18.0%, -263 [-283, -244] Elo, 760 games | 13.5%, -322 [-347, -300] Elo, 720 games |
| Stockfish 19, UCI_Elo 3100 ("stockfish-3100") | 86.7%, +326 [+292, +366] Elo, 460 games | 72.5%, +168 [+139, +201] Elo, 460 games |
| previous Spike-64K (64,745 bytes) | 58.1%, +57 [+46, +68] Elo, 1,282 games | |

These are local matches; the score depends on the CPU. The tournament's rating also
depends on whom it pairs, see `docs/decisions.md`.

## Regenerating the submission

The submitted file is generated. The pipeline is:

```bash
# 1. Train on SPKD-72 corpora (72-byte position records) on one GPU
python3 train/fast_train.py --data f0.spkd f1.spkd "uho.spkd*2" --samples 2.6e10 --rate 8e-6 --kb 20 --out net.pt --npz net.npz

# 2. Pack template + weights into the single submission file (verifies the byte cap and
#    strict-UCI/low-clock behaviour)
python3 tools/pack_64k.py --npz net.npz --out cpp/spike_submit.cpp --verify

# 3. Check the engine's evaluation, features included, against the trainer's integer reference
g++ -O2 -std=c++20 -o spike-64k cpp/spike_submit.cpp
python3 train/test_parity.py ./spike-64k net.npz f0.spkd
```

`--kb` steers the size of the packed net. The shipped net was then continued in
shorter runs. Those commands and the making of the corpus are recorded in
`docs/decisions.md`.

Supporting pieces:

- `cpp/spike_64k.cpp` - readable engine template the packer minifies.
- `tools/pack_64k.py` - lexer-safe packer/minifier + weight codec (offline only).
- `train/train_micro_nnue.py` - trainer of the older net without a hidden layer, packed with `--spkm`.
- `cpp/check_ordering.cpp` - ordering unit checks against the template.
- `tools/check_uci.py` - strict UCI stdout / low-clock checker for built binaries.
- `tools/ladder_book.py` - test openings like the tournament's: random 4-move lines that end roughly level.
- `tools/bullet_to_spkd.cpp`, `train/gen_openings.py` - training positions from public
  Stockfish data and from freshly played openings.
- `train/train_spk2_gpu.py` - large SPK2/SPK3 teacher trainer used to label
  training corpora.
- `train/mix_spkd.py`, `train/pack_lichess.py` - corpus mixing and
  Lichess-evaluation packing into SPKD records.

Training corpora and teacher weights are not included (hundreds of MB to
GBs). The bot needs nothing beyond `cpp/spike_submit.cpp`.

## Repository layout

```
cpp/   (C++ sources; spike_submit.cpp is the shipped bot)
  spike_submit.cpp   the bot (65,240 bytes)
  spike_64k.cpp      readable template the packer transforms
  check_ordering.cpp move-ordering unit checks
tools/   (offline only: packing, checks, data conversion, never shipped)
  pack_64k.py        packer + weight codec + internal verification
  check_uci.py       UCI protocol / low-clock checker
  ladder_book.py     test openings like the tournament's
  bullet_to_spkd.cpp bullet training data to SPKD
train/
  fast_train.py        trainer of the shipped net
  test_parity.py       engine evaluation against the trainer's integer reference
  train_micro_nnue.py  older micro-NNUE trainer (QAT + packing)
  train_spk2_gpu.py    large teacher-net trainer
  mix_spkd.py          corpus mixing
  gen_openings.py      opening positions labelled by Stockfish
  pack_lichess.py      Lichess evaluations to SPKD (+ test)
scripts/
  build.sh           one-command build
  openings.epd       sample match openings
```

## License and data notes

Code is MIT licensed (see `LICENSE`). The network weights embedded in
`cpp/spike_submit.cpp` were trained by this project. External training
data is not redistributed in this repository; where training labels were
derived from the official Stockfish binpack releases, those releases are
ODbL-1.0 and attribution/share-alike terms apply to the data itself.