#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

DIST_DIR="$ROOT/dist"
PGO_BASE="$ROOT/pgo-data/portable"
CARGO_FEATURES="${SPIKE_FEATURES:---features embed-nnue,embed-book}"
BENCH_DEPTH="${SPIKE_PGO_BENCH_DEPTH:-10}"

find_llvm_profdata() {
  if command -v llvm-profdata >/dev/null 2>&1; then
    command -v llvm-profdata
    return 0
  fi

  local sysroot
  sysroot="$(rustc --print sysroot 2>/dev/null || true)"
  if [[ -n "$sysroot" ]]; then
    local candidate
    candidate="$(find "$sysroot/lib/rustlib" -maxdepth 3 -name llvm-profdata -type f 2>/dev/null | head -n 1 || true)"
    if [[ -n "$candidate" && -x "$candidate" ]]; then
      echo "$candidate"
      return 0
    fi
  fi

  echo "ERROR: llvm-profdata not found. Install llvm-tools-preview or llvm." >&2
  return 1
}

LLVM_PROFDATA="$(find_llvm_profdata)"
mkdir -p "$DIST_DIR"

build_pgo_target() {
  local label="$1"
  local target_cpu="$2"
  local extra_flags="${3:-}"
  local out_bin="$DIST_DIR/spike-$label"
  local pgo_dir="$PGO_BASE/$label"
  local profdata="$pgo_dir/merged.profdata"

  echo "=================================================================="
  echo "Building PGO target: spike-$label (target-cpu=$target_cpu ${extra_flags})"
  echo "=================================================================="

  rm -rf "$pgo_dir"
  mkdir -p "$pgo_dir"

  echo "--- [1/3] Instrumented PGO build ($label) ---"
  # shellcheck disable=SC2086
  RUSTFLAGS="-C target-cpu=$target_cpu $extra_flags -C profile-generate=$pgo_dir" \
    cargo build --release $CARGO_FEATURES

  echo "--- [2/3] Collecting search & perft profiles ($label) ---"
  LLVM_PROFILE_FILE="$pgo_dir/spike-%p-%m.profraw" \
    ./target/release/spike bench "$BENCH_DEPTH"
  LLVM_PROFILE_FILE="$pgo_dir/spike-%p-%m.profraw" \
    ./target/release/spike perft-suite >/dev/null

  "$LLVM_PROFDATA" merge -o "$profdata" "$pgo_dir"/*.profraw

  echo "--- [3/3] Final PGO-optimized build ($label) ---"
  # shellcheck disable=SC2086
  RUSTFLAGS="-C target-cpu=$target_cpu $extra_flags -C profile-use=$profdata -C llvm-args=-pgo-warn-missing-function" \
    cargo build --release $CARGO_FEATURES

  cp "$ROOT/target/release/spike" "$out_bin"
  chmod +x "$out_bin"
  echo "Built: $out_bin"
  echo ""
}

# Build generic -> avx2-nopext (Zen1/Zen2) -> avx2 -> native so target/release/spike remains native PGO.
build_pgo_target "generic"     "x86-64"
build_pgo_target "avx2-nopext" "x86-64-v3" "-C target-feature=-bmi2"
build_pgo_target "avx2"        "x86-64-v3"
build_pgo_target "native"      "native"

echo "=================================================================="
echo "Verifying perft-suite on portable binaries"
echo "=================================================================="
echo "--- Verifying dist/spike-generic ---"
"$DIST_DIR/spike-generic" perft-suite

echo ""
echo "--- Verifying dist/spike-avx2-nopext ---"
"$DIST_DIR/spike-avx2-nopext" perft-suite

echo ""
echo "--- Verifying dist/spike-avx2 ---"
"$DIST_DIR/spike-avx2" perft-suite

echo ""
echo "=================================================================="
echo "Portable PGO build complete!"
echo "=================================================================="
ls -lh "$DIST_DIR/spike-native" "$DIST_DIR/spike-avx2" "$DIST_DIR/spike-avx2-nopext" "$DIST_DIR/spike-generic"
