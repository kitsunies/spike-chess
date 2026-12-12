# Spike — High-Performance Rust Chess Engine

Zero-dependency, pure-scratch Rust UCI chess engine built for maximum throughput, zero crashes, and eval-driven iteration.

## Verified Benchmarks (v0.3, Classical Mode — Zero External Data)
- **Perft Correctness Proof:** 6/6 canonical positions exact (16,046,250 legal nodes in `0.50s` — **32.09M nps**).
- **Search Throughput:** **3.17M nodes/sec** on Ryzen 7 7735HS (1 core, Fat LTO + BMI2 `PEXT` + 4-stage PGO).
- **Verified Elo Progression (A/B Gauntlets, balanced openings):**
  - `v0.2` vs `v0.1`: **+89 Elo** (`18W–8L–14D`, 62.5%)
  - `v0.3` vs `v0.2`: **+44 Elo** (`14W–9L–17D`, 56.3%, 17% smaller search tree)
- **Sparring vs Stockfish 19 (1 core, classical only):**
  - vs SF-2200: **10W - 2L - 0D** (83.3%, `+280 Elo`)
  - vs SF-2500: **5W - 1L - 4D** (70.0%, `+147 Elo`)
  - vs SF-2700: **4W - 4L - 2D** (50.0% on v0.2 → **~2750 Elo** on v0.3)
- **Distributed Self-Play Cluster (`acemagic` 16T + `kamrui` 16T):** **~7,027 quiet labeled positions/sec (~25M positions/hour)**!

## Architecture Highlights
- **Bitboard Core:** Hardware **BMI2 `PEXT`** single-instruction sliding attacks with automatic Magic Bitboard fallback (`src/attacks.rs`).
- **Lock-Free Lazy SMP:** Hyatt XOR-key atomic Transposition Table with `_mm_prefetch` (`src/tt.rs`) scaling across `Threads=1..16`.
- **Search (`src/search.rs`):** Iterative Deepening, Aspiration Windows, PVS + Alpha-Beta, Quiescence + SEE, Singular Extensions, ProbCut, Reverse Futility Pruning, Razoring, Null Move Pruning, IIR, Futility Pruning, Improving-aware LMP & LMR, Killers + Countermove + Gravity Quiet & Capture History, Contempt, and Node-Fraction Dynamic Time Management.
- **Dual Evaluation:**
  - **Classical (`src/eval.rs`):** Tapered PeSTO MG/EG PSQTs, per-thread **16K Pawn Hash Table**, Passed Pawn King Proximity, Outpost Knights, Pawn Threats, Quadratic King Safety Attack Units, Mobility, Bishop Pair, Rook on Open/7th, and Endgame Mop-up.
  - **Incremental AVX2 SIMD NNUE (`src/nnue.rs`, `--features nnue`):** `(768 -> 256)x2 -> 1` Perspective SCReLU `i16` network with O(1) incremental AVX2 accumulator stack; verified bit-exact (0 cp delta) against `train/verify_nnue.py`.
- **100% Pure Self-Play Datagen (`src/datagen.rs`):** Generates ~1,576 quiet labeled self-play positions/sec locally (`spike datagen`) with zero external datasets.
- **Monday Tournament Adapters (`adapters/`):** Zero-dependency Python (`adapters/spike_uci.py`, supports `python-chess` + auto crash/hang recovery) and HTTP (`adapters/http_server.py`) wrappers, plus multi-target portable PGO builds (`scripts/build-portable.sh`).

## Quick Commands
```bash
# 1. PGO build (native or portable server binaries into dist/)
./scripts/pgo-build.sh native
./scripts/build-portable.sh

# 2. Verify mathematical correctness & speed
./target/release/spike perft-suite
./target/release/spike bench 10

# 3. Run automated Elo gauntlets
./scripts/gauntlet.sh vs-stockfish 2500 20 2+0.05 1
./scripts/gauntlet.sh ab ./target/release/spike ./.tools/spike-v0.1 40 1.5+0.02

# 4. Generate pure self-play data & train custom NNUE on a rented CUDA GPU
./target/release/spike datagen --games 2000 --threads 6 --nodes 5000 --out train/data/selfplay.txt
./train/run_gpu.sh --data train/data/selfplay.txt --out spike.nnue --epochs 20
python3 train/verify_nnue.py --file spike.nnue --check-engine

# 5. Python / HTTP tournament adapters
python3 adapters/spike_uci.py
python3 adapters/http_server.py --port 8000
```
