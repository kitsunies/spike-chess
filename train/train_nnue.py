#!/usr/bin/env python3
"""
Fast GPU/CPU trainer for Spike's Multi-Bucket Perspective Quantized NNUE:
    (768 -> 512)x2 -> 8 Output Buckets with SCReLU activation.

Architecture & quantization match `src/nnue.rs` byte-for-byte:
  - INPUT_SIZE     = 768  (2 relative colors * 6 pieces * 64 squares)
  - HIDDEN_SIZE    = 512
  - OUTPUT_BUCKETS = 8    (output_bucket(pc) = min(max(pc - 2, 0) // 4, 7))
  - QA = 255, QB = 64, SCALE = 400
  - Activation: SCReLU(x) = clamp(x, 0, 1)^2
  - Binary layout (little-endian i16):
      1. ft_weights[768][512]          (393,216 i16 = 786,432 bytes)
      2. ft_bias[512]                  (    512 i16 =   1,024 bytes)
      3. For each bucket b in 0..8:
           out_weights[b][0][512]      (    512 i16 =   1,024 bytes, STM / us)
           out_weights[b][1][512]      (    512 i16 =   1,024 bytes, NSTM / them)
           out_bias[b]                 (      1 i16 =       2 bytes)
      Total = 401,928 i16 = 803,856 bytes.

Expected training data format (plain text, one position per line):
    <FEN> | <eval_cp_white_pov> | <wdl_white_pov>
where wdl_white_pov is 1.0 (White win), 0.5 (draw), or 0.0 (Black win).

Usage:
    python3 train/train_nnue.py --data train/data/positions.txt --out spike.nnue --epochs 20
"""

from __future__ import annotations

import argparse
import glob
import math
import os
import struct
import time
from typing import List, Optional, Tuple

import numpy as np
import torch
import torch.nn as nn

INPUT_SIZE = 768
HIDDEN_SIZE = 512
OUTPUT_BUCKETS = 8
QA = 255
QB = 64
SCALE = 400.0

PAYLOAD_I16_COUNT = (
    INPUT_SIZE * HIDDEN_SIZE + HIDDEN_SIZE + OUTPUT_BUCKETS * (2 * HIDDEN_SIZE + 1)
)  # 401,928
PAYLOAD_BYTES = PAYLOAD_I16_COUNT * 2  # 803,856

# Clamping weights to [-1.98, 1.98] guarantees:
# - ft_w in [-505, 505]: sum of 32 pieces + bias stays well within i16 [-32768, 32767]
# - out_w in [-127, 127]: AVX2 _mm256_mullo_epi16(clamped[0..255], out_w) <= 32,385 <= 32,767
# - out_b in [-32314, 32314]: fits cleanly in i16
WEIGHT_CLAMP = 1.98
MAX_PIECES_DEFAULT = 32

PIECE_MAP = {
    "P": (0, 0), "N": (0, 1), "B": (0, 2), "R": (0, 3), "Q": (0, 4), "K": (0, 5),
    "p": (1, 0), "n": (1, 1), "b": (1, 2), "r": (1, 3), "q": (1, 4), "k": (1, 5),
}


def fen_to_us_features(fen: str) -> Tuple[int, List[int]]:
    """Parse a FEN and return (stm, us_feature_indices) matching src/nnue.rs."""
    parts = fen.split()
    board_str, stm_str = parts[0], parts[1]
    stm = 0 if stm_str == "w" else 1
    us_feats: List[int] = []
    rank, file = 7, 0
    for ch in board_str:
        if ch == "/":
            rank -= 1
            file = 0
        elif "1" <= ch <= "8":
            file += ord(ch) - 48
        else:
            c, p = PIECE_MAP[ch]
            sq = rank * 8 + file
            rel_c = 0 if c == stm else 1
            rel_sq = sq if stm == 0 else (sq ^ 56)
            us_feats.append(rel_c * 384 + p * 64 + rel_sq)
            file += 1
    return stm, us_feats


def output_bucket(piece_count: int) -> int:
    """Material-phase output bucket matching src/nnue.rs::output_bucket."""
    return min(max(piece_count - 2, 0) // 4, OUTPUT_BUCKETS - 1)


def compute_buckets_from_indices(us_idx: torch.Tensor) -> torch.Tensor:
    """Compute material-phase output bucket in [0, OUTPUT_BUCKETS - 1] from padded us_idx."""
    piece_count = (us_idx != INPUT_SIZE).sum(dim=1)
    clamped = torch.clamp(piece_count - 2, min=0)
    return torch.clamp(torch.div(clamped, 4, rounding_mode="floor"), max=OUTPUT_BUCKETS - 1).to(
        torch.long
    )


def flip_perspective_indices(us_idx: torch.Tensor) -> torch.Tensor:
    """
    Convert side-to-move ('us') feature indices to opponent ('them') feature indices.

    For any valid feature index f = rel_c * 384 + piece * 64 + rel_sq:
      - flipping perspective flips rel_c -> (1 - rel_c), i.e. +/- 384
      - flipping perspective mirrors square vertically: rel_sq -> rel_sq ^ 56
      - since 384 and piece*64 are multiples of 64, XOR 56 affects only rel_sq.
    Padding index INPUT_SIZE (768) is preserved unchanged.
    """
    is_pad = us_idx == INPUT_SIZE
    flipped = torch.where(us_idx < 384, us_idx + 384, us_idx - 384) ^ 56
    return torch.where(is_pad, us_idx, flipped)


def resolve_data_paths(patterns: List[str]) -> List[str]:
    paths: List[str] = []
    for pat in patterns:
        matched = sorted(glob.glob(pat))
        if matched:
            paths.extend(matched)
        elif os.path.exists(pat):
            paths.append(pat)
        else:
            raise FileNotFoundError(f"Training data path not found: {pat}")
    if not paths:
        raise FileNotFoundError("No training data files matched.")
    return paths


def load_dataset(
    paths: List[str],
    wdl_lambda: float = 0.5,
    eval_scale: float = SCALE,
    max_samples: int = 0,
    cp_clip: float = 10000.0,
) -> Tuple[np.ndarray, np.ndarray, np.ndarray]:
    """
    Load plain-text datagen files into compact contiguous NumPy arrays:
      - us_indices: int16 array of shape (N, max_pieces), padded with INPUT_SIZE (768)
      - buckets:    uint8 array of shape (N,) in [0, OUTPUT_BUCKETS - 1]
      - targets:    float32 array of shape (N,) in [0, 1] from side-to-move POV
    """
    t0 = time.perf_counter()
    chunk_size = 262_144
    us_chunks: List[np.ndarray] = []
    bkt_chunks: List[np.ndarray] = []
    tgt_chunks: List[np.ndarray] = []

    max_pieces = MAX_PIECES_DEFAULT
    cur_us = np.full((chunk_size, max_pieces), INPUT_SIZE, dtype=np.int16)
    cur_bkt = np.empty(chunk_size, dtype=np.uint8)
    cur_tgt = np.empty(chunk_size, dtype=np.float32)
    cur_n = 0
    total_n = 0
    skipped = 0

    inv_scale = 1.0 / eval_scale

    for path in paths:
        with open(path, "r", encoding="utf-8") as f:
            for line in f:
                if max_samples and total_n >= max_samples:
                    break
                s = line.strip()
                if not s or s.startswith("#"):
                    continue
                parts = s.split("|")
                if len(parts) < 3:
                    skipped += 1
                    continue
                try:
                    stm, us_feats = fen_to_us_features(parts[0].strip())
                    cp = float(parts[1].strip())
                    wdl = float(parts[2].strip())
                except (KeyError, ValueError, IndexError):
                    skipped += 1
                    continue

                if not us_feats or not math.isfinite(cp) or not math.isfinite(wdl):
                    skipped += 1
                    continue

                if stm == 1:
                    cp = -cp
                    wdl = 1.0 - wdl

                cp = max(-cp_clip, min(cp_clip, cp))
                eval_prob = 1.0 / (1.0 + math.exp(-cp * inv_scale))
                target = (1.0 - wdl_lambda) * eval_prob + wdl_lambda * wdl

                n_feats = len(us_feats)
                if n_feats > max_pieces:
                    # Handle unusually dense non-standard FENs cleanly
                    new_width = n_feats
                    expanded = np.full((chunk_size, new_width), INPUT_SIZE, dtype=np.int16)
                    expanded[:, :max_pieces] = cur_us
                    cur_us = expanded
                    for idx, ch in enumerate(us_chunks):
                        e_ch = np.full((ch.shape[0], new_width), INPUT_SIZE, dtype=np.int16)
                        e_ch[:, : ch.shape[1]] = ch
                        us_chunks[idx] = e_ch
                    max_pieces = new_width

                cur_us[cur_n, :n_feats] = us_feats
                cur_bkt[cur_n] = output_bucket(n_feats)
                cur_tgt[cur_n] = target
                cur_n += 1
                total_n += 1

                if cur_n == chunk_size:
                    us_chunks.append(cur_us)
                    bkt_chunks.append(cur_bkt)
                    tgt_chunks.append(cur_tgt)
                    cur_us = np.full((chunk_size, max_pieces), INPUT_SIZE, dtype=np.int16)
                    cur_bkt = np.empty(chunk_size, dtype=np.uint8)
                    cur_tgt = np.empty(chunk_size, dtype=np.float32)
                    cur_n = 0

        if max_samples and total_n >= max_samples:
            break

    if cur_n > 0:
        us_chunks.append(cur_us[:cur_n])
        bkt_chunks.append(cur_bkt[:cur_n])
        tgt_chunks.append(cur_tgt[:cur_n])

    if total_n == 0:
        raise ValueError(f"Loaded 0 valid positions from {paths} (skipped={skipped}).")

    us_all = np.concatenate(us_chunks, axis=0) if len(us_chunks) > 1 else us_chunks[0]
    bkt_all = np.concatenate(bkt_chunks, axis=0) if len(bkt_chunks) > 1 else bkt_chunks[0]
    tgt_all = np.concatenate(tgt_chunks, axis=0) if len(tgt_chunks) > 1 else tgt_chunks[0]

    dt = time.perf_counter() - t0
    mem_mb = (us_all.nbytes + bkt_all.nbytes + tgt_all.nbytes) / (1024 * 1024)
    bkt_counts = np.bincount(bkt_all, minlength=OUTPUT_BUCKETS)
    bkt_str = " ".join(f"b{b}:{int(c):,}" for b, c in enumerate(bkt_counts))
    print(
        f"Loaded {total_n:,} positions from {len(paths)} file(s) in {dt:.2f}s "
        f"(skipped {skipped:,}, RAM {mem_mb:.1f} MB, width={us_all.shape[1]})"
    )
    print(f"Bucket distribution: {bkt_str}")
    return us_all, bkt_all, tgt_all


class SpikeNNUE(nn.Module):
    """
    Multi-Bucket Perspective NNUE using sparse EmbeddingBag feature transformer:
        (768 -> 512)x2 -> 8 Output Buckets with SCReLU activation.

    Mathematically identical to nn.Linear(768, 512) on multi-hot vectors,
    but ~10x faster on GPU and CPU by avoiding dense 768-float zero tensors.
    """

    def __init__(self):
        super().__init__()
        # Extra row at index INPUT_SIZE (768) acts as zero-valued padding entry.
        self.ft = nn.EmbeddingBag(
            num_embeddings=INPUT_SIZE + 1,
            embedding_dim=HIDDEN_SIZE,
            mode="sum",
            padding_idx=INPUT_SIZE,
            sparse=False,
        )
        self.ft_bias = nn.Parameter(torch.zeros(HIDDEN_SIZE))
        # Output layer: weight shape (OUTPUT_BUCKETS, 2 * HIDDEN_SIZE), bias shape (OUTPUT_BUCKETS,)
        # Row b holds [out_weights[b][0][0..512] (STM/us), out_weights[b][1][0..512] (NSTM/them)].
        self.out = nn.Linear(HIDDEN_SIZE * 2, OUTPUT_BUCKETS)
        self._init_weights()

    def _init_weights(self) -> None:
        with torch.no_grad():
            # Sparse chess positions have ~20-32 active features; 1/sqrt(INPUT_SIZE) keeps
            # initial accumulators well-conditioned inside [0, 1] for SCReLU.
            nn.init.normal_(self.ft.weight[:INPUT_SIZE], mean=0.0, std=1.0 / math.sqrt(INPUT_SIZE))
            self.ft.weight[INPUT_SIZE].zero_()
            self.ft_bias.zero_()
            nn.init.normal_(self.out.weight, mean=0.0, std=1.0 / math.sqrt(HIDDEN_SIZE * 2))
            self.out.bias.zero_()

    def forward_logits(
        self,
        us_idx: torch.Tensor,
        them_idx: Optional[torch.Tensor] = None,
        buckets: Optional[torch.Tensor] = None,
    ) -> torch.Tensor:
        if them_idx is None:
            them_idx = flip_perspective_indices(us_idx)
        if buckets is None:
            buckets = compute_buckets_from_indices(us_idx)
        us_h = torch.clamp(self.ft(us_idx) + self.ft_bias, 0.0, 1.0).square()
        them_h = torch.clamp(self.ft(them_idx) + self.ft_bias, 0.0, 1.0).square()
        h = torch.cat([us_h, them_h], dim=1)
        all_logits = self.out(h)
        return all_logits.gather(1, buckets.unsqueeze(1)).squeeze(1)

    def forward(
        self,
        us_idx: torch.Tensor,
        them_idx: Optional[torch.Tensor] = None,
        buckets: Optional[torch.Tensor] = None,
    ) -> torch.Tensor:
        return torch.sigmoid(self.forward_logits(us_idx, them_idx, buckets).float())

    @torch.no_grad()
    def clamp_weights_(self) -> None:
        self.ft.weight[:INPUT_SIZE].clamp_(-WEIGHT_CLAMP, WEIGHT_CLAMP)
        self.ft.weight[INPUT_SIZE].zero_()
        self.ft_bias.clamp_(-WEIGHT_CLAMP, WEIGHT_CLAMP)
        self.out.weight.clamp_(-WEIGHT_CLAMP, WEIGHT_CLAMP)
        self.out.bias.clamp_(-WEIGHT_CLAMP, WEIGHT_CLAMP)


class TensorBatcher:
    """
    Zero-overhead vectorized batch iterator over contiguous feature/bucket/target tensors.
    Avoids Python per-sample DataLoader collation overhead on large GPU batches.
    """

    def __init__(
        self,
        us: torch.Tensor,
        buckets: torch.Tensor,
        targets: torch.Tensor,
        batch_size: int,
        device: torch.device,
        shuffle: bool = False,
        preload_gpu: bool = False,
    ):
        self.batch_size = batch_size
        self.device = device
        self.shuffle = shuffle
        self.n = us.shape[0]
        self.on_device = preload_gpu and device.type == "cuda"

        if self.on_device:
            self.us = us.to(device, non_blocking=True)
            self.buckets = buckets.to(device, non_blocking=True)
            self.targets = targets.to(device, non_blocking=True)
        elif device.type == "cuda":
            self.us = us.pin_memory()
            self.buckets = buckets.pin_memory()
            self.targets = targets.pin_memory()
        else:
            self.us = us
            self.buckets = buckets
            self.targets = targets

    def __len__(self) -> int:
        return (self.n + self.batch_size - 1) // self.batch_size

    def __iter__(self):
        if self.shuffle:
            perm_dev = self.device if self.on_device else torch.device("cpu")
            perm = torch.randperm(self.n, device=perm_dev)
            for start in range(0, self.n, self.batch_size):
                idx = perm[start : start + self.batch_size]
                if self.on_device:
                    yield (
                        self.us[idx].to(torch.int32),
                        self.buckets[idx].to(torch.long),
                        self.targets[idx],
                    )
                else:
                    us_b = self.us[idx].to(self.device, dtype=torch.int32, non_blocking=True)
                    bkt_b = self.buckets[idx].to(self.device, dtype=torch.long, non_blocking=True)
                    tgt_b = self.targets[idx].to(self.device, non_blocking=True)
                    yield us_b, bkt_b, tgt_b
        else:
            for start in range(0, self.n, self.batch_size):
                end = min(start + self.batch_size, self.n)
                if self.on_device:
                    yield (
                        self.us[start:end].to(torch.int32),
                        self.buckets[start:end].to(torch.long),
                        self.targets[start:end],
                    )
                else:
                    us_b = self.us[start:end].to(self.device, dtype=torch.int32, non_blocking=True)
                    bkt_b = self.buckets[start:end].to(
                        self.device, dtype=torch.long, non_blocking=True
                    )
                    tgt_b = self.targets[start:end].to(self.device, non_blocking=True)
                    yield us_b, bkt_b, tgt_b


def resolve_amp_dtype(amp_mode: str, device: torch.device) -> Optional[torch.dtype]:
    if device.type != "cuda" or amp_mode == "off":
        return None
    if amp_mode == "bf16":
        if torch.cuda.is_bf16_supported():
            return torch.bfloat16
        print("Warning: bf16 requested but not supported on this GPU; falling back to fp16.")
        return torch.float16
    if amp_mode == "fp16":
        return torch.float16
    # auto
    return torch.bfloat16 if torch.cuda.is_bf16_supported() else torch.float16


def should_preload_gpu(
    us_np: np.ndarray,
    bkt_np: np.ndarray,
    tgt_np: np.ndarray,
    device: torch.device,
    mode: str,
) -> bool:
    if device.type != "cuda" or mode == "off":
        return False
    if mode == "on":
        return True
    # auto: preload to VRAM if dataset takes < 30% of free GPU memory
    try:
        free_bytes, _ = torch.cuda.mem_get_info(device)
        data_bytes = us_np.nbytes + bkt_np.nbytes + tgt_np.nbytes
        return data_bytes < int(free_bytes * 0.30)
    except Exception:
        return False


def export_quantized(model: SpikeNNUE, out_path: str) -> int:
    """
    Quantize and write Spike's binary NNUE file matching src/nnue.rs byte-for-byte.

    Layout (all little-endian i16):
      1. ft_weights[768][512]          (scaled by QA=255)
      2. ft_bias[512]                  (scaled by QA=255)
      3. For each bucket b in 0..8:
           out_weights[b][0][512]      (STM / us, scaled by QB=64, clipped to [-128, 127])
           out_weights[b][1][512]      (NSTM / them, scaled by QB=64, clipped to [-128, 127])
           out_bias[b]                 (1 i16, scaled by QA*QB=16320)
      Total = 401,928 i16 = 803,856 bytes.
    """
    ft_w = (
        (model.ft.weight[:INPUT_SIZE].detach().cpu().float().numpy() * QA)
        .round()
        .clip(-32767, 32767)
        .astype("<i2")
    )
    ft_b = (
        (model.ft_bias.detach().cpu().float().numpy() * QA)
        .round()
        .clip(-32767, 32767)
        .astype("<i2")
    )
    # Clip out_weights to [-128, 127] (|w| <= 128) so QA * out_w <= 255 * 128 = 32,640 <= 32,767
    # never wraps signed i16 inside AVX2 _mm256_mullo_epi16.
    out_w = (
        (
            model.out.weight.detach()
            .cpu()
            .float()
            .numpy()
            .reshape(OUTPUT_BUCKETS, 2, HIDDEN_SIZE)
            * QB
        )
        .round()
        .clip(-128, 127)
        .astype("<i2")
    )
    out_b = (
        (model.out.bias.detach().cpu().float().numpy() * (QA * QB))
        .round()
        .clip(-32767, 32767)
        .astype("<i2")
    )

    assert ft_w.shape == (INPUT_SIZE, HIDDEN_SIZE)
    assert ft_b.shape == (HIDDEN_SIZE,)
    assert out_w.shape == (OUTPUT_BUCKETS, 2, HIDDEN_SIZE)
    assert out_b.shape == (OUTPUT_BUCKETS,)

    out_dir = os.path.dirname(os.path.abspath(out_path))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)

    with open(out_path, "wb") as f:
        f.write(ft_w.tobytes(order="C"))
        f.write(ft_b.tobytes(order="C"))
        for b in range(OUTPUT_BUCKETS):
            f.write(out_w[b].tobytes(order="C"))
            f.write(struct.pack("<h", int(out_b[b])))

    written = os.path.getsize(out_path)
    assert written == PAYLOAD_BYTES, f"Expected {PAYLOAD_BYTES} bytes, wrote {written}"
    print(
        f"Exported quantized NNUE to {out_path} "
        f"({written:,} bytes = {PAYLOAD_I16_COUNT:,} i16, {OUTPUT_BUCKETS} buckets)"
    )
    return written


@torch.no_grad()
def evaluate_loss(
    model: SpikeNNUE,
    loader: TensorBatcher,
    amp_dtype: Optional[torch.dtype],
) -> float:
    model.eval()
    total_sq_err = 0.0
    total_count = 0
    use_amp = amp_dtype is not None
    for us_b, bkt_b, tgt_b in loader:
        with torch.amp.autocast(device_type=loader.device.type, dtype=amp_dtype, enabled=use_amp):
            logits = model.forward_logits(us_b, buckets=bkt_b)
        pred = torch.sigmoid(logits.float())
        err = pred - tgt_b
        total_sq_err += float((err * err).sum().item())
        total_count += tgt_b.shape[0]
    return total_sq_err / max(1, total_count)


def save_checkpoint(
    path: str,
    model: SpikeNNUE,
    optimizer: torch.optim.Optimizer,
    scheduler: torch.optim.lr_scheduler._LRScheduler,
    epoch: int,
    best_val_loss: float,
    args: argparse.Namespace,
) -> None:
    ckpt_dir = os.path.dirname(os.path.abspath(path))
    if ckpt_dir:
        os.makedirs(ckpt_dir, exist_ok=True)
    torch.save(
        {
            "epoch": epoch,
            "best_val_loss": best_val_loss,
            "model_state": model.state_dict(),
            "optimizer_state": optimizer.state_dict(),
            "scheduler_state": scheduler.state_dict(),
            "config": {
                "input_size": INPUT_SIZE,
                "hidden_size": HIDDEN_SIZE,
                "output_buckets": OUTPUT_BUCKETS,
                "qa": QA,
                "qb": QB,
                "scale": SCALE,
                "wdl_lambda": args.wdl_lambda,
            },
        },
        path,
    )


def build_arg_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        description="GPU/CPU EmbeddingBag NNUE trainer for Spike chess engine."
    )
    ap.add_argument(
        "--data",
        required=True,
        nargs="+",
        help="Path(s) or glob(s) to plain-text datagen file(s): <FEN> | <cp> | <wdl>",
    )
    ap.add_argument("--out", default="spike.nnue", help="Output quantized .nnue file path")
    ap.add_argument(
        "--checkpoint",
        default="",
        help="Best PyTorch checkpoint path (default: <out>.best.pt)",
    )
    ap.add_argument("--resume", default="", help="Resume training from a saved .pt checkpoint")
    ap.add_argument("--epochs", type=int, default=20, help="Number of training epochs")
    ap.add_argument(
        "--batch-size",
        type=int,
        default=16384,
        help="Mini-batch size (default: 16384; use 4096-16384 on GPU)",
    )
    ap.add_argument("--lr", type=float, default=1e-3, help="Initial peak learning rate")
    ap.add_argument("--min-lr", type=float, default=1e-5, help="Final cosine minimum LR")
    ap.add_argument("--weight-decay", type=float, default=1e-4, help="AdamW weight decay")
    ap.add_argument(
        "--wdl-lambda",
        type=float,
        default=0.5,
        help="Blend weight on game WDL vs sigmoid(cp/SCALE) (0.0=eval only, 1.0=WDL only)",
    )
    ap.add_argument("--val-split", type=float, default=0.05, help="Validation fraction (default: 0.05)")
    ap.add_argument("--max-samples", type=int, default=0, help="Optional cap on loaded positions (0=all)")
    ap.add_argument(
        "--amp",
        choices=["auto", "bf16", "fp16", "off"],
        default="auto",
        help="Mixed precision mode on CUDA (default: auto -> bf16 if supported else fp16)",
    )
    ap.add_argument(
        "--preload-gpu",
        choices=["auto", "on", "off"],
        default="auto",
        help="Cache dataset tensors in GPU VRAM when it fits (default: auto)",
    )
    ap.add_argument("--seed", type=int, default=42, help="Random seed")
    return ap


def main() -> None:
    args = build_arg_parser().parse_args()

    torch.manual_seed(args.seed)
    np.random.seed(args.seed)
    if torch.cuda.is_available():
        torch.cuda.manual_seed_all(args.seed)
        torch.backends.cuda.matmul.allow_tf32 = True

    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    amp_dtype = resolve_amp_dtype(args.amp, device)
    ckpt_path = args.checkpoint or f"{args.out}.best.pt"

    gpu_desc = torch.cuda.get_device_name(0) if device.type == "cuda" else "CPU"
    amp_desc = str(amp_dtype).replace("torch.", "") if amp_dtype is not None else "fp32"
    print(
        f"Arch: ({INPUT_SIZE}->{HIDDEN_SIZE})x2->{OUTPUT_BUCKETS} | "
        f"Device: {device} ({gpu_desc}) | Precision: {amp_desc} | Batch: {args.batch_size}"
    )

    paths = resolve_data_paths(args.data)
    us_np, bkt_np, tgt_np = load_dataset(
        paths,
        wdl_lambda=args.wdl_lambda,
        eval_scale=SCALE,
        max_samples=args.max_samples,
    )

    n_total = us_np.shape[0]
    rng = np.random.default_rng(args.seed)
    perm = rng.permutation(n_total)

    if args.val_split > 0.0 and n_total >= 2:
        n_val = max(1, int(round(n_total * args.val_split)))
        n_val = min(n_val, n_total - 1)
    else:
        n_val = 0
    n_train = n_total - n_val

    train_idx = perm[:n_train]
    val_idx = perm[n_train:]
    print(f"Split: {n_train:,} train / {n_val:,} val ({100.0 * n_val / n_total:.1f}% val)")

    preload = should_preload_gpu(us_np, bkt_np, tgt_np, device, args.preload_gpu)
    if device.type == "cuda":
        print(f"Dataset placement: {'GPU VRAM (preloaded)' if preload else 'Pinned CPU RAM'}")

    train_loader = TensorBatcher(
        torch.from_numpy(us_np[train_idx]),
        torch.from_numpy(bkt_np[train_idx]),
        torch.from_numpy(tgt_np[train_idx]),
        batch_size=args.batch_size,
        device=device,
        shuffle=True,
        preload_gpu=preload,
    )
    val_loader = (
        TensorBatcher(
            torch.from_numpy(us_np[val_idx]),
            torch.from_numpy(bkt_np[val_idx]),
            torch.from_numpy(tgt_np[val_idx]),
            batch_size=args.batch_size,
            device=device,
            shuffle=False,
            preload_gpu=preload,
        )
        if n_val > 0
        else None
    )

    # Free original unsplit numpy arrays
    del us_np, bkt_np, tgt_np

    model = SpikeNNUE().to(device)
    optimizer = torch.optim.AdamW(
        model.parameters(), lr=args.lr, weight_decay=args.weight_decay
    )
    scheduler = torch.optim.lr_scheduler.CosineAnnealingLR(
        optimizer, T_max=max(1, args.epochs), eta_min=args.min_lr
    )
    use_amp = amp_dtype is not None
    scaler = torch.amp.GradScaler(
        "cuda", enabled=(device.type == "cuda" and amp_dtype == torch.float16)
    )

    start_epoch = 1
    best_val_loss = float("inf")
    best_epoch = 0

    if args.resume:
        ckpt = torch.load(args.resume, map_location=device, weights_only=False)
        model.load_state_dict(ckpt["model_state"])
        if "optimizer_state" in ckpt:
            optimizer.load_state_dict(ckpt["optimizer_state"])
        if "scheduler_state" in ckpt:
            scheduler.load_state_dict(ckpt["scheduler_state"])
        start_epoch = int(ckpt.get("epoch", 0)) + 1
        best_val_loss = float(ckpt.get("best_val_loss", float("inf")))
        print(f"Resumed from {args.resume} at epoch {start_epoch} (best_val={best_val_loss:.6f})")

    train_start = time.perf_counter()
    for epoch in range(start_epoch, args.epochs + 1):
        ep_t0 = time.perf_counter()
        model.train()
        train_sq_err = 0.0
        train_count = 0

        for us_b, bkt_b, tgt_b in train_loader:
            optimizer.zero_grad(set_to_none=True)
            with torch.amp.autocast(
                device_type=device.type, dtype=amp_dtype, enabled=use_amp
            ):
                logits = model.forward_logits(us_b, buckets=bkt_b)
            # Compute sigmoid + MSE loss in float32 for numerical stability
            pred = torch.sigmoid(logits.float())
            diff = pred - tgt_b
            loss = (diff * diff).mean()

            if scaler.is_enabled():
                scaler.scale(loss).backward()
                scaler.step(optimizer)
                scaler.update()
            else:
                loss.backward()
                optimizer.step()

            model.clamp_weights_()

            bs = tgt_b.shape[0]
            train_sq_err += float(loss.item()) * bs
            train_count += bs

        scheduler.step()
        train_loss = train_sq_err / max(1, train_count)
        val_loss = (
            evaluate_loss(model, val_loader, amp_dtype)
            if val_loader is not None
            else train_loss
        )

        ep_dt = time.perf_counter() - ep_t0
        pos_per_sec = n_train / max(ep_dt, 1e-6)
        cur_lr = optimizer.param_groups[0]["lr"]

        marker = ""
        if val_loss < best_val_loss:
            best_val_loss = val_loss
            best_epoch = epoch
            save_checkpoint(ckpt_path, model, optimizer, scheduler, epoch, best_val_loss, args)
            export_quantized(model, args.out)
            marker = " *best*"

        print(
            f"Epoch {epoch:03d}/{args.epochs:03d} | "
            f"train_mse: {train_loss:.6f} | val_mse: {val_loss:.6f} | "
            f"lr: {cur_lr:.2e} | {pos_per_sec / 1e6:.2f}M pos/s ({ep_dt:.2f}s){marker}"
        )

    total_dt = time.perf_counter() - train_start
    print(
        f"Training finished in {total_dt:.2f}s | best epoch: {best_epoch} "
        f"(val_mse={best_val_loss:.6f}) | checkpoint: {ckpt_path} | binary: {args.out}"
    )

    # Ensure final output exists even if resumed after final epoch
    if not os.path.exists(args.out):
        export_quantized(model, args.out)


if __name__ == "__main__":
    main()
