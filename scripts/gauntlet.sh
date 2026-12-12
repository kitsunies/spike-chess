#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
FASTCHESS="$ROOT/.tools/fastchess-linux-x86-64/fastchess"
STOCKFISH="$ROOT/.tools/stockfish/stockfish-linux-x86-64-universal"
SPIKE="$ROOT/target/release/spike"

MODE="${1:-vs-stockfish}"

if [[ ! -x "$FASTCHESS" ]]; then
  echo "Missing fastchess at $FASTCHESS" >&2
  exit 1
fi
if [[ ! -x "$SPIKE" ]]; then
  echo "Missing spike binary at $SPIKE — run cargo build --release first" >&2
  exit 1
fi

CONCURRENCY="${CONCURRENCY:-4}"
OWN_BOOK="${OWN_BOOK:-false}"
OPENINGS="$ROOT/scripts/openings.epd"
OPENING_ARGS=()
if [[ -f "$OPENINGS" ]]; then
  OPENING_ARGS=(-openings file="$OPENINGS" format=epd order=random)
fi

case "$MODE" in
  vs-stockfish)
    ELO="${2:-1800}"
    GAMES="${3:-20}"
    TC="${4:-2+0.05}"
    THREADS="${5:-1}"
    echo "=== Running $GAMES games: Spike (t=$THREADS) vs Stockfish (UCI_Elo=$ELO) at TC=$TC (concurrency=$CONCURRENCY) ==="
    "$FASTCHESS" \
      -engine cmd="$SPIKE" name="Spike" option.Hash=32 option.Contempt=15 option.Threads="$THREADS" option.OwnBook="$OWN_BOOK" \
      -engine cmd="$STOCKFISH" name="SF-$ELO" option.UCI_LimitStrength=true option.UCI_Elo="$ELO" option.Hash=32 \
      -each tc="$TC" \
      "${OPENING_ARGS[@]}" \
      -rounds "$((GAMES / 2))" -repeat \
      -concurrency "$CONCURRENCY" \
      -recover \
      -pgnout file="$ROOT/gauntlet-sf-$ELO.pgn"
    ;;
  ab)
    CANDIDATE="${2:?Pass candidate binary path}"
    BASELINE="${3:?Pass baseline binary path}"
    GAMES="${4:-100}"
    TC="${5:-1+0.02}"
    echo "=== A/B Gauntlet ($GAMES games): Candidate vs Baseline at TC=$TC ==="
    "$FASTCHESS" \
      -engine cmd="$CANDIDATE" name="Candidate" option.Hash=32 option.OwnBook="$OWN_BOOK" \
      -engine cmd="$BASELINE" name="Baseline" option.Hash=32 option.OwnBook="$OWN_BOOK" \
      -each tc="$TC" \
      "${OPENING_ARGS[@]}" \
      -rounds "$((GAMES / 2))" -repeat \
      -concurrency "$CONCURRENCY" \
      -recover \
      -sprt elo0=0 elo1=15 alpha=0.05 beta=0.05
    ;;
  *)
    echo "Usage:"
    echo "  $0 vs-stockfish [elo=1800] [games=20] [tc=2+0.05]"
    echo "  $0 ab <candidate_bin> <baseline_bin> [games=100] [tc=1+0.02]"
    exit 1
    ;;
esac
