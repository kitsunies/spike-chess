<p align="center">
  <img src="assets/spike.png" alt="Spike, the Spike-64K mascot" width="480">
</p>

# Spike-64K

A single-file C++20 UCI chess bot in **61 KB of source**: an original
alpha-beta search engine plus a quantized micro-NNUE evaluation, trained
offline and entropy-coded into the same file. Built for the 10+0.1
tournament constraint: 64 KB max, one file, standard library only,
one CPU core, 1 GB RAM.

Current file: `cpp/spike_submit.cpp` (61,072 bytes).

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
  razoring / late-move pruning, internal iterative reductions, singular
  extensions, ProbCut, SEE pruning, mate-distance pruning, and quiescence
  search. Transposition table (256 MB by default, clamped to 512 MB, with
  allocation-failure fallback) plus quiet/capture/continuation/correction
  histories, countermoves, and TT-move ordering.
- **Evaluation:** a compact perspective NNUE with horizontal king
  mirroring and SCReLU activation, trained with quantization-aware
  training (straight-through estimator). Integer inference only.
- **Packing:** weights are compressed with a context-adaptive rANS codec
  and Base94 source encoding, so engine + network fit one file under the
  64,000-byte hard cap the packer enforces.

## Tournament compliance notes

- Wall-clock time management: the bot answers well inside a 500 ms clock
  (measured ~90 ms) and even a 10 ms clock (measured ~3 ms); time is
  checked every 512 nodes, so a slower CPU gets a shallower search, never
  a flag.
- Single-threaded during search (measured), ~270 MB RSS at the default
  hash size, well under the 1 GB limit.
- stdout carries UCI replies only (`id` / `option` / `uciok` / `readyok` /
  `info` / `bestmove`, all flushed); diagnostics go to stderr.
- Unknown commands are ignored; EOF exits cleanly. Castling, en passant,
  promotions (with piece letter) and game-history repetition from
  `position ... moves` are handled; verified over hundreds of
  fastchess games at 10+0.1 with no illegal moves or timeouts.

## Measured strength (local, Dec 2026)

-8.7 +/- 42.8 Elo vs Stockfish limited to UCI_Elo 3190 over 160 games at
10+0.1 (Stockfish UCI_Elo is calibrated at 120s+1s, so treat this as a
local anchor, not an absolute rating).

## Regenerating the submission

The submitted file is generated. The pipeline is:

```bash
# 1. Train a micro-NNUE on SPKD-72 corpora (72-byte position records)
python3 train/train_micro_nnue.py --data corpus.spkd --hidden 96 --out-bin net.spkm

# 2. Pack template + weights into the single submission file (verifies byte cap,
#    strict-UCI/low-clock behaviour, and NNUE parity)
python3 tools/pack_64k.py --spkm net.spkm --out cpp/spike_submit.cpp --verify
```

Supporting pieces:

- `cpp/spike_64k.cpp` - readable engine template the packer minifies.
- `tools/pack_64k.py` - lexer-safe packer/minifier + rANS/Base94 weight codec (offline only).
- `cpp/check_ordering.cpp` - ordering unit checks against the template.
- `tools/check_uci.py` - strict UCI stdout / low-clock checker for built binaries.
- `train/train_spk2_gpu.py` - large SPK2/SPK3 teacher trainer used to label
  training corpora.
- `train/mix_spkd.py`, `train/pack_lichess.py` - corpus mixing and
  Lichess-evaluation packing into SPKD records.

Training corpora and teacher weights are not included (hundreds of MB to
GBs). The bot needs nothing beyond `cpp/spike_submit.cpp`.

## Repository layout

```
cpp/   (C++ sources; spike_submit.cpp is the shipped bot)
  spike_submit.cpp   the bot, as submitted (61,072 bytes)
  spike_64k.cpp      readable template the packer transforms
  check_ordering.cpp move-ordering unit checks
tools/   (offline Python only: packing + protocol checks, never shipped)
  pack_64k.py        packer + weight codec + internal verification
  check_uci.py       UCI protocol / low-clock checker
train/
  train_micro_nnue.py  micro-NNUE trainer (QAT + packing)
  train_spk2_gpu.py    large teacher-net trainer
  mix_spkd.py          corpus mixing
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