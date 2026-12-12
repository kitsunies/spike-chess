#!/usr/bin/env bash
# One-command GPU/CPU NNUE training + verification launcher for Spike.
# Designed for rented CUDA boxes (RunPod / Vast.ai / Lambda) or local runs.
#
# Examples:
#   ./train/run_gpu.sh train/data/positions.txt
#   ./train/run_gpu.sh --data "train/data/*.txt" --out spike.nnue --epochs 25 --lr 1e-3
#   EPOCHS=40 BATCH_SIZE=16384 ./train/run_gpu.sh train/data/positions.txt

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

DATA_PATH="${DATA_PATH:-}"
OUT_PATH="${OUT_PATH:-$REPO_ROOT/spike.nnue}"
EPOCHS="${EPOCHS:-20}"
BATCH_SIZE="${BATCH_SIZE:-}"
LR="${LR:-1e-3}"
MIN_LR="${MIN_LR:-1e-5}"
WDL_LAMBDA="${WDL_LAMBDA:-0.5}"
VAL_SPLIT="${VAL_SPLIT:-0.05}"
AMP="${AMP:-auto}"
MAX_SAMPLES="${MAX_SAMPLES:-0}"
RESUME="${RESUME:-}"
EXTRA_ARGS=()

usage() {
    cat <<EOF
Usage: $(basename "$0") [DATA_PATH] [options]

Options:
  --data <path|glob>     Training data file(s): "<FEN> | <cp_white_pov> | <wdl_white_pov>"
  --out <path>           Output .nnue binary path (default: $OUT_PATH)
  --epochs <N>           Training epochs (default: $EPOCHS)
  --batch-size <N>       Mini-batch size (default: 16384 on CUDA, 4096 on CPU)
  --lr <float>           Initial learning rate (default: $LR)
  --min-lr <float>       Cosine minimum learning rate (default: $MIN_LR)
  --wdl-lambda <float>   WDL blend weight 0..1 (default: $WDL_LAMBDA)
  --val-split <float>    Validation split fraction (default: $VAL_SPLIT)
  --amp <mode>           auto | bf16 | fp16 | off (default: $AMP)
  --max-samples <N>      Cap loaded positions, 0 = all (default: $MAX_SAMPLES)
  --resume <ckpt.pt>     Resume from a saved checkpoint
  -h, --help             Show this help message

Any additional flags are forwarded directly to train/train_nnue.py.
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -h|--help)
            usage
            exit 0
            ;;
        --data)
            DATA_PATH="$2"
            shift 2
            ;;
        --out)
            OUT_PATH="$2"
            shift 2
            ;;
        --epochs)
            EPOCHS="$2"
            shift 2
            ;;
        --batch-size)
            BATCH_SIZE="$2"
            shift 2
            ;;
        --lr)
            LR="$2"
            shift 2
            ;;
        --min-lr)
            MIN_LR="$2"
            shift 2
            ;;
        --wdl-lambda)
            WDL_LAMBDA="$2"
            shift 2
            ;;
        --val-split)
            VAL_SPLIT="$2"
            shift 2
            ;;
        --amp)
            AMP="$2"
            shift 2
            ;;
        --max-samples)
            MAX_SAMPLES="$2"
            shift 2
            ;;
        --resume)
            RESUME="$2"
            shift 2
            ;;
        -*)
            EXTRA_ARGS+=("$1")
            shift
            ;;
        *)
            if [[ -z "$DATA_PATH" ]]; then
                DATA_PATH="$1"
            else
                EXTRA_ARGS+=("$1")
            fi
            shift
            ;;
    esac
done

if [[ -z "$DATA_PATH" ]]; then
    if [[ -f "$REPO_ROOT/train/data/positions.txt" ]]; then
        DATA_PATH="$REPO_ROOT/train/data/positions.txt"
    else
        echo "[ERROR] No training data specified and default train/data/positions.txt not found." >&2
        echo "        Pass --data <path/to/positions.txt> (format: <FEN> | <eval_cp> | <wdl>)." >&2
        usage >&2
        exit 1
    fi
fi

echo "============================================================"
echo " Spike NNUE GPU Trainer & Verifier"
echo "============================================================"

# 1. Check GPU via nvidia-smi
HAS_CUDA=0
if command -v nvidia-smi >/dev/null 2>&1 && nvidia-smi >/dev/null 2>&1; then
    HAS_CUDA=1
    echo "[GPU] Detected NVIDIA GPU:"
    nvidia-smi --query-gpu=name,memory.total,driver_version --format=csv,noheader | sed 's/^/      /'
else
    echo "[CPU] nvidia-smi unavailable or no CUDA GPU detected; running on CPU."
fi

if [[ -z "$BATCH_SIZE" ]]; then
    if [[ "$HAS_CUDA" -eq 1 ]]; then
        BATCH_SIZE=16384
    else
        BATCH_SIZE=4096
    fi
fi

# 2. Check Python and install missing deps (without clobbering preinstalled CUDA PyTorch)
PYTHON_BIN="${PYTHON_BIN:-python3}"
if ! command -v "$PYTHON_BIN" >/dev/null 2>&1; then
    echo "[ERROR] python3 not found in PATH." >&2
    exit 1
fi

MISSING_PKGS=()
"$PYTHON_BIN" -c "import numpy" >/dev/null 2>&1 || MISSING_PKGS+=("numpy")
"$PYTHON_BIN" -c "import torch" >/dev/null 2>&1 || MISSING_PKGS+=("torch")

if [[ ${#MISSING_PKGS[@]} -gt 0 ]]; then
    echo "[DEPS] Installing missing Python package(s): ${MISSING_PKGS[*]}"
    "$PYTHON_BIN" -m pip install --upgrade pip >/dev/null 2>&1 || true
    "$PYTHON_BIN" -m pip install --no-cache-dir "${MISSING_PKGS[@]}"
fi

"$PYTHON_BIN" -c "import torch, numpy; print(f'[ENV] Python {__import__(\"sys\").version.split()[0]} | PyTorch {torch.__version__} | CUDA available: {torch.cuda.is_available()} | NumPy {numpy.__version__}')"

# 3. Run training
CMD=(
    "$PYTHON_BIN" "$SCRIPT_DIR/train_nnue.py"
    --data "$DATA_PATH"
    --out "$OUT_PATH"
    --epochs "$EPOCHS"
    --batch-size "$BATCH_SIZE"
    --lr "$LR"
    --min-lr "$MIN_LR"
    --wdl-lambda "$WDL_LAMBDA"
    --val-split "$VAL_SPLIT"
    --amp "$AMP"
    --max-samples "$MAX_SAMPLES"
)

if [[ -n "$RESUME" ]]; then
    CMD+=(--resume "$RESUME")
fi

if [[ ${#EXTRA_ARGS[@]} -gt 0 ]]; then
    CMD+=("${EXTRA_ARGS[@]}")
fi

echo ""
echo "[TRAIN] Running: ${CMD[*]}"
echo ""
"${CMD[@]}"

# 4. Verify exported .nnue binary (stdlib-only + optional Rust engine cross-check)
echo ""
echo "[VERIFY] Checking exported NNUE binary..."
VERIFY_CMD=("$PYTHON_BIN" "$SCRIPT_DIR/verify_nnue.py" --file "$OUT_PATH")
if [[ -x "$REPO_ROOT/target/release/spike" ]]; then
    VERIFY_CMD+=(--engine "$REPO_ROOT/target/release/spike")
fi
"${VERIFY_CMD[@]}"

echo ""
echo "============================================================"
echo " Done! Verified NNUE ready at: $OUT_PATH"
echo " Load in Spike UCI with:"
echo "   setoption name EvalFile value $OUT_PATH"
echo "============================================================"
