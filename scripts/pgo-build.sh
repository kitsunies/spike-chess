#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

TARGET_CPU="${1:-native}" # pass "x86-64-v3" for portable server builds
PGO_DIR="$ROOT/pgo-data"
rm -rf "$PGO_DIR"
mkdir -p "$PGO_DIR"

echo "=== [1/4] Baseline release build (target-cpu=$TARGET_CPU) ==="
RUSTFLAGS="-C target-cpu=$TARGET_CPU" cargo build --release --features nnue
cp target/release/spike "$PGO_DIR/spike-baseline"
echo "--- Baseline bench ---"
"$PGO_DIR/spike-baseline" bench 10

echo ""
echo "=== [2/4] Instrumented PGO build ==="
RUSTFLAGS="-C target-cpu=$TARGET_CPU -C profile-generate=$PGO_DIR" cargo build --release --features nnue

echo ""
echo "=== [3/4] Collecting real search & perft profiles ==="
./target/release/spike bench 10
./target/release/spike perft-suite >/dev/null

PROFDATA="$PGO_DIR/merged.profdata"
llvm-profdata merge -o "$PROFDATA" "$PGO_DIR"/*.profraw

echo ""
echo "=== [4/4] Final PGO-optimized build (Fat LTO + PGO + target-cpu=$TARGET_CPU) ==="
RUSTFLAGS="-C target-cpu=$TARGET_CPU -C profile-use=$PROFDATA -C llvm-args=-pgo-warn-missing-function" \
  cargo build --release --features nnue

echo ""
echo "--- PGO-optimized bench ---"
./target/release/spike bench 10
echo ""
echo "Done! PGO binary at: $ROOT/target/release/spike"
