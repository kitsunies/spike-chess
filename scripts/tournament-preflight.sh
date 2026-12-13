#!/usr/bin/env bash
# Tournament Day-1 Preflight & Host Binary Selector for Spike Chess
# Benchmarks all portable binaries on the target host, selects the fastest
# working binary (handling Zen1/Zen2 slow PEXT and older non-AVX2 CPUs),
# verifies perft, FEN-only book/3-fold, UCI ponder, movetime accuracy, and
# adapter health.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

BENCH_DEPTH="${1:-12}"
CANDIDATES=(
  "$ROOT/dist/spike-native"
  "$ROOT/dist/spike-avx2"
  "$ROOT/dist/spike-avx2-nopext"
  "$ROOT/dist/spike-generic"
  "$ROOT/target/release/spike"
)

echo "=================================================================="
echo "Spike Chess Tournament Preflight (host=$(hostname), cpus=$(nproc))"
echo "=================================================================="

BEST_BIN=""
BEST_NPS=0

for bin in "${CANDIDATES[@]}"; do
  if [[ ! -x "$bin" ]]; then
    continue
  fi
  name="$(basename "$bin")"
  echo ""
  echo "--- Testing $name ---"
  if ! uci_out="$(printf 'uci\nisready\nquit\n' | "$bin" 2>/dev/null)"; then
    echo "  [SKIP] Failed UCI handshake (unsupported CPU ISA?)"
    continue
  fi
  if ! grep -q "readyok" <<<"$uci_out"; then
    echo "  [SKIP] No readyok"
    continue
  fi
  grep -E 'id name|info string (NNUE|Eval|Book)' <<<"$uci_out" | sed 's/^/  /'

  if ! "$bin" perft-suite >/dev/null 2>&1; then
    echo "  [FAIL] perft-suite failed!"
    continue
  fi
  bench_line="$("$bin" bench "$BENCH_DEPTH" 2>/dev/null | grep "Bench depth" | tail -n 1 || true)"
  echo "  $bench_line"
  nps="$(sed -n 's/.*(\([0-9][0-9]*\) nps).*/\1/p' <<<"$bench_line")"
  nps="${nps:-0}"
  if (( nps > BEST_NPS )); then
    BEST_NPS="$nps"
    BEST_BIN="$bin"
  fi
done

if [[ -z "$BEST_BIN" ]]; then
  echo "ERROR: No working Spike binary found!" >&2
  exit 1
fi

echo ""
echo "=================================================================="
echo "FASTEST WORKING BINARY: $BEST_BIN ($BEST_NPS nps at depth $BENCH_DEPTH)"
echo "Recommended env: export SPIKE_BIN=\"$BEST_BIN\""
echo "=================================================================="

echo ""
echo "--- Running Runtime Integration & Adversarial Probes ---"
python3 - "$BEST_BIN" <<'PY'
import subprocess, sys, time

BIN = sys.argv[1]
p = subprocess.Popen([BIN], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1)

def send(cmd):
    p.stdin.write(cmd + "\n")
    p.stdin.flush()

def read_until(pred, timeout=5.0):
    t0 = time.monotonic()
    lines = []
    while time.monotonic() - t0 < timeout:
        ln = p.stdout.readline().strip()
        lines.append(ln)
        if pred(ln):
            return lines
    raise TimeoutError(f"Timeout; tail={lines[-5:]}")

send("uci")
uci = read_until(lambda s: s == "uciok")
assert any("NNUE active" in s for s in uci), f"NNUE not active: {uci}"
assert any("Book entries: 40000" in s for s in uci), f"40K book not active: {uci}"
assert any("option name Ponder type check default true" in s for s in uci), "Missing Ponder option"
send("isready")
read_until(lambda s: s == "readyok")

# 1. FEN-only book hit after double pawn push with ep='-' (B1)
send("position fen rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq - 0 1")
send("go movetime 200")
lines = read_until(lambda s: s.startswith("bestmove "))
info_lines = [s for s in lines if s.startswith("info depth")]
assert len(info_lines) == 0, f"B1 regression: missed book after 1.d4 ep='-': {lines}"
print(f"  [PASS] B1 FEN-only ep='-' book hit: {lines[-1]}")

# 2. go movetime full budget utilization (B3)
send("setoption name OwnBook value false")
send("isready")
read_until(lambda s: s == "readyok")
send("position startpos moves e2e4 e7e5 g1f3 b8c6")
t0 = time.monotonic()
send("go movetime 400")
lines = read_until(lambda s: s.startswith("bestmove "))
dt = (time.monotonic() - t0) * 1000
assert 340 <= dt <= 430, f"B3 movetime drift: {dt:.1f}ms"
assert " ponder " in lines[-1], f"L9 missing ponder move: {lines[-1]}"
print(f"  [PASS] B3/L9 movetime 400ms used {dt:.1f}ms -> {lines[-1]}")

# 3. Async stop & isready during go infinite (B4)
send("go infinite")
time.sleep(0.1)
t_r0 = time.monotonic()
send("isready")
read_until(lambda s: s == "readyok", timeout=0.5)
dt_r = (time.monotonic() - t_r0) * 1000
t_s0 = time.monotonic()
send("stop")
read_until(lambda s: s.startswith("bestmove "), timeout=0.5)
dt_s = (time.monotonic() - t_s0) * 1000
assert dt_r < 25 and dt_s < 25, f"B4 slow: isready={dt_r:.1f}ms stop={dt_s:.1f}ms"
print(f"  [PASS] B4 async UCI: isready={dt_r:.2f}ms, stop={dt_s:.2f}ms")

# 4. Malformed FEN rejection without crash (B6)
send("position fen 8/8/8/8/8/8/8/8 w - - 0 1")
send("go movetime 50")
lines = read_until(lambda s: s.startswith("bestmove "))
assert lines[-1] == "bestmove 0000", f"B6 failed: {lines}"
print("  [PASS] B6 malformed kingless FEN safely rejected (bestmove 0000)")

send("quit")
p.wait(timeout=2)
PY

echo ""
echo "--- Running Python UCI Adapter Self-Test ---"
python3 "$ROOT/adapters/spike_uci.py" --binary "$BEST_BIN" --self-test

echo ""
echo "PREFLIGHT COMPLETE: ALL CHECKS PASSED!"
