# Spike — High-Performance Rust Chess Engine

Zero-dependency, pure-scratch Rust UCI chess engine built for maximum throughput, zero crashes, and rapid eval-driven iteration.

## Architecture Highlights
- **Zero-dependency bitboard engine** with hardware **BMI2 `PEXT`** single-instruction sliding attacks (with automatic portable Magic Bitboard fallback).
- **Mathematically verified move generation** via canonical 6-position **Perft** suite.
- **Modern Search:** Iterative Deepening, Aspiration Windows, PVS + Alpha-Beta, Quiescence Search + Static Exchange Evaluation (SEE), Cache-aligned 16-byte Transposition Table with `_mm_prefetch`, MVV-LVA + Killers + Countermove + Gravity History, Reverse Futility Pruning, Razoring, Null Move Pruning, IIR, Futility Pruning, LMP, LMR, Check Extensions, Contempt, and full 3-fold repetition & 50-move detection.
- **Dual Evaluation:**
  - **Classical Tapered Eval:** PeSTO MG/EG Piece-Square Tables, Pawn Structure (passed/isolated/doubled/protected), King Safety, Mobility, Bishop Pair, Rook on Open/7th, and Endgame Mop-up.
  - **SIMD AVX2 Quantized NNUE (`--features nnue`):** `(768 -> 256)x2 -> 1` Perspective SCReLU `i16` network loadable via UCI `EvalFile`, with CUDA trainer in `train/train_nnue.py`.
- **Profile-Guided Optimization (PGO):** Full Fat LTO + PGO build pipeline in `scripts/pgo-build.sh`.

## Quick Commands
```bash
# 1. Standard native release build + Perft proof
RUSTFLAGS="-C target-cpu=native" cargo build --release --features nnue
./target/release/spike perft-suite
./target/release/spike bench 10

# 2. PGO-optimized build (Fat LTO + profile-guided branch/layout optimization)
./scripts/pgo-build.sh native       # max speed for current CPU
./scripts/pgo-build.sh x86-64-v3    # portable AVX2+BMI2 server binary

# 3. Automated Elo Gauntlet vs throttled Stockfish or A/B regression testing
./scripts/gauntlet.sh vs-stockfish 2000 20 2+0.05
./scripts/gauntlet.sh ab ./target/release/spike ./pgo-data/spike-baseline 100 1+0.02
```
