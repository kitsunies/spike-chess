#!/usr/bin/env python3
"""
Blazing-fast PyTorch CUDA/ROCm GPU training pipeline for Spike's SPK2 (SCReLU) & SPK3 (Pairwise) NNUE.

Supports:
  - Architectures:
      * SPK2 (`--arch screlu`):   (kb * 768 -> H)x2 -> 8 output buckets, SCReLU activation
      * SPK3 (`--arch pairwise`): (kb * 768 -> H -> H/2 pairwise)x2 -> 8 output buckets, Pairwise CReLU
  - king_buckets in {1, 4, 8, 12} (with horizontal mirroring when king_buckets > 1)
  - hidden in {512, 768, 1024}
  - 768 input feature factorizer (--factorizer default ON when kb > 1, --no-factorizer to disable)
  - Binary dataset input: SPKD v1 (72 bytes/record) in raw .bin, .bin.gz, or .bin.zst (+ multi-file/globs)
  - 100% vectorized on-GPU feature decoding via 64-entry LUTs + EmbeddingBag(mode='sum')
  - Automatic GPU VRAM preloading (zero PCIe overhead) or pinned-DMA streaming for huge datasets
  - Mixed precision (BF16 on RX 9070 XT / L4 / A100, FP16 + GradScaler on T4/P100)
  - SOTA training: power loss (default 2.5), WSD / Cosine LR schedule, decoupled AdamW weight decay,
    contiguous-block validation split (zero same-game leakage), optional K fitting (--fit-k / --target-k)
  - Optional warm-start (--resume) from existing SPK3/SPK2/legacy .nnue (including kb expansion) or .pt
  - Bit-exact SPK2/SPK3 quantized i16 export matching the legacy NNUE binary format

Examples:
    # End-to-end self-test (SPK2 kb=4/8 + SPK3 kb=12 H=1024 pairwise + verify_nnue.py):
    python3 train/train_spk2_gpu.py --self-test

    # Train SOTA SPK3 (kb=12, hidden=1024, pairwise, factorizer, WSD, power=2.5):
    python3 train/train_spk2_gpu.py \\
        --data data/gen4_*.bin.zst \\
        --arch pairwise --king-buckets 12 --hidden 1024 \\
        --epochs 40 --batch 16384 --lr 0.002 --wd 0.01 --wdl 0.25 \\
        --schedule wsd --loss-power 2.5 --save-pt ckpt_spk3.pt \\
        --out spike_spk3_kb12_h1024.nnue
"""

from __future__ import annotations

import argparse
import glob
import gzip
import math
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time
from typing import BinaryIO, List, Optional, Sequence, Tuple

import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F

# ---------------------------------------------------------------------------
# Architecture & Binary Format Constants (bit-exact match to the legacy NNUE binary format)
# ---------------------------------------------------------------------------
BASE_INPUT_SIZE = 768
OUTPUT_BUCKETS = 8
QA = 255
QB = 64
SCALE = 400
FT_WEIGHT_CLAMP = 7.9   # |ft_w * 255| <= 2015 << 32767; prevents artificial FT cap
OUT_WEIGHT_CLAMP = 1.98  # guarantees |out_w * 64| <= 126.72 <= 128 for AVX2 _mm256_mullo_epi16
WEIGHT_CLAMP = OUT_WEIGHT_CLAMP  # backward-compatible alias

SUPPORTED_KING_BUCKETS = (1, 4, 8, 12)
SUPPORTED_HIDDEN_SIZES = (512, 768, 1024)
SUPPORTED_ARCHS = ("screlu", "pairwise")

SPK2_MAGIC = b"SPK2"
SPK3_MAGIC = b"SPK3"
SPK2_HEADER_STRUCT = struct.Struct("<4sHHHHHH")  # magic, kb, hidden, out_buckets, qa, qb, scale

SPKD_MAGIC = b"SPKD"
SPKD_HEADER_STRUCT = struct.Struct("<4sHHQ")  # magic, version(1), record_bytes(72), count
SPKD_HEADER_BYTES = 16
SPKD_RECORD_BYTES = 72

# Structured NumPy dtype matching the 72-byte C-contiguous SPKD record layout
RECORD_DTYPE = np.dtype(
    [
        ("sq", np.uint8, (32,)),
        ("pc", np.uint8, (32,)),
        ("n_pieces", np.uint8),
        ("side", np.uint8),
        ("w_king", np.uint8),
        ("b_king", np.uint8),
        ("wdl_x2", np.uint8),
        ("pad", np.uint8),
        ("cp", "<i2"),
    ],
    align=False,
)
assert RECORD_DTYPE.itemsize == SPKD_RECORD_BYTES


# ---------------------------------------------------------------------------
# King Bucket & Mirror LUT (exact match to the legacy NNUE king-bucket/mirror layout)
# ---------------------------------------------------------------------------
def build_king_luts(king_buckets: int, device: torch.device) -> Tuple[torch.Tensor, torch.Tensor]:
    """
    Build 64-entry LUTs indexed by perspective-relative king square `rel_sq` in 0..63.
    Matches the legacy NNUE king-bucket/mirror layout for king_buckets in {1, 4, 8, 12}.

    Returns:
        (kb_lut[64], mirror_lut[64]) as int64 tensors on `device`.
    """
    kb_arr = [0] * 64
    mir_arr = [0] * 64
    if king_buckets > 1:
        for rel_sq in range(64):
            file = rel_sq & 7
            rank = rel_sq >> 3
            mirror = 7 if file >= 4 else 0
            mfile = file ^ mirror  # 0..3
            if king_buckets >= 12:
                if rank == 0:
                    bucket = mfile
                elif rank == 1:
                    bucket = 4 if mfile <= 1 else 5
                elif rank == 2:
                    bucket = 6 if mfile <= 1 else 7
                elif rank == 3:
                    bucket = 8 if mfile <= 1 else 9
                elif rank <= 5:
                    bucket = 10
                else:
                    bucket = 11
            elif king_buckets >= 8:
                if rank == 0:
                    bucket = 0 if mfile <= 1 else 1
                elif rank == 1:
                    bucket = 2 if mfile <= 1 else 3
                elif rank <= 3:
                    bucket = 4 if mfile <= 1 else 5
                elif rank <= 5:
                    bucket = 6
                else:
                    bucket = 7
            elif rank <= 1:
                bucket = 0 if mfile <= 1 else 1
            elif rank <= 3:
                bucket = 2
            else:
                bucket = 3
            kb_arr[rel_sq] = min(bucket, king_buckets - 1)
            mir_arr[rel_sq] = mirror
    kb_lut = torch.tensor(kb_arr, dtype=torch.int64, device=device)
    mirror_lut = torch.tensor(mir_arr, dtype=torch.int64, device=device)
    return kb_lut, mirror_lut


def decode_spkd_batch(
    raw: torch.Tensor,
    kb_lut: torch.Tensor,
    mirror_lut: torch.Tensor,
    pad_idx: int,
    wdl_weight: float,
    scale: float = float(SCALE),
) -> Tuple[torch.Tensor, torch.Tensor, torch.Tensor, torch.Tensor]:
    """
    100% vectorized on-GPU decoding of raw uint8[B, 72] SPKD records into:
      - us_idx:     int32[B, 32]   (STM feature indices, padded with `pad_idx`)
      - them_idx:   int32[B, 32]   (NSTM feature indices, padded with `pad_idx`)
      - out_bucket: int64[B]       (material output bucket in 0..7)
      - target:     float32[B]     (STM blended probability target in [0, 1])
    """
    sq = raw[:, 0:32].to(torch.int64)      # [B, 32]
    pc = raw[:, 32:64].to(torch.int64)     # [B, 32], piece_color * 6 + piece, empty=255
    n_pieces = raw[:, 64].to(torch.int64)  # [B]
    side = raw[:, 65].to(torch.int64)      # [B], 0=White, 1=Black
    w_king = raw[:, 66].to(torch.int64)    # [B]
    b_king = raw[:, 67].to(torch.int64)    # [B]
    wdl_x2 = raw[:, 68].to(torch.float32)  # [B], White POV: 0=B win, 1=draw, 2=W win, 255=unknown

    # Endian-safe int16 decode of bytes [70..72] (little-endian White POV centipawns)
    cp_u16 = raw[:, 70].to(torch.int32) | (raw[:, 71].to(torch.int32) << 8)
    cp_white = torch.where(cp_u16 >= 32768, cp_u16 - 65536, cp_u16).to(torch.float32)

    # Perspectives: us = side to move, them = opponent
    us_persp = side
    them_persp = 1 - side

    us_king = torch.where(us_persp == 0, w_king, b_king)
    them_king = torch.where(them_persp == 0, w_king, b_king)

    us_k_rel = us_king ^ (us_persp * 56)
    them_k_rel = them_king ^ (them_persp * 56)

    us_kb = kb_lut[us_k_rel]          # [B]
    us_mirror = mirror_lut[us_k_rel]  # [B]
    them_kb = kb_lut[them_k_rel]      # [B]
    them_mirror = mirror_lut[them_k_rel]

    valid = pc != 255  # [B, 32]
    piece_color = (pc >= 6).to(torch.int64)  # 0 for White (0..5), 1 for Black (6..11)
    piece_type = pc - piece_color * 6        # 0..5 for valid slots

    # Combine perspective rank-flip (0 or 56) and file-mirror (0 or 7) into a single XOR mask
    us_sq_xor = ((us_persp * 56) ^ us_mirror).unsqueeze(1)
    them_sq_xor = ((them_persp * 56) ^ them_mirror).unsqueeze(1)

    us_rel_color = (piece_color != us_persp.unsqueeze(1)).to(torch.int64)
    them_rel_color = 1 - us_rel_color

    us_f_sq = sq ^ us_sq_xor
    them_f_sq = sq ^ them_sq_xor

    piece_base = piece_type * 64
    us_feat = us_kb.unsqueeze(1) * 768 + us_rel_color * 384 + piece_base + us_f_sq
    them_feat = them_kb.unsqueeze(1) * 768 + them_rel_color * 384 + piece_base + them_f_sq

    us_idx = torch.where(valid, us_feat, pad_idx).to(torch.int32)
    them_idx = torch.where(valid, them_feat, pad_idx).to(torch.int32)

    # Material output bucket: min(max(n_pieces - 2, 0) // 4, 7)
    out_bucket = torch.clamp(torch.clamp(n_pieces - 2, min=0) >> 2, max=OUTPUT_BUCKETS - 1)

    # STM-perspective blended target: (1 - wdl) * sigmoid(cp_stm / 400) + wdl * wdl_stm
    is_white = side == 0
    cp_stm = torch.where(is_white, cp_white, -cp_white)
    # Records without a game result (outcome byte > 2) train on the eval only.
    known = wdl_x2 <= 2.0
    wdl_white = torch.where(known, wdl_x2, 1.0) * 0.5
    wdl_stm = torch.where(is_white, wdl_white, 1.0 - wdl_white)
    w = torch.where(known, wdl_weight, 0.0)
    target = (1.0 - w) * torch.sigmoid(cp_stm / scale) + w * wdl_stm

    return us_idx, them_idx, out_bucket, target


# ---------------------------------------------------------------------------
# Streaming SPKD Loader (supports .bin, .bin.gz, .bin.zst + multiple files)
# ---------------------------------------------------------------------------
def resolve_data_paths(patterns: Sequence[str]) -> List[str]:
    paths: List[str] = []
    for pat in patterns:
        matched = sorted(glob.glob(pat))
        if matched:
            paths.extend(matched)
        elif os.path.isfile(pat):
            paths.append(pat)
        else:
            raise FileNotFoundError(f"Training data path not found: {pat}")
    if not paths:
        raise FileNotFoundError("No training data files matched.")
    return paths


def _read_exact(stream: BinaryIO, n: int) -> bytes:
    chunks = []
    rem = n
    while rem > 0:
        b = stream.read(rem)
        if not b:
            break
        chunks.append(b)
        rem -= len(b)
    return b"".join(chunks)


def _read_records_from_stream(
    stream: BinaryIO, path: str, limit: int = 0
) -> np.ndarray:
    hdr = _read_exact(stream, SPKD_HEADER_BYTES)
    if len(hdr) < SPKD_HEADER_BYTES:
        raise ValueError(f"{path}: truncated SPKD header ({len(hdr)} bytes)")
    magic, version, rec_bytes, count = SPKD_HEADER_STRUCT.unpack(hdr)
    if magic != SPKD_MAGIC:
        raise ValueError(f"{path}: invalid SPKD magic {magic!r} (expected {SPKD_MAGIC!r})")
    if version != 1 or rec_bytes != SPKD_RECORD_BYTES:
        raise ValueError(
            f"{path}: unsupported SPKD version={version}, record_bytes={rec_bytes} "
            f"(expected version=1, record_bytes={SPKD_RECORD_BYTES})"
        )

    chunk_recs = 262_144  # 262,144 * 72 = 18 MiB
    chunk_bytes = chunk_recs * SPKD_RECORD_BYTES

    if count > 0:
        target_n = min(count, limit) if limit > 0 else count
        arr = np.empty((target_n, SPKD_RECORD_BYTES), dtype=np.uint8)
        mv = memoryview(arr).cast("B")
        total_bytes = target_n * SPKD_RECORD_BYTES
        pos = 0
        while pos < total_bytes:
            want = min(chunk_bytes, total_bytes - pos)
            # Prefer readinto for zero-copy streaming directly into pre-allocated NumPy buffer
            if hasattr(stream, "readinto"):
                nread = stream.readinto(mv[pos : pos + want])
                if not nread:
                    break
                pos += nread
            else:
                buf = stream.read(want)
                if not buf:
                    break
                nread = len(buf)
                mv[pos : pos + nread] = buf
                pos += nread
        actual_n = pos // SPKD_RECORD_BYTES
        if actual_n < target_n:
            print(
                f"[WARN] {path}: header declared {count:,} records, read {actual_n:,} records",
                flush=True,
            )
            arr = arr[:actual_n].copy()
        return arr

    # Fallback when header count == 0 (unpatched stream): read chunks until EOF / limit
    chunks: List[np.ndarray] = []
    total_n = 0
    leftover = b""
    while True:
        want = chunk_bytes
        if limit > 0:
            rem_n = limit - total_n
            if rem_n <= 0:
                break
            want = min(want, rem_n * SPKD_RECORD_BYTES - len(leftover))
            if want <= 0:
                break
        buf = stream.read(want)
        if not buf:
            break
        if leftover:
            buf = leftover + buf
            leftover = b""
        n_full = len(buf) // SPKD_RECORD_BYTES
        usable = n_full * SPKD_RECORD_BYTES
        if usable > 0:
            chunks.append(
                np.frombuffer(buf[:usable], dtype=np.uint8).reshape(n_full, SPKD_RECORD_BYTES).copy()
            )
            total_n += n_full
        if usable < len(buf):
            leftover = buf[usable:]
    if not chunks:
        return np.empty((0, SPKD_RECORD_BYTES), dtype=np.uint8)
    return np.concatenate(chunks, axis=0)


def load_spkd_file(path: str, limit: int = 0) -> np.ndarray:
    """Load a single SPKD file (.bin, .bin.gz, or .bin.zst) by inspecting magic bytes."""
    with open(path, "rb") as f:
        sig = f.read(4)

    # Gzip (\x1f\x8b)
    if len(sig) >= 2 and sig[:2] == b"\x1f\x8b":
        with gzip.open(path, "rb") as gz:
            return _read_records_from_stream(gz, path, limit=limit)

    # Zstandard (\x28\xb5\x2f\xfd)
    if sig == b"\x28\xb5\x2f\xfd":
        try:
            import zstandard as zstd  # type: ignore

            with open(path, "rb") as raw_f:
                dctx = zstd.ZstdDecompressor()
                with dctx.stream_reader(raw_f) as zr:
                    return _read_records_from_stream(zr, path, limit=limit)
        except ImportError:
            zstd_bin = shutil.which("zstd")
            if zstd_bin is None:
                raise RuntimeError(
                    f"{path} is Zstandard-compressed, but neither python `zstandard` "
                    f"nor the `zstd` CLI is installed (`pip install zstandard`)."
                )
            proc = subprocess.Popen(
                [zstd_bin, "-dc", path],
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
            )
            assert proc.stdout is not None
            try:
                arr = _read_records_from_stream(proc.stdout, path, limit=limit)
            finally:
                proc.stdout.close()
                if limit > 0:
                    proc.terminate()
                proc.wait()
            return arr

    # Raw SPKD binary
    if sig == SPKD_MAGIC:
        with open(path, "rb") as raw_f:
            return _read_records_from_stream(raw_f, path, limit=limit)

    raise ValueError(
        f"{path}: unrecognized file signature {sig!r} "
        f"(expected raw SPKD, gzip \\x1f\\x8b, or zstd \\x28\\xb5\\x2f\\xfd)"
    )


def load_spkd_dataset(paths: Sequence[str], max_samples: int = 0) -> np.ndarray:
    """Load one or more SPKD files into a single contiguous uint8 (N, 72) array."""
    t0 = time.perf_counter()
    arrays: List[np.ndarray] = []
    total = 0
    for p in paths:
        rem = (max_samples - total) if max_samples > 0 else 0
        if max_samples > 0 and rem <= 0:
            break
        ft0 = time.perf_counter()
        arr = load_spkd_file(p, limit=rem)
        dt = time.perf_counter() - ft0
        mb = arr.nbytes / (1024.0 * 1024.0)
        print(
            f"[DATA] Loaded {len(arr):,} records ({mb:.1f} MiB) from {p} in {dt:.2f}s",
            flush=True,
        )
        if len(arr) > 0:
            arrays.append(arr)
            total += len(arr)

    if not arrays:
        raise ValueError("Loaded 0 training records from input dataset(s).")

    data = arrays[0] if len(arrays) == 1 else np.concatenate(arrays, axis=0)
    dt_all = time.perf_counter() - t0
    print(
        f"[DATA] Total: {len(data):,} positions ({data.nbytes / (1024.0 ** 2):.1f} MiB) "
        f"ready in {dt_all:.2f}s",
        flush=True,
    )
    return data


def validate_outcome_blend(records: np.ndarray, wdl_weight: float) -> None:
    """Reject eval-only SPKD records when result blending is enabled.

    Several teacher-label pipelines use outcome=1 as an unknown/eval-only
    placeholder. Treating that byte as a draw pulls every target toward 0.5.
    Use --wdl 0 for those datasets, or supply real game results.
    """
    if not wdl_weight or len(records) == 0:
        return
    outcomes = records[:, 68]
    known = outcomes <= 2
    if known.any() and np.all(outcomes[known] == 1):
        raise ValueError(
            "Every known SPKD outcome is a draw, the old eval-only placeholder. "
            "Repack eval-only data with outcome=255 (unknown), or use --wdl 0."
        )
    print(f"[DATA] Outcome-bearing records: {known.mean():.1%} (others train on eval only)", flush=True)


# ---------------------------------------------------------------------------
# SPK2 / SPK3 PyTorch Model (SCReLU & Pairwise CReLU + 768 Input Factorizer)
# ---------------------------------------------------------------------------
class Spk2Nnue(nn.Module):
    """
    Spike SPK2 (SCReLU) / SPK3 (Pairwise CReLU) Perspective Multi-Bucket NNUE:
      - SPK2 (`arch="screlu"`):   (king_buckets * 768 -> H)x2 -> 8 Output Buckets
      - SPK3 (`arch="pairwise"`): (king_buckets * 768 -> H -> H/2 pairwise)x2 -> 8 Output Buckets

    Optional 768 Input Feature Factorizer (`use_factorizer=True`, default ON when kb > 1):
      acc = ft_shared(idx % 768) + ft_bucketed(idx) + ft_bias (preserving padding_idx)
      Folded cleanly at export into W_export[b*768 + i] = clamp(W_shared[i] + W_bucketed[b*768 + i], -7.9, 7.9).
    """

    def __init__(
        self,
        king_buckets: int = 8,
        hidden_size: int = 512,
        arch: str = "screlu",
        use_factorizer: Optional[bool] = None,
    ):
        super().__init__()
        if king_buckets not in SUPPORTED_KING_BUCKETS:
            raise ValueError(f"king_buckets must be in {SUPPORTED_KING_BUCKETS}, got {king_buckets}")
        if hidden_size not in SUPPORTED_HIDDEN_SIZES:
            raise ValueError(f"hidden_size must be in {SUPPORTED_HIDDEN_SIZES}, got {hidden_size}")
        if arch not in SUPPORTED_ARCHS:
            raise ValueError(f"arch must be in {SUPPORTED_ARCHS}, got {arch!r}")
        if arch == "pairwise" and (hidden_size % 2 != 0):
            raise ValueError(f"pairwise arch requires even hidden_size, got {hidden_size}")

        if use_factorizer is None:
            use_factorizer = king_buckets > 1
        elif king_buckets == 1 and use_factorizer:
            use_factorizer = False

        self.king_buckets = king_buckets
        self.hidden_size = hidden_size
        self.arch = arch
        self.use_factorizer = bool(use_factorizer)
        self.num_features = king_buckets * BASE_INPUT_SIZE
        self.pad_idx = self.num_features
        self.shared_pad_idx = BASE_INPUT_SIZE
        self.out_per_persp = (hidden_size // 2) if arch == "pairwise" else hidden_size

        if self.use_factorizer:
            self.ft_shared = nn.EmbeddingBag(
                num_embeddings=BASE_INPUT_SIZE + 1,
                embedding_dim=hidden_size,
                mode="sum",
                padding_idx=self.shared_pad_idx,
                sparse=False,
            )
            self.ft_bucketed = nn.EmbeddingBag(
                num_embeddings=self.num_features + 1,
                embedding_dim=hidden_size,
                mode="sum",
                padding_idx=self.pad_idx,
                sparse=False,
            )
            self.register_buffer(
                "_shared_pad_t", torch.tensor(self.shared_pad_idx, dtype=torch.int32), persistent=False
            )
        else:
            self.ft = nn.EmbeddingBag(
                num_embeddings=self.num_features + 1,
                embedding_dim=hidden_size,
                mode="sum",
                padding_idx=self.pad_idx,
                sparse=False,
            )

        self.ft_bias = nn.Parameter(torch.zeros(hidden_size))
        # Row b holds [out_w[b][0][0..out_per_persp] (us), out_w[b][1][0..out_per_persp] (them)]
        self.out = nn.Linear(2 * self.out_per_persp, OUTPUT_BUCKETS)
        self._init_weights()

    def _init_weights(self) -> None:
        with torch.no_grad():
            # Sparse chess boards have ~20-32 active features; 1/sqrt(768) keeps initial
            # pre-activations well-conditioned around [0, 1].
            if self.use_factorizer:
                nn.init.normal_(
                    self.ft_shared.weight[:BASE_INPUT_SIZE],
                    mean=0.0,
                    std=1.0 / math.sqrt(BASE_INPUT_SIZE),
                )
                self.ft_shared.weight[self.shared_pad_idx].zero_()
                self.ft_bucketed.weight.zero_()
            else:
                nn.init.normal_(
                    self.ft.weight[: self.num_features],
                    mean=0.0,
                    std=1.0 / math.sqrt(BASE_INPUT_SIZE),
                )
                self.ft.weight[self.pad_idx].zero_()
            self.ft_bias.zero_()
            nn.init.normal_(
                self.out.weight,
                mean=0.0,
                std=1.0 / math.sqrt(2 * self.out_per_persp),
            )
            self.out.bias.zero_()

    def _embed(self, idx: torch.Tensor) -> torch.Tensor:
        if self.use_factorizer:
            shared_idx = torch.where(
                idx == self.pad_idx,
                self._shared_pad_t,
                torch.remainder(idx, BASE_INPUT_SIZE),
            )
            return self.ft_shared(shared_idx) + self.ft_bucketed(idx) + self.ft_bias
        return self.ft(idx) + self.ft_bias

    def forward_logits(
        self,
        us_idx: torch.Tensor,
        them_idx: torch.Tensor,
        out_bucket: torch.Tensor,
    ) -> torch.Tensor:
        us_acc = self._embed(us_idx)
        them_acc = self._embed(them_idx)
        if self.arch == "pairwise":
            half = self.hidden_size // 2
            us_c = torch.clamp(us_acc, 0.0, 1.0)
            them_c = torch.clamp(them_acc, 0.0, 1.0)
            h_us = us_c[:, :half] * us_c[:, half:]
            h_them = them_c[:, :half] * them_c[:, half:]
        else:
            h_us = torch.clamp(us_acc, 0.0, 1.0).square()
            h_them = torch.clamp(them_acc, 0.0, 1.0).square()
        h = torch.cat([h_us, h_them], dim=1)
        all_logits = self.out(h)
        return all_logits.gather(1, out_bucket.unsqueeze(1)).squeeze(1)

    def forward(
        self,
        us_idx: torch.Tensor,
        them_idx: torch.Tensor,
        out_bucket: torch.Tensor,
    ) -> torch.Tensor:
        return torch.sigmoid(self.forward_logits(us_idx, them_idx, out_bucket).float())

    @torch.no_grad()
    def clamp_weights_(self) -> None:
        if self.use_factorizer:
            self.ft_shared.weight[:BASE_INPUT_SIZE].clamp_(-FT_WEIGHT_CLAMP, FT_WEIGHT_CLAMP)
            self.ft_shared.weight[self.shared_pad_idx].zero_()
            self.ft_bucketed.weight[: self.num_features].clamp_(-FT_WEIGHT_CLAMP, FT_WEIGHT_CLAMP)
            self.ft_bucketed.weight[self.pad_idx].zero_()
        else:
            self.ft.weight[: self.num_features].clamp_(-FT_WEIGHT_CLAMP, FT_WEIGHT_CLAMP)
            self.ft.weight[self.pad_idx].zero_()
        self.ft_bias.clamp_(-FT_WEIGHT_CLAMP, FT_WEIGHT_CLAMP)
        self.out.weight.clamp_(-OUT_WEIGHT_CLAMP, OUT_WEIGHT_CLAMP)
        self.out.bias.clamp_(-OUT_WEIGHT_CLAMP, OUT_WEIGHT_CLAMP)

    @torch.no_grad()
    def effective_ft_weight(self) -> torch.Tensor:
        """Return folded (king_buckets * 768, hidden_size) float32 FT weights on CPU, clamped to FT_WEIGHT_CLAMP."""
        if self.use_factorizer:
            w_shared = self.ft_shared.weight[:BASE_INPUT_SIZE].detach().cpu().float()
            w_buck = (
                self.ft_bucketed.weight[: self.num_features]
                .detach()
                .cpu()
                .float()
                .view(self.king_buckets, BASE_INPUT_SIZE, self.hidden_size)
            )
            w = (w_buck + w_shared.unsqueeze(0)).reshape(self.num_features, self.hidden_size)
        else:
            w = self.ft.weight[: self.num_features].detach().cpu().float()
        return w.clamp(-FT_WEIGHT_CLAMP, FT_WEIGHT_CLAMP)


# ---------------------------------------------------------------------------
# SPK2 / SPK3 Binary Export & Warm-Start Loader
# ---------------------------------------------------------------------------
def export_nnue(model: Spk2Nnue, out_path: str) -> int:
    """
    Export quantized SPK2 (SCReLU) or SPK3 (Pairwise CReLU) binary matching the legacy NNUE binary format bit-for-bit:
      - 16-byte header: b"SPK2"/b"SPK3", kb:u16, hidden:u16, out_buckets:u16(8), qa:u16(255), qb:u16(64), scale:u16(400)
      - ft_weights[kb * 768][hidden] : i16 = round(clamp(w_eff, -7.9, 7.9) * 255).clamp(-32767, 32767)
      - ft_bias[hidden]              : i16 = round(clamp(b, -7.9, 7.9) * 255).clamp(-32767, 32767)
      - For b in 0..8:
          out_weights[b][0][out_per_persp] : i16 = round(clamp(w, -1.98, 1.98) * 64).clamp(-127, 127)
          out_weights[b][1][out_per_persp] : i16 = round(clamp(w, -1.98, 1.98) * 64).clamp(-127, 127)
          out_bias[b]                      : i16 = round(clamp(b, -1.98, 1.98) * 255 * 64).clamp(-32767, 32767)
      where out_per_persp = hidden (SPK2) or hidden // 2 (SPK3).
    """
    kb = model.king_buckets
    hid = model.hidden_size
    num_feat = model.num_features
    out_per_persp = model.out_per_persp
    magic = SPK3_MAGIC if model.arch == "pairwise" else SPK2_MAGIC

    ft_w = (
        np.rint(model.effective_ft_weight().numpy() * QA)
        .clip(-32767, 32767)
        .astype("<i2")
    )
    ft_b = (
        np.rint(
            model.ft_bias.detach().cpu().float().clamp(-FT_WEIGHT_CLAMP, FT_WEIGHT_CLAMP).numpy() * QA
        )
        .clip(-32767, 32767)
        .astype("<i2")
    )
    out_w = (
        np.rint(
            model.out.weight.detach().cpu().float().clamp(-OUT_WEIGHT_CLAMP, OUT_WEIGHT_CLAMP).numpy() * QB
        )
        .clip(-127, 127)
        .astype("<i2")
    )
    out_b = (
        np.rint(
            model.out.bias.detach().cpu().float().clamp(-OUT_WEIGHT_CLAMP, OUT_WEIGHT_CLAMP).numpy() * (QA * QB)
        )
        .clip(-32767, 32767)
        .astype("<i2")
    )

    header = SPK2_HEADER_STRUCT.pack(magic, kb, hid, OUTPUT_BUCKETS, QA, QB, SCALE)

    out_dir = os.path.dirname(os.path.abspath(out_path))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)

    tmp_path = out_path + ".tmp"
    with open(tmp_path, "wb") as f:
        f.write(header)
        f.write(ft_w.tobytes())
        f.write(ft_b.tobytes())
        for b in range(OUTPUT_BUCKETS):
            f.write(out_w[b].tobytes())
            f.write(struct.pack("<h", int(out_b[b])))
    os.replace(tmp_path, out_path)

    expected_bytes = (
        16 + (num_feat * hid + hid + OUTPUT_BUCKETS * (2 * out_per_persp + 1)) * 2
    )
    actual_bytes = os.path.getsize(out_path)
    assert actual_bytes == expected_bytes, (
        f"Export size mismatch: wrote {actual_bytes}, expected {expected_bytes}"
    )
    return actual_bytes


# Backward-compatible alias
export_spk2 = export_nnue


def _load_ft_into_model(model: Spk2Nnue, dst_ft_w: np.ndarray, device: torch.device) -> None:
    """
    Load (dst_kb, 768, hidden) float32 FT weights into `model`.
    When factorizer is enabled, decomposes into mean (ft_shared) + residual (ft_bucketed),
    falling back to zero ft_shared + full ft_bucketed if any residual would exceed FT_WEIGHT_CLAMP,
    preserving exact initial forward output.
    """
    with torch.no_grad():
        if model.use_factorizer:
            mean_w = dst_ft_w.mean(axis=0)  # (768, H)
            res_w = dst_ft_w - mean_w[None, :, :]  # (kb, 768, H)
            if float(np.abs(res_w).max()) <= FT_WEIGHT_CLAMP and float(np.abs(mean_w).max()) <= FT_WEIGHT_CLAMP:
                model.ft_shared.weight[:BASE_INPUT_SIZE].copy_(torch.from_numpy(mean_w).to(device))
                model.ft_bucketed.weight[: model.num_features].copy_(
                    torch.from_numpy(res_w.reshape(model.num_features, model.hidden_size)).to(device)
                )
            else:
                model.ft_shared.weight.zero_()
                model.ft_bucketed.weight[: model.num_features].copy_(
                    torch.from_numpy(dst_ft_w.reshape(model.num_features, model.hidden_size)).to(device)
                )
            model.ft_shared.weight[model.shared_pad_idx].zero_()
            model.ft_bucketed.weight[model.pad_idx].zero_()
        else:
            model.ft.weight[: model.num_features].copy_(
                torch.from_numpy(dst_ft_w.reshape(model.num_features, model.hidden_size)).to(device)
            )
            model.ft.weight[model.pad_idx].zero_()


def load_warm_start(model: Spk2Nnue, resume_path: str, device: torch.device) -> None:
    """
    Warm-start model weights from either:
      1. A PyTorch checkpoint (.pt / .pth), seamlessly handling factorized <-> unfactorized conversion, or
      2. An existing quantized Spike .nnue binary (SPK3 v3, SPK2 v2, or legacy v1).
         Supports exact (kb, hidden) match as well as seamless bucket expansions:
         kb=1 -> {4, 8, 12}, kb=4 -> {8, 12}, and kb=8 -> 12!
    """
    if resume_path.endswith((".pt", ".pth")):
        ckpt = torch.load(resume_path, map_location=device, weights_only=False)
        state = ckpt["model"] if isinstance(ckpt, dict) and "model" in ckpt else ckpt
        src_has_fact = "ft_shared.weight" in state and "ft_bucketed.weight" in state
        if src_has_fact == model.use_factorizer:
            model.load_state_dict(state)
        else:
            # Convert between factorized and unfactorized checkpoints seamlessly
            if src_has_fact:
                w_s = state["ft_shared.weight"][:BASE_INPUT_SIZE].detach().cpu().float()
                w_b = (
                    state["ft_bucketed.weight"][: model.num_features]
                    .detach()
                    .cpu()
                    .float()
                    .view(model.king_buckets, BASE_INPUT_SIZE, model.hidden_size)
                )
                eff = (w_b + w_s.unsqueeze(0)).numpy()
            else:
                eff = (
                    state["ft.weight"][: model.num_features]
                    .detach()
                    .cpu()
                    .float()
                    .view(model.king_buckets, BASE_INPUT_SIZE, model.hidden_size)
                    .numpy()
                )
            _load_ft_into_model(model, eff, device)
            with torch.no_grad():
                model.ft_bias.copy_(state["ft_bias"].to(device))
                model.out.weight.copy_(state["out.weight"].to(device))
                model.out.bias.copy_(state["out.bias"].to(device))
        model.clamp_weights_()
        print(f"[RESUME] Loaded PyTorch checkpoint: {resume_path}", flush=True)
        return

    with open(resume_path, "rb") as f:
        data = f.read()

    if len(data) >= 16 and data[:4] in (SPK2_MAGIC, SPK3_MAGIC):
        magic, src_kb, src_hid, src_ob, _, _, _ = SPK2_HEADER_STRUCT.unpack_from(data, 0)
        src_arch = "pairwise" if magic == SPK3_MAGIC else "screlu"
        off = 16
    else:
        src_kb, src_hid, src_ob, src_arch, off = 1, 512, OUTPUT_BUCKETS, "screlu", 0

    if src_arch != model.arch:
        raise ValueError(
            f"Cannot warm-start arch={model.arch!r} from {resume_path} (arch={src_arch!r}): "
            f"SPK2 (screlu) and SPK3 (pairwise) have different output layer shapes."
        )
    if src_hid != model.hidden_size or src_ob != OUTPUT_BUCKETS:
        raise ValueError(
            f"Cannot warm-start (kb={model.king_buckets}, hidden={model.hidden_size}) "
            f"from {resume_path} (kb={src_kb}, hidden={src_hid}, out_buckets={src_ob}): "
            f"hidden_size and out_buckets must match."
        )

    src_out_per_persp = (src_hid // 2) if src_arch == "pairwise" else src_hid
    src_num_feat = src_kb * BASE_INPUT_SIZE
    total_i16 = src_num_feat * src_hid + src_hid + OUTPUT_BUCKETS * (2 * src_out_per_persp + 1)
    expected_len = off + total_i16 * 2
    if len(data) < expected_len:
        raise ValueError(f"{resume_path}: truncated NNUE ({len(data)} < {expected_len} bytes)")

    vals = np.frombuffer(data, dtype="<i2", count=total_i16, offset=off).astype(np.float32)
    idx = 0
    src_ft_w = vals[idx : idx + src_num_feat * src_hid].reshape(src_kb, BASE_INPUT_SIZE, src_hid) / QA
    idx += src_num_feat * src_hid
    src_ft_b = vals[idx : idx + src_hid] / QA
    idx += src_hid
    src_out_w = np.empty((OUTPUT_BUCKETS, 2 * src_out_per_persp), dtype=np.float32)
    src_out_b = np.empty((OUTPUT_BUCKETS,), dtype=np.float32)
    for b in range(OUTPUT_BUCKETS):
        src_out_w[b] = vals[idx : idx + 2 * src_out_per_persp] / QB
        idx += 2 * src_out_per_persp
        src_out_b[b] = vals[idx] / (QA * QB)
        idx += 1

    dst_kb = model.king_buckets
    if src_kb == dst_kb:
        dst_ft_w = src_ft_w
    elif src_kb == 1:
        dst_ft_w = np.broadcast_to(src_ft_w, (dst_kb, BASE_INPUT_SIZE, src_hid)).copy()
    elif src_kb == 4 and dst_kb == 8:
        # kb8 0,2 -> kb4 0; kb8 1,3 -> kb4 1; kb8 4,5 -> kb4 2; kb8 6,7 -> kb4 3
        parent = [0, 1, 0, 1, 2, 2, 3, 3]
        dst_ft_w = src_ft_w[parent].copy()
    elif src_kb == 4 and dst_kb == 12:
        # kb12 r0(0,1)->0, r0(2,3)->1, r1(4)->0, r1(5)->1, r2..3(6..9)->2, r4..7(10..11)->3
        parent = [0, 0, 1, 1, 0, 1, 2, 2, 2, 2, 3, 3]
        dst_ft_w = src_ft_w[parent].copy()
    elif src_kb == 8 and dst_kb == 12:
        # kb12 r0(0,1)->0, r0(2,3)->1, r1(4,5)->2,3, r2(6,7)->4,5, r3(8,9)->4,5, r4..5(10)->6, r6..7(11)->7
        parent = [0, 0, 1, 1, 2, 3, 4, 5, 4, 5, 6, 7]
        dst_ft_w = src_ft_w[parent].copy()
    else:
        raise ValueError(f"Unsupported king-bucket warm-start conversion: kb={src_kb} -> kb={dst_kb}")

    _load_ft_into_model(model, dst_ft_w, device)
    with torch.no_grad():
        model.ft_bias.copy_(torch.from_numpy(src_ft_b).to(device))
        model.out.weight.copy_(torch.from_numpy(src_out_w).to(device))
        model.out.bias.copy_(torch.from_numpy(src_out_b).to(device))
    model.clamp_weights_()
    print(
        f"[RESUME] Warm-started {model.arch} from {resume_path} "
        f"(kb={src_kb} -> kb={dst_kb}, hidden={src_hid}, factorizer={model.use_factorizer})",
        flush=True,
    )


# ---------------------------------------------------------------------------
# Ultra-Fast Batcher (GPU-resident or Pinned-DMA streaming)
# ---------------------------------------------------------------------------
class SpkdBatcher:
    """
    Zero-DataLoader-overhead batcher over contiguous (N, 72) uint8 SPKD records.

    - When the dataset fits comfortably in GPU VRAM (< 45% free VRAM), keeps the entire
      packed uint8 array on GPU (only 72 B/pos!) for zero PCIe transfer per epoch.
    - Otherwise streams batches from CPU RAM via a pre-allocated pinned staging buffer
      with non-blocking H2D DMA (~1.18 MB per 16,384-pos batch).
    """

    def __init__(
        self,
        records_u8: np.ndarray,
        batch_size: int,
        device: torch.device,
        shuffle: bool,
        preload_gpu: bool,
        rng: np.random.Generator,
    ):
        self.n = len(records_u8)
        self.batch_size = batch_size
        self.device = device
        self.shuffle = shuffle
        self.on_gpu = preload_gpu and device.type == "cuda"
        self.rng = rng

        if self.on_gpu:
            self.data_gpu = torch.from_numpy(records_u8).to(device, non_blocking=True)
            self.data_cpu = None
            self.pinned = None
        else:
            self.data_gpu = None
            self.data_cpu = records_u8
            self.pinned = (
                torch.empty((batch_size, SPKD_RECORD_BYTES), dtype=torch.uint8, pin_memory=True)
                if device.type == "cuda"
                else None
            )

    def __len__(self) -> int:
        return (self.n + self.batch_size - 1) // self.batch_size

    def __iter__(self):
        if self.on_gpu:
            assert self.data_gpu is not None
            if self.shuffle:
                perm = torch.randperm(self.n, device=self.device)
                for start in range(0, self.n, self.batch_size):
                    yield self.data_gpu[perm[start : start + self.batch_size]]
            else:
                for start in range(0, self.n, self.batch_size):
                    yield self.data_gpu[start : start + self.batch_size]
            return

        assert self.data_cpu is not None
        if self.shuffle:
            perm = self.rng.permutation(self.n)
            for start in range(0, self.n, self.batch_size):
                idx = perm[start : start + self.batch_size]
                bsz = len(idx)
                if self.pinned is not None:
                    buf = self.pinned[:bsz]
                    np.take(self.data_cpu, idx, axis=0, out=buf.numpy())
                    yield buf.to(self.device, non_blocking=True)
                else:
                    yield torch.from_numpy(self.data_cpu[idx]).to(self.device)
        else:
            for start in range(0, self.n, self.batch_size):
                end = min(start + self.batch_size, self.n)
                bsz = end - start
                if self.pinned is not None:
                    buf = self.pinned[:bsz]
                    buf.numpy()[:] = self.data_cpu[start:end]
                    yield buf.to(self.device, non_blocking=True)
                else:
                    yield torch.from_numpy(self.data_cpu[start:end]).to(self.device)


def resolve_amp_dtype(amp_mode: str, device: torch.device) -> Optional[torch.dtype]:
    if device.type != "cuda" or amp_mode == "off":
        return None
    if amp_mode == "bf16":
        if torch.cuda.is_bf16_supported():
            return torch.bfloat16
        print("[WARN] bf16 requested but unsupported on this GPU; falling back to fp16.", flush=True)
        return torch.float16
    if amp_mode == "fp16":
        return torch.float16
    return torch.bfloat16 if torch.cuda.is_bf16_supported() else torch.float16


def should_preload_gpu(total_bytes: int, device: torch.device, mode: str) -> bool:
    if device.type != "cuda" or mode == "off":
        return False
    if mode == "on":
        return True
    try:
        free_bytes, _ = torch.cuda.mem_get_info(device)
        return total_bytes < int(free_bytes * 0.45)
    except Exception:
        return False


def make_optimizer(
    model: Spk2Nnue,
    lr: float,
    wd: float,
    device: torch.device,
) -> torch.optim.Optimizer:
    """
    Decoupled AdamW weight decay parameter groups:
      - ft_bucketed (or ft) & out.weight: wd (default 0.01)
      - ft_shared (when factorizer enabled): wd * 0.1 (default 0.001)
      - biases (ft_bias, out.bias): 0.0
    """
    param_groups = []
    if model.use_factorizer:
        param_groups.append({"params": [model.ft_bucketed.weight, model.out.weight], "weight_decay": wd})
        param_groups.append({"params": [model.ft_shared.weight], "weight_decay": wd * 0.1})
    else:
        param_groups.append({"params": [model.ft.weight, model.out.weight], "weight_decay": wd})
    param_groups.append({"params": [model.ft_bias, model.out.bias], "weight_decay": 0.0})

    if device.type == "cuda":
        try:
            return torch.optim.AdamW(param_groups, lr=lr, fused=True)
        except Exception:
            pass
    return torch.optim.AdamW(param_groups, lr=lr)


def make_scheduler(
    optimizer: torch.optim.Optimizer,
    schedule: str,
    total_steps: int,
    min_lr_ratio: float,
) -> torch.optim.lr_scheduler.LRScheduler:
    """
    Build LR scheduler:
      - `wsd`: 3% linear warmup -> 72% constant peak lr -> 25% cosine decay to min_lr_ratio * lr
      - `cosine`: standard cosine annealing to min_lr_ratio * lr
    """
    total_steps = max(1, total_steps)
    if schedule == "cosine":
        base_lr = optimizer.param_groups[0]["lr"]
        return torch.optim.lr_scheduler.CosineAnnealingLR(
            optimizer, T_max=total_steps, eta_min=base_lr * min_lr_ratio
        )

    warmup_steps = int(round(0.03 * total_steps))
    stable_end = int(round(0.75 * total_steps))
    decay_steps = max(1, total_steps - stable_end)

    def wsd_lambda(step: int) -> float:
        if warmup_steps > 0 and step < warmup_steps:
            return float(step + 1) / float(warmup_steps)
        if step < stable_end:
            return 1.0
        progress = min(1.0, float(step - stable_end) / float(decay_steps))
        return min_lr_ratio + 0.5 * (1.0 - min_lr_ratio) * (1.0 + math.cos(math.pi * progress))

    return torch.optim.lr_scheduler.LambdaLR(optimizer, lr_lambda=wsd_lambda)


def compute_power_loss(
    pred: torch.Tensor,
    target: torch.Tensor,
    loss_power: float = 2.5,
    reduction: str = "mean",
) -> torch.Tensor:
    elem = ((pred - target).square() + 1e-12).pow(loss_power * 0.5)
    return elem.sum() if reduction == "sum" else elem.mean()


def fit_target_k(
    records: np.ndarray,
    loss_power: float = 2.5,
    max_samples: int = 500_000,
) -> Tuple[float, int]:
    """
    Fit optimal scaling constant K in [100.0, 1000.0] minimizing
    mean(|sigmoid(cp / K) - wdl|^loss_power) on up to `max_samples` evenly spaced records.
    """
    n = len(records)
    if n > max_samples:
        step = max(1, n // max_samples)
        sub = records[::step][:max_samples]
    else:
        sub = records
    n_used = len(sub)

    cp_u16 = sub[:, 70].astype(np.int32) | (sub[:, 71].astype(np.int32) << 8)
    cp_w = np.where(cp_u16 >= 32768, cp_u16 - 65536, cp_u16).astype(np.float64)
    known = sub[:, 68] <= 2
    if not known.any():
        return float("nan"), 0  # eval-only data: nothing to fit K against
    cp_w = cp_w[known]
    wdl_w = sub[known, 68].astype(np.float64) * 0.5

    def objective(k: float) -> float:
        x = np.clip(cp_w / k, -30.0, 30.0)
        sig = 1.0 / (1.0 + np.exp(-x))
        return float(np.mean(np.abs(sig - wdl_w) ** loss_power))

    lo, hi = 100.0, 1000.0
    invphi = (math.sqrt(5.0) - 1.0) / 2.0
    c = hi - (hi - lo) * invphi
    d = lo + (hi - lo) * invphi
    fc = objective(c)
    fd = objective(d)
    for _ in range(45):
        if fc < fd:
            hi, d, fd = d, c, fc
            c = hi - (hi - lo) * invphi
            fc = objective(c)
        else:
            lo, c, fc = c, d, fd
            d = lo + (hi - lo) * invphi
            fd = objective(d)
    return 0.5 * (lo + hi), n_used


def _derive_ckpt_path(base_path: str, suffix: str) -> str:
    root, ext = os.path.splitext(base_path)
    if not ext:
        ext = ".pt"
    return f"{root}_{suffix}{ext}"


def _save_pt_checkpoint(
    path: str,
    model: Spk2Nnue,
    epoch: int,
    val_loss: float,
    loss_power: float,
    target_k: float,
    schedule: str,
    optimizer: Optional[torch.optim.Optimizer] = None,
    scheduler: Optional[object] = None,
    scaler: Optional[object] = None,
    best_loss: Optional[float] = None,
) -> None:
    out_dir = os.path.dirname(os.path.abspath(path))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    payload = {
        "epoch": epoch,
        "arch": model.arch,
        "king_buckets": model.king_buckets,
        "hidden_size": model.hidden_size,
        "use_factorizer": model.use_factorizer,
        "loss_power": loss_power,
        "target_k": target_k,
        "schedule": schedule,
        "val_loss": val_loss,
        "best_loss": best_loss if best_loss is not None else val_loss,
        "model": model.state_dict(),
    }
    if optimizer is not None:
        payload["optimizer"] = optimizer.state_dict()
    if scheduler is not None and hasattr(scheduler, "state_dict"):
        payload["scheduler"] = scheduler.state_dict()
    if scaler is not None and hasattr(scaler, "state_dict"):
        payload["scaler"] = scaler.state_dict()
    tmp_path = path + ".tmp"
    torch.save(payload, tmp_path)
    os.replace(tmp_path, path)


# ---------------------------------------------------------------------------
# Training Loop
# ---------------------------------------------------------------------------
@torch.no_grad()
def evaluate_loss(
    model: Spk2Nnue,
    batcher: SpkdBatcher,
    kb_lut: torch.Tensor,
    mirror_lut: torch.Tensor,
    wdl_weight: float,
    target_k: float,
    loss_power: float,
    device: torch.device,
    amp_dtype: Optional[torch.dtype],
) -> float:
    model.eval()
    loss_sum = 0.0
    total = 0
    use_amp = amp_dtype is not None
    for raw in batcher:
        us_idx, them_idx, out_bucket, target = decode_spkd_batch(
            raw, kb_lut, mirror_lut, model.pad_idx, wdl_weight, scale=target_k
        )
        with torch.amp.autocast(device.type, dtype=amp_dtype, enabled=use_amp):
            logits = model.forward_logits(us_idx, them_idx, out_bucket)
        pred = torch.sigmoid(logits.float())
        loss = compute_power_loss(pred, target, loss_power=loss_power, reduction="sum")
        loss_sum += float(loss.item())
        total += raw.shape[0]
    return loss_sum / max(total, 1)


def train_model(
    records: np.ndarray,
    king_buckets: int,
    hidden_size: int,
    epochs: int,
    batch_size: int,
    lr: float,
    min_lr_ratio: float,
    wdl_weight: float,
    val_split: float,
    out_path: str,
    arch: str = "screlu",
    use_factorizer: Optional[bool] = None,
    loss_power: float = 2.5,
    schedule: str = "wsd",
    wd: float = 0.01,
    target_k: float = float(SCALE),
    fit_k: bool = False,
    resume_path: str = "",
    resume_full: str = "",
    amp_mode: str = "auto",
    preload_gpu_mode: str = "auto",
    seed: int = 42,
    save_pt: str = "",
    save_ckpt: str = "",
) -> Tuple[Spk2Nnue, float]:
    torch.manual_seed(seed)
    np.random.seed(seed)
    rng = np.random.default_rng(seed)

    pt_path = save_pt or save_ckpt

    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    if device.type == "cuda":
        try:
            torch.backends.cuda.matmul.allow_tf32 = True
            torch.backends.cudnn.allow_tf32 = True
        except Exception:
            pass
        gpu_name = torch.cuda.get_device_name(device)
        vram_gb = torch.cuda.get_device_properties(device).total_memory / (1024.0 ** 3)
        backend = "ROCm" if getattr(torch.version, "hip", None) else "CUDA"
        print(f"[DEV] {backend} GPU: {gpu_name} ({vram_gb:.1f} GiB VRAM)", flush=True)
    else:
        print("[DEV] Running on CPU (no CUDA/ROCm device detected)", flush=True)

    amp_dtype = resolve_amp_dtype(amp_mode, device)
    use_amp = amp_dtype is not None
    use_scaler = device.type == "cuda" and amp_dtype == torch.float16
    scaler = torch.amp.GradScaler("cuda", enabled=use_scaler)

    n_total = len(records)
    if n_total < 2:
        raise ValueError(f"Need at least 2 records to train, got {n_total}")

    # Report empirical optimal K (up to 500k samples); adopt if --fit-k is enabled
    k_opt, k_n = fit_target_k(records, loss_power=loss_power, max_samples=500_000)
    if fit_k and k_n:
        target_k = k_opt
    print(
        f"[DATA] Empirical optimal K={k_opt:.2f} (on {k_n:,} samples, p={loss_power:g}) "
        f"| using target_k={target_k:.2f} (fit_k={fit_k})",
        flush=True,
    )

    # Contiguous-block validation split (last val_split of dataset -> zero same-game leakage!)
    n_val = int(round(n_total * val_split))
    if val_split > 0.0:
        n_val = max(1, min(n_val, n_total - 1))
    n_train = n_total - n_val

    train_recs = np.ascontiguousarray(records[:n_train])
    val_recs = np.ascontiguousarray(records[n_train:]) if n_val > 0 else None

    preload = should_preload_gpu(records.nbytes, device, preload_gpu_mode)
    train_batcher = SpkdBatcher(
        train_recs, batch_size=batch_size, device=device, shuffle=True, preload_gpu=preload, rng=rng
    )
    val_batcher = (
        SpkdBatcher(
            val_recs, batch_size=batch_size, device=device, shuffle=False, preload_gpu=preload, rng=rng
        )
        if val_recs is not None
        else None
    )

    model = Spk2Nnue(
        king_buckets=king_buckets,
        hidden_size=hidden_size,
        arch=arch,
        use_factorizer=use_factorizer,
    ).to(device)
    if resume_path:
        load_warm_start(model, resume_path, device)

    kb_lut, mirror_lut = build_king_luts(king_buckets, device)
    optimizer = make_optimizer(model, lr=lr, wd=wd, device=device)
    total_steps = max(1, epochs * len(train_batcher))
    min_lr = lr * min_lr_ratio
    scheduler = make_scheduler(optimizer, schedule=schedule, total_steps=total_steps, min_lr_ratio=min_lr_ratio)

    pad_params = hidden_size * (2 if model.use_factorizer else 1)
    n_params = sum(p.numel() for p in model.parameters()) - pad_params
    amp_label = str(amp_dtype).replace("torch.", "") if amp_dtype is not None else "fp32"
    fmt_tag = "SPK3/pairwise" if arch == "pairwise" else "SPK2/screlu"
    arch_desc = (
        f"({king_buckets}x768={king_buckets * 768} -> {hidden_size} -> {model.out_per_persp}pw)x2 -> {OUTPUT_BUCKETS}"
        if arch == "pairwise"
        else f"({king_buckets}x768={king_buckets * 768} -> {hidden_size})x2 -> {OUTPUT_BUCKETS}"
    )
    print(
        f"[CONF] {fmt_tag} {arch_desc} | fact={model.use_factorizer} "
        f"| params={n_params:,} | train={n_train:,} val={n_val:,} (contiguous tail) "
        f"| batch={batch_size} | epochs={epochs} | sched={schedule} lr={lr:g}->{min_lr:g} "
        f"| wd={wd:g} | p={loss_power:g} | wdl={wdl_weight} | K={target_k:.1f} "
        f"| amp={amp_label} | gpu_preload={preload}",
        flush=True,
    )

    pre_decay_epoch = max(1, int(round(0.75 * epochs))) if (schedule == "wsd" and epochs >= 2) else 0
    best_loss = float("inf")
    start_epoch = 1

    if resume_full:
        ckpt = torch.load(resume_full, map_location=device, weights_only=False)
        model.load_state_dict(ckpt["model"])
        if "optimizer" in ckpt:
            optimizer.load_state_dict(ckpt["optimizer"])
        if "scheduler" in ckpt:
            scheduler.load_state_dict(ckpt["scheduler"])
        if "scaler" in ckpt:
            scaler.load_state_dict(ckpt["scaler"])
        best_loss = float(ckpt.get("best_loss", ckpt.get("val_loss", float("inf"))))
        start_epoch = int(ckpt.get("epoch", 0)) + 1
        print(
            f"[RESUME-FULL] Restored {resume_full} -> resuming at epoch {start_epoch}/{epochs} "
            f"(best_val={best_loss:.6f})",
            flush=True,
        )

    t_start = time.perf_counter()

    for epoch in range(start_epoch, epochs + 1):
        model.train()
        ep_t0 = time.perf_counter()
        train_loss_sum = 0.0
        train_seen = 0

        for raw in train_batcher:
            us_idx, them_idx, out_bucket, target = decode_spkd_batch(
                raw, kb_lut, mirror_lut, model.pad_idx, wdl_weight, scale=target_k
            )
            optimizer.zero_grad(set_to_none=True)
            with torch.amp.autocast(device.type, dtype=amp_dtype, enabled=use_amp):
                logits = model.forward_logits(us_idx, them_idx, out_bucket)
            pred = torch.sigmoid(logits.float())
            loss = compute_power_loss(pred, target, loss_power=loss_power, reduction="mean")

            if use_scaler:
                scaler.scale(loss).backward()
                scaler.step(optimizer)
                scaler.update()
            else:
                loss.backward()
                optimizer.step()

            model.clamp_weights_()
            scheduler.step()

            bsz = raw.shape[0]
            train_loss_sum += float(loss.item()) * bsz
            train_seen += bsz

        if device.type == "cuda":
            torch.cuda.synchronize(device)

        train_loss = train_loss_sum / max(train_seen, 1)
        val_loss = (
            evaluate_loss(
                model, val_batcher, kb_lut, mirror_lut, wdl_weight, target_k, loss_power, device, amp_dtype
            )
            if val_batcher is not None
            else train_loss
        )

        ep_dt = time.perf_counter() - ep_t0
        pos_per_sec = train_seen / max(ep_dt, 1e-9)
        elapsed = time.perf_counter() - t_start
        done_this_run = max(1, epoch - start_epoch + 1)
        eta = (elapsed / done_this_run) * (epochs - epoch)
        cur_lr = optimizer.param_groups[0]["lr"]

        marker = ""
        if val_loss < best_loss:
            best_loss = val_loss
            export_nnue(model, out_path)
            if pt_path:
                _save_pt_checkpoint(
                    pt_path, model, epoch, val_loss, loss_power, target_k, schedule,
                    optimizer=optimizer, scheduler=scheduler, scaler=scaler, best_loss=best_loss,
                )
            marker = " *best*"

        if pt_path:
            latest_path = _derive_ckpt_path(pt_path, "latest")
            _save_pt_checkpoint(
                latest_path, model, epoch, val_loss, loss_power, target_k, schedule,
                optimizer=optimizer, scheduler=scheduler, scaler=scaler, best_loss=best_loss,
            )

        if pt_path and pre_decay_epoch > 0 and epoch == pre_decay_epoch:
            pre_path = _derive_ckpt_path(pt_path, "predecay")
            _save_pt_checkpoint(
                pre_path, model, epoch, val_loss, loss_power, target_k, schedule,
                optimizer=optimizer, scheduler=scheduler, scaler=scaler, best_loss=best_loss,
            )
            marker += " [predecay]"

        if pt_path and epoch == epochs:
            fin_path = _derive_ckpt_path(pt_path, "final")
            _save_pt_checkpoint(
                fin_path, model, epoch, val_loss, loss_power, target_k, schedule,
                optimizer=optimizer, scheduler=scheduler, scaler=scaler, best_loss=best_loss,
            )

        print(
            f"Epoch {epoch:3d}/{epochs:3d} | train={train_loss:.6f} | val={val_loss:.6f} "
            f"| lr={cur_lr:.6f} | {pos_per_sec / 1e6:6.2f}M pos/s | {ep_dt:5.2f}s "
            f"| eta={eta:6.1f}s{marker}",
            flush=True,
        )

    total_dt = time.perf_counter() - t_start
    out_bytes = os.path.getsize(out_path)
    print(
        f"[DONE] Best val_loss={best_loss:.6f} | exported {out_path} ({out_bytes:,} bytes) "
        f"in {total_dt:.2f}s",
        flush=True,
    )
    return model, best_loss


# ---------------------------------------------------------------------------
# Self-Test (synthetic SPKD -> GPU/CPU decode exactness -> train kb=4 & kb=8 -> verify_nnue.py)
# ---------------------------------------------------------------------------
def _pack_fen_to_spkd_record(fen: str, cp_white: int, wdl_x2: int) -> bytes:
    """Pack a FEN into an exact 72-byte SPKD record matching src/trainer.rs::pack_line."""
    piece_map = {
        "P": (0, 0), "N": (0, 1), "B": (0, 2), "R": (0, 3), "Q": (0, 4), "K": (0, 5),
        "p": (1, 0), "n": (1, 1), "b": (1, 2), "r": (1, 3), "q": (1, 4), "k": (1, 5),
    }
    parts = fen.split()
    board_str, stm_str = parts[0], parts[1]
    side = 0 if stm_str == "w" else 1

    rec = bytearray(SPKD_RECORD_BYTES)
    rec[32:64] = bytes([255] * 32)
    w_king = 0
    b_king = 60
    n = 0
    rank, file = 7, 0
    for ch in board_str:
        if ch == "/":
            rank -= 1
            file = 0
        elif "1" <= ch <= "8":
            file += ord(ch) - 48
        else:
            c, p = piece_map[ch]
            sq = rank * 8 + file
            if n < 32:
                rec[n] = sq
                rec[32 + n] = c * 6 + p
                n += 1
            if p == 5:
                if c == 0:
                    w_king = sq
                else:
                    b_king = sq
            file += 1

    rec[64] = n
    rec[65] = side
    rec[66] = w_king
    rec[67] = b_king
    rec[68] = wdl_x2
    rec[69] = 0
    struct.pack_into("<h", rec, 70, max(-30000, min(30000, cp_white)))
    return bytes(rec)


def run_self_test() -> int:
    """
    Synthesize a 200-sample SPKD dataset in /tmp, verify vectorized feature decoding
    bit-for-bit against verify_nnue.py for kb={1, 4, 8, 12}, verify FT/OUT clamping &
    factorizer padding invariance, train SPK2 (kb=4 H=512 screlu + kb=4->8 warm-start)
    AND SPK3 (kb=12 H=1024 pairwise + factorizer + WSD + power=2.5 + save-pt),
    cross-check float vs integer eval parity, and run verify_nnue.py on every export.
    """
    script_dir = os.path.dirname(os.path.abspath(__file__))
    verifier_path = os.path.join(script_dir, "verify_nnue.py")
    if not os.path.isfile(verifier_path):
        print(f"[FAIL] Verifier not found at {verifier_path}", file=sys.stderr)
        return 1

    # Import verify_nnue directly to cross-check vectorized SPKD decoding bit-for-bit
    sys.path.insert(0, script_dir)
    import verify_nnue  # type: ignore

    print("=== Spike SPK2 / SPK3 GPU Trainer Self-Test ===", flush=True)
    tmp_dir = tempfile.mkdtemp(prefix="spike_spk3_selftest_")
    try:
        # 1. Build 200 synthetic SPKD records covering all 8 material buckets, all 12 king buckets,
        #    both STM sides, both mirror sides, and positive/negative scores.
        base_fens = [
            (fen, ((i * 73) % 901) - 450, i % 3)
            for i, (_, fen) in enumerate(verify_nnue.TEST_FENS)
        ]
        # Add color- and file-mirrored variants for rich coverage
        expanded = []
        for fen, cp, wdl in base_fens:
            expanded.append((fen, cp, wdl))
            expanded.append((verify_nnue.mirror_fen_files(fen), cp, wdl))
            expanded.append((verify_nnue.mirror_fen_colors(fen), -cp, 2 - wdl))
        n_samples = 200
        samples = [expanded[i % len(expanded)] for i in range(n_samples)]

        spkd_bin = os.path.join(tmp_dir, "synth_200.bin")
        spkd_gz = os.path.join(tmp_dir, "synth_200.bin.gz")
        header = SPKD_HEADER_STRUCT.pack(SPKD_MAGIC, 1, SPKD_RECORD_BYTES, n_samples)
        payload = b"".join(_pack_fen_to_spkd_record(f, cp, wdl) for f, cp, wdl in samples)
        with open(spkd_bin, "wb") as f:
            f.write(header)
            f.write(payload)
        with gzip.open(spkd_gz, "wb") as gz:
            gz.write(header)
            gz.write(payload)

        recs_bin = load_spkd_dataset([spkd_bin])
        recs_gz = load_spkd_dataset([spkd_gz])
        assert np.array_equal(recs_bin, recs_gz), "Raw .bin and .bin.gz SPKD decode mismatch!"
        assert recs_bin.shape == (n_samples, SPKD_RECORD_BYTES)
        print("[PASS] SPKD .bin and .bin.gz loading verified identically", flush=True)

        # 2. Verify decode_spkd_batch bit-exactness against verify_nnue scalar math for kb in {1, 4, 8, 12}
        device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
        raw_t = torch.from_numpy(recs_bin).to(device)
        for kb in SUPPORTED_KING_BUCKETS:
            kb_lut, mir_lut = build_king_luts(kb, device)
            pad_idx = kb * BASE_INPUT_SIZE
            us_idx, them_idx, out_b, tgt = decode_spkd_batch(
                raw_t, kb_lut, mir_lut, pad_idx, wdl_weight=0.25
            )
            us_np = us_idx.cpu().numpy()
            th_np = them_idx.cpu().numpy()
            ob_np = out_b.cpu().numpy()
            tgt_np = tgt.cpu().numpy()

            for i, (fen, cp_w, wdl_x2) in enumerate(samples):
                stm, pieces = verify_nnue.parse_fen(fen)
                assert ob_np[i] == verify_nnue.output_bucket(len(pieces)), f"bucket mismatch at {i}"
                ksq = [-1, -1]
                for c, p, sq in pieces:
                    if p == 5:
                        ksq[c] = sq
                us_p, th_p = stm, 1 - stm
                u_kb, u_m = verify_nnue.king_bucket_and_mirror(us_p, ksq[us_p], kb)
                t_kb, t_m = verify_nnue.king_bucket_and_mirror(th_p, ksq[th_p], kb)
                exp_us = sorted(
                    verify_nnue.feature_index(us_p, u_kb, u_m, c, p, sq) for c, p, sq in pieces
                )
                exp_th = sorted(
                    verify_nnue.feature_index(th_p, t_kb, t_m, c, p, sq) for c, p, sq in pieces
                )
                got_us = sorted(int(x) for x in us_np[i] if x != pad_idx)
                got_th = sorted(int(x) for x in th_np[i] if x != pad_idx)
                assert got_us == exp_us, f"kb={kb} sample {i} us_idx mismatch: {got_us} != {exp_us}"
                assert got_th == exp_th, f"kb={kb} sample {i} them_idx mismatch: {got_th} != {exp_th}"

                cp_stm = cp_w if stm == 0 else -cp_w
                wdl_stm = (wdl_x2 * 0.5) if stm == 0 else (1.0 - wdl_x2 * 0.5)
                exp_tgt = 0.75 * (1.0 / (1.0 + math.exp(-cp_stm / float(SCALE)))) + 0.25 * wdl_stm
                assert abs(float(tgt_np[i]) - exp_tgt) < 1e-5, (
                    f"target mismatch at {i}: {tgt_np[i]} vs {exp_tgt}"
                )
        print(
            "[PASS] Vectorized SPKD decoding matches the legacy NNUE binary format bit-for-bit (kb=1,4,8,12)",
            flush=True,
        )

        # 2b. Verify FT_WEIGHT_CLAMP (7.9) vs OUT_WEIGHT_CLAMP (1.98) and factorizer padding preservation
        clamp_test_m = Spk2Nnue(king_buckets=12, hidden_size=512, arch="pairwise", use_factorizer=True).to(device)
        with torch.no_grad():
            clamp_test_m.ft_shared.weight[0, 0] = 5.0
            clamp_test_m.ft_shared.weight[1, 0] = 12.0
            clamp_test_m.ft_bucketed.weight[0, 0] = -4.5
            clamp_test_m.ft_bias[0] = 6.0
            clamp_test_m.out.weight[0, 0] = 5.0
            clamp_test_m.out.bias[0] = -5.0
            clamp_test_m.clamp_weights_()
            assert abs(float(clamp_test_m.ft_shared.weight[0, 0]) - 5.0) < 1e-6, "FT weight clipped below 7.9!"
            assert abs(float(clamp_test_m.ft_shared.weight[1, 0]) - FT_WEIGHT_CLAMP) < 1e-5
            assert abs(float(clamp_test_m.ft_bias[0]) - 6.0) < 1e-6, "FT bias clipped below 7.9!"
            assert abs(float(clamp_test_m.out.weight[0, 0]) - OUT_WEIGHT_CLAMP) < 1e-5
            assert abs(float(clamp_test_m.out.bias[0]) + OUT_WEIGHT_CLAMP) < 1e-5
            # Padding preservation: pad_idx == 12*768 has pad_idx % 768 == 0, must NOT add ft_shared[0]!
            pad_only = torch.full((1, 32), clamp_test_m.pad_idx, dtype=torch.int32, device=device)
            emb_pad = clamp_test_m._embed(pad_only)
            assert torch.allclose(emb_pad[0], clamp_test_m.ft_bias, atol=1e-6), (
                "Factorizer padding index leaked into feature 0!"
            )
        print("[PASS] FT clamp (7.9) / OUT clamp (1.98) & factorizer padding preservation verified", flush=True)

        # 3a. Train SPK2: kb=4, hidden=512, screlu (no factorizer)
        nnue_spk2_kb4 = os.path.join(tmp_dir, "selftest_spk2_kb4_h512.nnue")
        nnue_spk2_kb8 = os.path.join(tmp_dir, "selftest_spk2_kb8_h512.nnue")
        nnue_spk3_kb12 = os.path.join(tmp_dir, "selftest_spk3_kb12_h1024.nnue")
        pt_spk3 = os.path.join(tmp_dir, "selftest_spk3_kb12_h1024.pt")

        print("\n--- Self-Test Train 1: SPK2 (kb=4, hidden=512, screlu, no-factorizer, cosine) ---", flush=True)
        model_spk2_4, _ = train_model(
            records=recs_bin,
            king_buckets=4,
            hidden_size=512,
            epochs=2,
            batch_size=64,
            lr=0.004,
            min_lr_ratio=0.05,
            wdl_weight=0.25,
            val_split=0.1,
            out_path=nnue_spk2_kb4,
            arch="screlu",
            use_factorizer=False,
            loss_power=2.0,
            schedule="cosine",
            wd=0.01,
            seed=42,
        )

        print("\n--- Self-Test Train 2: SPK2 (kb=8, hidden=512, screlu, factorizer, warm-start kb=4->8) ---", flush=True)
        model_spk2_8, _ = train_model(
            records=recs_gz,
            king_buckets=8,
            hidden_size=512,
            epochs=2,
            batch_size=64,
            lr=0.004,
            min_lr_ratio=0.01,
            wdl_weight=0.25,
            val_split=0.1,
            out_path=nnue_spk2_kb8,
            arch="screlu",
            use_factorizer=True,
            loss_power=2.5,
            schedule="wsd",
            wd=0.01,
            resume_path=nnue_spk2_kb4,
            seed=43,
        )

        # 3b. Train SPK3: kb=12, hidden=1024, pairwise, factorizer, WSD, power=2.5, save-pt
        print("\n--- Self-Test Train 3: SPK3 (kb=12, hidden=1024, pairwise, factorizer, WSD, p=2.5) ---", flush=True)
        model_spk3_12, _ = train_model(
            records=recs_bin,
            king_buckets=12,
            hidden_size=1024,
            epochs=4,
            batch_size=64,
            lr=0.003,
            min_lr_ratio=0.01,
            wdl_weight=0.25,
            val_split=0.1,
            out_path=nnue_spk3_kb12,
            arch="pairwise",
            use_factorizer=True,
            loss_power=2.5,
            schedule="wsd",
            wd=0.01,
            save_pt=pt_spk3,
            seed=44,
        )
        assert os.path.isfile(pt_spk3), "Best .pt checkpoint missing!"
        assert os.path.isfile(_derive_ckpt_path(pt_spk3, "predecay")), "Pre-decay .pt checkpoint missing!"
        assert os.path.isfile(_derive_ckpt_path(pt_spk3, "final")), "Final .pt checkpoint missing!"
        print("[PASS] SPK3 .pt checkpoints (best, predecay, final) saved cleanly", flush=True)

        # 4. Cross-check float forward vs quantized verify_nnue.py evaluate_fen parity
        #    AND verify factorizer warm-start from .nnue preserves exact forward output!
        checks = [
            ("SPK2 kb=4 H=512", model_spk2_4, nnue_spk2_kb4),
            ("SPK2 kb=8 H=512", model_spk2_8, nnue_spk2_kb8),
            ("SPK3 kb=12 H=1024", model_spk3_12, nnue_spk3_kb12),
        ]
        for label, model_f, path in checks:
            q_model = verify_nnue.NnueModel.from_bytes(open(path, "rb").read())
            chk_unfact = Spk2Nnue(
                king_buckets=model_f.king_buckets,
                hidden_size=model_f.hidden_size,
                arch=model_f.arch,
                use_factorizer=False,
            ).to(device)
            load_warm_start(chk_unfact, path, device)
            chk_unfact.eval()

            chk_fact = Spk2Nnue(
                king_buckets=model_f.king_buckets,
                hidden_size=model_f.hidden_size,
                arch=model_f.arch,
                use_factorizer=True,
            ).to(device)
            load_warm_start(chk_fact, path, device)
            chk_fact.eval()

            kb_lut, mir_lut = build_king_luts(chk_unfact.king_buckets, device)
            max_q_diff = 0.0
            max_fact_diff = 0.0
            with torch.no_grad():
                for _, fen in verify_nnue.TEST_FENS:
                    q_cp, _, _, _ = q_model.evaluate_fen(fen)
                    rec = np.frombuffer(
                        _pack_fen_to_spkd_record(fen, 0, 1), dtype=np.uint8
                    ).reshape(1, 72).copy()
                    us_i, th_i, ob_t, _ = decode_spkd_batch(
                        torch.from_numpy(rec).to(device), kb_lut, mir_lut, chk_unfact.pad_idx, 0.25
                    )
                    f_cp = float(chk_unfact.forward_logits(us_i, th_i, ob_t).item()) * SCALE
                    ff_cp = float(chk_fact.forward_logits(us_i, th_i, ob_t).item()) * SCALE
                    max_q_diff = max(max_q_diff, abs(f_cp - q_cp))
                    max_fact_diff = max(max_fact_diff, abs(f_cp - ff_cp))
            assert max_q_diff <= 2.5, f"{label} float-vs-quantized eval diverged: max_diff={max_q_diff:.3f} cp"
            assert max_fact_diff <= 1e-3, f"{label} factorizer resume diverged: max_diff={max_fact_diff:.6f} cp"
            print(
                f"[PASS] {label} float vs integer eval parity: max |diff| = {max_q_diff:.3f} cp "
                f"(factorizer resume diff = {max_fact_diff:.6f} cp)",
                flush=True,
            )

        # 5. Run standalone verify_nnue.py subprocess on all exported .nnue files
        for path in (nnue_spk2_kb4, nnue_spk2_kb8, nnue_spk3_kb12):
            print(f"\n--- Running verify_nnue.py on {os.path.basename(path)} ---", flush=True)
            proc = subprocess.run([sys.executable, verifier_path, "--file", path], check=False)
            if proc.returncode != 0:
                print(f"[FAIL] verify_nnue.py failed on {path} (exit {proc.returncode})", file=sys.stderr)
                return proc.returncode

        print("\n=== ALL SELF-TESTS PASSED ===", flush=True)
        return 0
    finally:
        shutil.rmtree(tmp_dir, ignore_errors=True)


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def parse_args(argv: Optional[Sequence[str]] = None) -> argparse.Namespace:
    ap = argparse.ArgumentParser(
        description=(
            "Blazing-fast PyTorch CUDA/ROCm GPU trainer for Spike SPK2 (SCReLU) & SPK3 (Pairwise) NNUE "
            "(kb in {1,4,8,12}, hidden in {512,768,1024})."
        )
    )
    ap.add_argument(
        "--data",
        action="extend",
        nargs="+",
        default=[],
        help="Input SPKD dataset path(s) or globs (.bin, .bin.gz, .bin.zst). Can be repeated.",
    )
    ap.add_argument(
        "--arch",
        choices=list(SUPPORTED_ARCHS),
        default="screlu",
        help="Network architecture: screlu (exports SPK2, default) or pairwise (exports SPK3)",
    )
    ap.add_argument(
        "--king-buckets",
        type=int,
        choices=list(SUPPORTED_KING_BUCKETS),
        default=8,
        help="Number of king buckets: 1, 4, 8 (default), or 12",
    )
    ap.add_argument(
        "--hidden",
        type=int,
        choices=list(SUPPORTED_HIDDEN_SIZES),
        default=512,
        help="Hidden layer size per perspective: 512 (default), 768, or 1024",
    )
    ap.add_argument(
        "--factorizer",
        action=argparse.BooleanOptionalAction,
        default=None,
        help="768 input feature factorizer (default: ON when king_buckets > 1, --no-factorizer to disable)",
    )
    ap.add_argument("--epochs", type=int, default=40, help="Training epochs (default: 40)")
    ap.add_argument(
        "--batch",
        "--batch-size",
        dest="batch",
        type=int,
        default=16384,
        help="Mini-batch size (default: 16384)",
    )
    ap.add_argument("--lr", type=float, default=0.004, help="Peak AdamW learning rate (default: 0.004)")
    ap.add_argument(
        "--schedule",
        choices=["wsd", "cosine"],
        default="wsd",
        help="LR schedule: wsd (3%% warmup, 72%% constant, 25%% cosine decay; default) or cosine",
    )
    ap.add_argument(
        "--min-lr-ratio",
        type=float,
        default=0.01,
        help="Final LR ratio relative to --lr at end of decay (default: 0.01)",
    )
    ap.add_argument(
        "--wd",
        "--weight-decay",
        dest="wd",
        type=float,
        default=0.01,
        help="Decoupled AdamW weight decay on bucketed FT & output weights (0.1x on shared FT, 0 on biases; default: 0.01)",
    )
    ap.add_argument(
        "--loss-power",
        type=float,
        default=2.5,
        help="Power loss exponent p in |pred - target|^p (default: 2.5; 2.0 = MSE)",
    )
    ap.add_argument(
        "--wdl",
        "--wdl-weight",
        "--wdl-lambda",
        dest="wdl",
        type=float,
        default=0.25,
        help="WDL blend weight in [0, 1], applied only to records with a known result (outcome byte <= 2) (default: 0.25)",
    )
    ap.add_argument(
        "--target-k",
        type=float,
        default=float(SCALE),
        help="Centipawn-to-sigmoid target scale K (default: 400.0)",
    )
    ap.add_argument(
        "--fit-k",
        action="store_true",
        help="Fit dataset optimal K minimizing |sigmoid(cp/K) - wdl|^p on up to 500k samples and use as target K",
    )
    ap.add_argument(
        "--val-split",
        type=float,
        default=0.02,
        help="Contiguous tail validation split fraction (default: 0.02)",
    )
    ap.add_argument(
        "--out",
        default="spike_gen3.nnue",
        help="Output quantized SPK2/SPK3 .nnue path (default: spike_gen3.nnue)",
    )
    ap.add_argument(
        "--resume",
        default="",
        help="Optional warm-start from existing .nnue (SPK3/SPK2/legacy) or .pt checkpoint",
    )
    ap.add_argument(
        "--resume-full",
        default="",
        help="Resume exact epoch, optimizer, scheduler, and scaler from a crash-safe _latest.pt checkpoint",
    )
    ap.add_argument(
        "--max-samples",
        type=int,
        default=0,
        help="Optional cap on loaded positions, 0 = load all (default: 0)",
    )
    ap.add_argument(
        "--amp",
        choices=["auto", "bf16", "fp16", "off"],
        default="auto",
        help="CUDA/ROCm mixed-precision mode (default: auto -> bf16 if supported else fp16)",
    )
    ap.add_argument(
        "--preload-gpu",
        choices=["auto", "on", "off"],
        default="auto",
        help="Preload packed uint8 SPKD dataset directly into GPU VRAM (default: auto)",
    )
    ap.add_argument("--seed", type=int, default=42, help="Random seed (default: 42)")
    ap.add_argument(
        "--save-pt",
        "--save-ckpt",
        dest="save_pt",
        default="",
        help="Optional path to save best, pre-decay (WSD), and final PyTorch .pt checkpoints",
    )
    ap.add_argument(
        "--self-test",
        action="store_true",
        help="Run end-to-end synthetic SPKD self-test (SPK2 kb=4/8 + SPK3 kb=12 H=1024 + verify_nnue.py)",
    )
    return ap.parse_args(argv)


def main(argv: Optional[Sequence[str]] = None) -> int:
    args = parse_args(argv)
    if args.self_test:
        return run_self_test()

    if not args.data:
        print("Error: --data is required unless --self-test is set.", file=sys.stderr)
        return 2

    paths = resolve_data_paths(args.data)
    records = load_spkd_dataset(paths, max_samples=args.max_samples)
    validate_outcome_blend(records, args.wdl)
    train_model(
        records=records,
        king_buckets=args.king_buckets,
        hidden_size=args.hidden,
        epochs=args.epochs,
        batch_size=args.batch,
        lr=args.lr,
        min_lr_ratio=args.min_lr_ratio,
        wdl_weight=args.wdl,
        val_split=args.val_split,
        out_path=args.out,
        arch=args.arch,
        use_factorizer=args.factorizer,
        loss_power=args.loss_power,
        schedule=args.schedule,
        wd=args.wd,
        target_k=args.target_k,
        fit_k=args.fit_k,
        resume_path=args.resume,
        resume_full=args.resume_full,
        amp_mode=args.amp,
        preload_gpu_mode=args.preload_gpu,
        seed=args.seed,
        save_pt=args.save_pt,
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
