#!/usr/bin/env bash
set -euo pipefail

# Distributed self-play datagen across local + acemagic (16T) + kamrui (16T) = 36+ AVX2/BMI2 threads!
# Usage: ./scripts/cluster-datagen.sh [games_per_node=10000] [nodes_per_move=5000] [out_dir=train/data]

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$ROOT/target/release/spike"
GAMES_REMOTE="${1:-10000}"
NODES="${2:-5000}"
OUT_DIR="${3:-$ROOT/train/data}"
GAMES_LOCAL="$((GAMES_REMOTE / 3))"

mkdir -p "$OUT_DIR"

if [[ ! -x "$BIN" ]]; then
  echo "Missing binary at $BIN — run ./scripts/pgo-build.sh x86-64-v3 first" >&2
  exit 1
fi

echo "=== Deploying Spike binary to acemagic & kamrui WSL ==="
for h in acemagic kamrui; do
  ssh -o BatchMode=yes "$h" 'wsl -d Ubuntu-24.04 -- bash -lc "mkdir -p ~/spike-worker && cat > ~/spike-worker/spike && chmod +x ~/spike-worker/spike"' < "$BIN"
  echo "  Deployed to $h"
done

TS="$(date +%Y%m%d_%H%M%S)"
echo "=== Launching 36-thread cluster datagen (acemagic:16T + kamrui:16T + local:4T) ==="

ssh -o BatchMode=yes acemagic "wsl -d Ubuntu-24.04 -- bash -lc '~/spike-worker/spike datagen --games $GAMES_REMOTE --threads 16 --nodes $NODES --seed 101 --out ~/spike-worker/shard_acemagic_$TS.txt'" \
  > "$OUT_DIR/log_acemagic_$TS.log" 2>&1 &
PID_ACE=$!

ssh -o BatchMode=yes kamrui "wsl -d Ubuntu-24.04 -- bash -lc '~/spike-worker/spike datagen --games $GAMES_REMOTE --threads 16 --nodes $NODES --seed 202 --out ~/spike-worker/shard_kamrui_$TS.txt'" \
  > "$OUT_DIR/log_kamrui_$TS.log" 2>&1 &
PID_KAM=$!

"$BIN" datagen --games "$GAMES_LOCAL" --threads 4 --nodes "$NODES" --seed 303 --out "$OUT_DIR/shard_local_$TS.txt" \
  > "$OUT_DIR/log_local_$TS.log" 2>&1 &
PID_LOC=$!

echo "Worker PIDs: acemagic=$PID_ACE kamrui=$PID_KAM local=$PID_LOC"
wait "$PID_LOC"
echo "Local finished: $(tail -n 1 "$OUT_DIR/log_local_$TS.log")"
wait "$PID_ACE"
echo "acemagic finished: $(tail -n 1 "$OUT_DIR/log_acemagic_$TS.log")"
wait "$PID_KAM"
echo "kamrui finished: $(tail -n 1 "$OUT_DIR/log_kamrui_$TS.log")"

echo "=== Pulling shards from acemagic & kamrui ==="
ssh -o BatchMode=yes acemagic "wsl -d Ubuntu-24.04 -- bash -lc 'cat ~/spike-worker/shard_acemagic_$TS.txt'" > "$OUT_DIR/shard_acemagic_$TS.txt"
ssh -o BatchMode=yes kamrui "wsl -d Ubuntu-24.04 -- bash -lc 'cat ~/spike-worker/shard_kamrui_$TS.txt'" > "$OUT_DIR/shard_kamrui_$TS.txt"

MERGED="$OUT_DIR/selfplay_cluster_$TS.txt"
cat "$OUT_DIR/shard_local_$TS.txt" "$OUT_DIR/shard_acemagic_$TS.txt" "$OUT_DIR/shard_kamrui_$TS.txt" > "$MERGED"
LINES="$(wc -l < "$MERGED")"
echo "=== DONE! Merged $LINES pure self-play positions -> $MERGED ==="
