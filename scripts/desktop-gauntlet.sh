#!/usr/bin/env bash
set -euo pipefail

# Remote 24-core SPRT Gauntlet Hub runner on SSH host `desktop` (Windows -> WSL2 Debian).
#
# Usage:
#   ./scripts/desktop-gauntlet.sh ab <local_candidate_bin> <local_baseline_bin> [games=100] [tc=1.5+0.02] [concurrency=20]
#   ./scripts/desktop-gauntlet.sh vs-stockfish <local_bin> [elo=2700] [games=40] [tc=2+0.05] [threads=1] [evalfile=]
#
# Optional environment overrides:
#   DESKTOP_HOST=desktop     SSH host alias
#   WSL_DISTRO=Debian        WSL distribution name
#   HASH=32                  Hash size in MB per engine
#   CONCURRENCY=<n>          Override concurrency (for vs-stockfish defaults to max(1, 20/threads))
#   SPRT=1                   Enable/disable SPRT in ab mode (1=on, 0=off)
#   SPRT_ELO0=0              SPRT H0 elo bound (ab mode)
#   SPRT_ELO1=15             SPRT H1 elo bound (ab mode)
#   OWN_BOOK=false           UCI OwnBook option for Spike (false for clean EPD SPRT, true for fortress startpos tests)
#   USE_OPENINGS=1           Set to 0 to play from standard startpos (for testing OwnBook fortress!)
#   CANDIDATE_EVALFILE=      Optional .nnue file for Candidate in ab mode
#   BASELINE_EVALFILE=       Optional .nnue file for Baseline in ab mode

DESKTOP_HOST="${DESKTOP_HOST:-desktop}"
WSL_DISTRO="${WSL_DISTRO:-Debian}"
HASH="${HASH:-32}"
SPRT="${SPRT:-1}"
SPRT_ELO0="${SPRT_ELO0:-0}"
SPRT_ELO1="${SPRT_ELO1:-15}"
OWN_BOOK="${OWN_BOOK:-false}"
USE_OPENINGS="${USE_OPENINGS:-1}"

usage() {
  cat >&2 <<EOF
Usage:
  $0 ab <local_candidate_bin> <local_baseline_bin> [games=100] [tc=1.5+0.02] [concurrency=20]
  $0 vs-stockfish <local_bin> [elo=2700] [games=40] [tc=2+0.05] [threads=1] [evalfile=]
EOF
  exit 1
}

# Upload a local file into ~/spike-lab/<remote_name> on desktop WSL atomically via stdin.
# Uses only fixed safe filenames in the ssh command so Windows cmd.exe never sees dynamic args.
upload_to_lab() {
  local local_path="$1"
  local remote_name="$2"
  local make_exec="${3:-0}"

  if [[ ! -f "$local_path" ]]; then
    echo "Error: local file not found: $local_path" >&2
    exit 1
  fi

  local tmp_name=".tmp_${remote_name}"
  if [[ "$make_exec" == "1" ]]; then
    ssh -o BatchMode=yes "$DESKTOP_HOST" \
      "wsl -d $WSL_DISTRO -- bash -c \"mkdir -p ~/spike-lab && cat > ~/spike-lab/${tmp_name} && chmod +x ~/spike-lab/${tmp_name} && mv -f ~/spike-lab/${tmp_name} ~/spike-lab/${remote_name}\"" \
      < "$local_path"
  else
    ssh -o BatchMode=yes "$DESKTOP_HOST" \
      "wsl -d $WSL_DISTRO -- bash -c \"mkdir -p ~/spike-lab && cat > ~/spike-lab/${tmp_name} && mv -f ~/spike-lab/${tmp_name} ~/spike-lab/${remote_name}\"" \
      < "$local_path"
  fi
}

MODE="${1:-}"
[[ -n "$MODE" ]] || usage

case "$MODE" in
  ab)
    [[ $# -ge 3 ]] || usage
    CANDIDATE_BIN="$2"
    BASELINE_BIN="$3"
    GAMES="${4:-100}"
    TC="${5:-1.5+0.02}"
    CONCURRENCY="${6:-20}"

    if (( GAMES < 2 )); then
      echo "Error: games must be >= 2 (got $GAMES)" >&2
      exit 1
    fi
    ROUNDS=$(( (GAMES + 1) / 2 ))

    echo "=== Uploading binaries to ${DESKTOP_HOST}:~/spike-lab ==="
    echo "  Candidate: $CANDIDATE_BIN"
    upload_to_lab "$CANDIDATE_BIN" "candidate" 1
    echo "  Baseline:  $BASELINE_BIN"
    upload_to_lab "$BASELINE_BIN" "baseline" 1

    USE_CAND_EVAL=0
    if [[ -n "${CANDIDATE_EVALFILE:-}" ]]; then
      echo "  Candidate EvalFile: $CANDIDATE_EVALFILE"
      upload_to_lab "$CANDIDATE_EVALFILE" "candidate.nnue" 0
      USE_CAND_EVAL=1
    fi
    USE_BASE_EVAL=0
    if [[ -n "${BASELINE_EVALFILE:-}" ]]; then
      echo "  Baseline EvalFile:  $BASELINE_EVALFILE"
      upload_to_lab "$BASELINE_EVALFILE" "baseline.nnue" 0
      USE_BASE_EVAL=1
    fi

    echo "=== Running $((ROUNDS * 2))-game A/B on ${DESKTOP_HOST} (TC=${TC}, concurrency=${CONCURRENCY}, hash=${HASH}MB) ==="
    {
      printf 'ROUNDS=%q\n' "$ROUNDS"
      printf 'TC=%q\n' "$TC"
      printf 'CONCURRENCY=%q\n' "$CONCURRENCY"
      printf 'HASH=%q\n' "$HASH"
      printf 'SPRT=%q\n' "$SPRT"
      printf 'SPRT_ELO0=%q\n' "$SPRT_ELO0"
      printf 'SPRT_ELO1=%q\n' "$SPRT_ELO1"
      printf 'USE_CAND_EVAL=%q\n' "$USE_CAND_EVAL"
      printf 'USE_BASE_EVAL=%q\n' "$USE_BASE_EVAL"
      printf 'OWN_BOOK=%q\n' "$OWN_BOOK"
      printf 'USE_OPENINGS=%q\n' "$USE_OPENINGS"
      cat <<'REMOTE_EOF'
set -euo pipefail
LAB="$HOME/spike-lab"

if [[ ! -x "$LAB/fastchess" ]]; then
  echo "Error: missing $LAB/fastchess on remote host" >&2
  exit 1
fi

CAND_ARGS=(-engine cmd="$LAB/candidate" name="Candidate" option.Hash="$HASH" option.OwnBook="$OWN_BOOK")
if [[ "$USE_CAND_EVAL" == "1" ]]; then
  CAND_ARGS+=(option.EvalFile="$LAB/candidate.nnue")
fi

BASE_ARGS=(-engine cmd="$LAB/baseline" name="Baseline" option.Hash="$HASH" option.OwnBook="$OWN_BOOK")
if [[ "$USE_BASE_EVAL" == "1" ]]; then
  BASE_ARGS+=(option.EvalFile="$LAB/baseline.nnue")
fi

OPENING_ARGS=()
if [[ "$USE_OPENINGS" == "1" && -f "$LAB/openings.epd" ]]; then
  OPENING_ARGS=(-openings file="$LAB/openings.epd" format=epd order=random)
fi

SPRT_ARGS=()
if [[ "$SPRT" == "1" ]]; then
  SPRT_ARGS=(-sprt elo0="$SPRT_ELO0" elo1="$SPRT_ELO1" alpha=0.05 beta=0.05)
fi

"$LAB/fastchess" \
  "${CAND_ARGS[@]}" \
  "${BASE_ARGS[@]}" \
  -each tc="$TC" \
  "${OPENING_ARGS[@]}" \
  -rounds "$ROUNDS" -repeat \
  -concurrency "$CONCURRENCY" \
  -recover \
  "${SPRT_ARGS[@]}" \
  -pgnout file="$LAB/last-ab.pgn"
REMOTE_EOF
    } | ssh -o BatchMode=yes "$DESKTOP_HOST" "wsl -d $WSL_DISTRO -- bash -s"
    ;;

  vs-stockfish)
    [[ $# -ge 2 ]] || usage
    LOCAL_BIN="$2"
    ELO="${3:-2700}"
    GAMES="${4:-40}"
    TC="${5:-2+0.05}"
    THREADS="${6:-1}"
    EVALFILE="${7:-}"

    if (( GAMES < 2 )); then
      echo "Error: games must be >= 2 (got $GAMES)" >&2
      exit 1
    fi
    if (( THREADS < 1 )); then
      echo "Error: threads must be >= 1 (got $THREADS)" >&2
      exit 1
    fi
    ROUNDS=$(( (GAMES + 1) / 2 ))

    if [[ -n "${CONCURRENCY:-}" ]]; then
      RUN_CONCURRENCY="$CONCURRENCY"
    else
      RUN_CONCURRENCY=$(( 20 / THREADS ))
      if (( RUN_CONCURRENCY < 1 )); then
        RUN_CONCURRENCY=1
      fi
    fi

    echo "=== Uploading Spike binary to ${DESKTOP_HOST}:~/spike-lab ==="
    echo "  Spike: $LOCAL_BIN"
    upload_to_lab "$LOCAL_BIN" "spike-test" 1

    USE_EVAL=0
    if [[ -n "$EVALFILE" ]]; then
      echo "  EvalFile: $EVALFILE -> ~/spike-lab/eval.nnue"
      upload_to_lab "$EVALFILE" "eval.nnue" 0
      USE_EVAL=1
    fi

    echo "=== Running $((ROUNDS * 2))-game match on ${DESKTOP_HOST}: Spike (t=${THREADS}) vs SF-${ELO} (TC=${TC}, concurrency=${RUN_CONCURRENCY}, hash=${HASH}MB) ==="
    {
      printf 'ELO=%q\n' "$ELO"
      printf 'ROUNDS=%q\n' "$ROUNDS"
      printf 'TC=%q\n' "$TC"
      printf 'THREADS=%q\n' "$THREADS"
      printf 'CONCURRENCY=%q\n' "$RUN_CONCURRENCY"
      printf 'HASH=%q\n' "$HASH"
      printf 'USE_EVAL=%q\n' "$USE_EVAL"
      printf 'OWN_BOOK=%q\n' "$OWN_BOOK"
      printf 'USE_OPENINGS=%q\n' "$USE_OPENINGS"
      cat <<'REMOTE_EOF'
set -euo pipefail
LAB="$HOME/spike-lab"

if [[ ! -x "$LAB/fastchess" ]]; then
  echo "Error: missing $LAB/fastchess on remote host" >&2
  exit 1
fi
if [[ ! -x "$LAB/stockfish-linux-x86-64-universal" ]]; then
  echo "Error: missing $LAB/stockfish-linux-x86-64-universal on remote host" >&2
  exit 1
fi

SPIKE_ARGS=(
  -engine
  cmd="$LAB/spike-test"
  name="Spike"
  option.Hash="$HASH"
  option.Contempt=15
  option.Threads="$THREADS"
  option.OwnBook="$OWN_BOOK"
)
if [[ "$USE_EVAL" == "1" ]]; then
  SPIKE_ARGS+=(option.EvalFile="$LAB/eval.nnue")
fi

SF_ARGS=(
  -engine
  cmd="$LAB/stockfish-linux-x86-64-universal"
  name="SF-$ELO"
  option.Hash="$HASH"
)
if [[ "$ELO" != "max" && "$ELO" != "full" ]]; then
  SF_ARGS+=(option.UCI_LimitStrength=true option.UCI_Elo="$ELO")
fi

OPENING_ARGS=()
if [[ "$USE_OPENINGS" == "1" && -f "$LAB/openings.epd" ]]; then
  OPENING_ARGS=(-openings file="$LAB/openings.epd" format=epd order=random)
fi

"$LAB/fastchess" \
  "${SPIKE_ARGS[@]}" \
  "${SF_ARGS[@]}" \
  -each tc="$TC" \
  "${OPENING_ARGS[@]}" \
  -rounds "$ROUNDS" -repeat \
  -concurrency "$CONCURRENCY" \
  -recover \
  -pgnout file="$LAB/last-sf-${ELO}.pgn"
REMOTE_EOF
    } | ssh -o BatchMode=yes "$DESKTOP_HOST" "wsl -d $WSL_DISTRO -- bash -s"
    ;;

  *)
    usage
    ;;
esac
