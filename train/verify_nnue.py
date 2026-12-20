#!/usr/bin/env python3
"""
Standalone verifier for Spike's Multi-Bucket quantized i16 NNUE binaries.

Uses ONLY Python standard library (no PyTorch or NumPy required).
Matches `src/nnue.rs` byte-for-byte and seamlessly supports ALL THREE formats:
  1. Legacy v1 (headerless, 803,856 bytes):
       - king_buckets = 1, no horizontal mirroring, SCReLU activation
       - (768 -> 512)x2 -> 8 output buckets
  2. SPK2 v2 (16-byte header + payload, SCReLU activation):
       - Header: b"SPK2" + king_buckets:u16 + hidden:u16 + out_buckets:u16
                 + qa:u16 + qb:u16 + scale:u16 (or 6 zero bytes in Gen-2 SPK2)
       - king_buckets in {1, 4, 8, 12} (with horizontal mirroring when king_buckets > 1)
       - (768 * king_buckets -> hidden)x2 -> 8 output buckets (hidden in {512, 768, 1024} or arbitrary)
       - For kb=4, hidden=512: 16 + 1,581,576 * 2 = 3,163,168 bytes
       - For kb=8, hidden=512: 16 + 3,154,440 * 2 = 6,308,896 bytes
       - For kb=8, hidden=768: 16 + 4,731,656 * 2 = 9,463,328 bytes
  3. SPK3 v3 (16-byte header + payload, Pairwise CReLU activation):
       - Header: b"SPK3" + king_buckets:u16 + hidden:u16 + out_buckets:u16
                 + qa:u16 + qb:u16 + scale:u16
       - king_buckets in {1, 4, 8, 12} (with horizontal mirroring when king_buckets > 1)
       - Pairwise activation splits each perspective's H-dim accumulator into
         a = acc[0..H/2], b = acc[H/2..H], producing H/2 outputs per perspective:
         clamp(a, 0, QA) * clamp(b, 0, QA)
       - out_weights[b][0..2][H/2] (half the size of SPK2), interleaved with out_bias[b]
       - For kb=12, hidden=1024: 16 + 9,446,408 * 2 = 18,892,832 bytes

Common parameters:
  - BASE_INPUT_SIZE = 768
  - HIDDEN_SIZE     = 512 (default; SPK2/SPK3 support 512 / 768 / 1024 or arbitrary even hidden)
  - OUTPUT_BUCKETS  = 8   (output_bucket(pc) = min(max(pc - 2, 0) // 4, 7))
  - QA = 255, QB = 64, SCALE = 400
  - Little-endian i16 payload layout:
      1. ft_weights[king_buckets * 768][hidden]
      2. ft_bias[hidden]
      3. For each bucket b in 0..8:
           out_weights[b][0][out_per_persp]   (STM / us; H for SPK2/Legacy, H/2 for SPK3)
           out_weights[b][1][out_per_persp]   (NSTM / them)
           out_bias[b]                        (1 i16)

Usage:
    # Generate a synthetic SPK2 (king_buckets=4) test NNUE, verify it, and clean up:
    python3 train/verify_nnue.py

    # Generate and verify a synthetic SPK3 (king_buckets=12, hidden=1024) test NNUE:
    python3 train/verify_nnue.py --format spk3 --king-buckets 12 --hidden 1024

    # Generate and verify a synthetic legacy v1 (king_buckets=1) test NNUE:
    python3 train/verify_nnue.py --king-buckets 1

    # Validate an existing NNUE (auto-detects legacy v1 vs SPK2 v2 vs SPK3 v3):
    python3 train/verify_nnue.py --file nets/spike.nnue

    # Also cross-check bit-exact parity against compiled Spike binary:
    python3 train/verify_nnue.py --file nets/spike.nnue --check-engine
"""

from __future__ import annotations

import argparse
import array
import math
import os
import struct
import subprocess
import sys
import tempfile
from typing import Dict, List, Optional, Sequence, Tuple

BASE_INPUT_SIZE = 768
INPUT_SIZE = BASE_INPUT_SIZE  # Backward-compatible alias
HIDDEN_SIZE = 512
OUTPUT_BUCKETS = 8
QA = 255
QB = 64
SCALE = 400

SPK2_MAGIC = b"SPK2"
SPK3_MAGIC = b"SPK3"
SPK2_HEADER_BYTES = 16
SPK3_HEADER_BYTES = 16
SPK2_HEADER_STRUCT = struct.Struct("<4sHHHHHH")
SUPPORTED_KING_BUCKETS = (1, 4, 8, 12)

NUM_FT_BIAS = HIDDEN_SIZE                                  # 512 (default/legacy)
NUM_BUCKET_WEIGHTS = 2 * HIDDEN_SIZE                       # 1,024 (default/legacy)
NUM_BUCKET_I16 = NUM_BUCKET_WEIGHTS + 1                    # 1,025 (default/legacy)
NUM_OUT_WEIGHTS = OUTPUT_BUCKETS * NUM_BUCKET_WEIGHTS      # 8,192 (default/legacy)

LEGACY_TOTAL_I16 = (
    BASE_INPUT_SIZE * HIDDEN_SIZE + NUM_FT_BIAS + OUTPUT_BUCKETS * NUM_BUCKET_I16
)  # 401,928
LEGACY_PAYLOAD_BYTES = LEGACY_TOTAL_I16 * 2                # 803,856
PAYLOAD_BYTES = LEGACY_PAYLOAD_BYTES                       # Backward-compatible alias


def expected_i16_count(
    king_buckets: int,
    hidden_size: int = HIDDEN_SIZE,
    is_spk3: bool = False,
) -> int:
    out_per_persp = (hidden_size // 2) if is_spk3 else hidden_size
    return (
        king_buckets * BASE_INPUT_SIZE * hidden_size
        + hidden_size
        + OUTPUT_BUCKETS * (2 * out_per_persp + 1)
    )


def expected_file_bytes(
    king_buckets: int,
    is_spk2: bool,
    hidden_size: int = HIDDEN_SIZE,
    is_spk3: bool = False,
) -> int:
    header = SPK2_HEADER_BYTES if (is_spk2 or is_spk3) else 0
    return header + expected_i16_count(king_buckets, hidden_size, is_spk3=is_spk3) * 2


PIECE_MAP = {
    "P": (0, 0), "N": (0, 1), "B": (0, 2), "R": (0, 3), "Q": (0, 4), "K": (0, 5),
    "p": (1, 0), "n": (1, 1), "b": (1, 2), "r": (1, 3), "q": (1, 4), "k": (1, 5),
}

# Covers all 8 material buckets (0..7), all 4/8/12 king buckets (0..3 / 0..7 / 0..11),
# both mirror sides (0, 7), plus material & STM ordering checks.
TEST_FENS: List[Tuple[str, str]] = [
    ("bucket0_kp_w", "8/8/4k3/8/8/4P3/4K3/8 w - - 0 1"),                                         #  3 pcs -> b0 (kb4: 1/2, kb8: 3/5, kb12: 5/7)
    ("bucket0_kb2_w", "8/5p2/3k2p1/8/2K5/8/5P2/8 w - - 0 1"),                                    #  5 pcs -> b0 (kb4: 2/2, kb8: 5/5, kb12: 9/7)
    ("kb8_flank_mid", "8/5p2/6k1/8/6K1/1P6/5P2/8 w - - 0 1"),                                    #  5 pcs -> b0 (kb4: 2/2, kb8: 4/4, kb12: 8/6)
    ("kb8_deep_k", "8/3K4/5p2/8/8/5P2/2k5/8 b - - 0 1"),                                         #  4 pcs -> b0 (kb4: 3/3, kb8: 7/7, kb12: 11/11)
    ("kb12_corner_w", "7k/5pp1/8/4P3/8/8/PP6/K7 w - - 0 1"),                                     #  7 pcs -> b1 (kb4: 0/0, kb8: 0/0, kb12: 0/0)
    ("bucket1_rk_w", "8/5pk1/6p1/8/3R4/5P2/5PK1/r7 w - - 0 1"),                                  #  8 pcs -> b1 (kb4: 0/0, kb8: 2/2, kb12: 4/4)
    ("bucket2_end_b", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 b - - 0 1"),                              # 10 pcs -> b2 (kb4: 3/3, kb8: 6/6, kb12: 10/10)
    ("bucket3_mid_w", "2r3k1/5ppp/p3p3/8/3P4/4PN2/P4PPP/2R3K1 w - - 0 1"),                       # 16 pcs -> b3 (kb4: 0/0, kb8: 0/0, kb12: 1/1)
    ("bucket4_mid_b", "3r2k1/pp3ppp/2n1pn2/8/3P4/2NB1N2/PP3PPP/3R2K1 b - - 0 1"),                # 21 pcs -> b4
    ("bucket6_qcas_w", "2kr3r/ppp2ppp/2n1bn2/3qp3/3P4/2N1BN2/PPP1QPPP/1K1R3R w - - 0 1"),        # 26 pcs -> b6 (kb4: 0/1, kb8: 0/1, kb12: 1/2)
    ("bucket5_mid_w", "r2q1rk1/pp2bppp/2n1pn2/8/3P4/2NB1N2/P3QPPP/R4RK1 w - - 0 1"),             # 25 pcs -> b5
    ("bucket6_opn_b", "r1bq1rk1/pp2bppp/4pn2/3p4/3P4/2NBP3/PP3PPP/R1BQ1RK1 b - - 0 1"),          # 28 pcs -> b6
    ("startpos_w", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),                  # 32 pcs -> b7 (kb12: 3/3)
    ("startpos_b", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1"),                  # 32 pcs -> b7
    ("white_up_q_w", "rnb1kbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2"),              # 31 pcs -> b7
    ("white_up_q_b", "rnb1kbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 2"),              # 31 pcs -> b7
    ("black_up_q_w", "rnbqkbnr/pppp1ppp/8/4p3/8/8/PPPPPPPP/RNB1KBNR w KQkq - 0 2"),              # 31 pcs -> b7
    ("black_up_q_b", "rnbqkbnr/pppp1ppp/8/4p3/8/8/PPPPPPPP/RNB1KBNR b KQkq - 0 2"),              # 31 pcs -> b7
    ("kiwipete_w", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"),      # 32 pcs -> b7
]


def wrapping_add_i16(a: int, b: int) -> int:
    v = (a + b) & 0xFFFF
    return v - 0x10000 if v >= 0x8000 else v


def wrapping_mul_i16(a: int, b: int) -> int:
    v = (a * b) & 0xFFFF
    return v - 0x10000 if v >= 0x8000 else v


def rust_div_i32(a: int, b: int) -> int:
    """Exact Rust signed integer division (truncates toward zero, unlike Python //)."""
    q, _ = divmod(abs(a), abs(b))
    return -q if (a < 0) ^ (b < 0) else q


def king_bucket_and_mirror(perspective: int, king_sq: int, king_buckets: int) -> Tuple[int, int]:
    """Exact match to src/nnue.rs::king_bucket_and_mirror (supports kb in {1, 4, 8, 12})."""
    if king_buckets <= 1:
        return (0, 0)
    rel_sq = king_sq if perspective == 0 else (king_sq ^ 56)
    file = rel_sq & 7
    rank = rel_sq >> 3
    mirror = 7 if file >= 4 else 0
    mfile = file ^ mirror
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
    return (min(bucket, king_buckets - 1), mirror)


def feature_index(
    perspective: int,
    king_bucket: int,
    mirror: int,
    piece_color: int,
    piece: int,
    sq: int,
) -> int:
    """Exact match to src/nnue.rs::feature_index."""
    rel_color = 0 if perspective == piece_color else 1
    rel_sq = (sq if perspective == 0 else (sq ^ 56)) ^ mirror
    return king_bucket * BASE_INPUT_SIZE + rel_color * 384 + piece * 64 + rel_sq


def output_bucket(piece_count: int) -> int:
    """Exact match to src/nnue.rs::output_bucket."""
    return min(max(piece_count - 2, 0) // 4, OUTPUT_BUCKETS - 1)


def parse_fen(fen: str) -> Tuple[int, List[Tuple[int, int, int]]]:
    """Return (side_to_move, list of (color, piece, sq))."""
    parts = fen.split()
    board_str, stm_str = parts[0], parts[1]
    stm = 0 if stm_str == "w" else 1
    pieces: List[Tuple[int, int, int]] = []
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
            pieces.append((c, p, sq))
            file += 1
    return stm, pieces


def mirror_fen_colors(fen: str) -> str:
    """
    Vertically mirror ranks, swap piece colors, and flip side to move.
    For Spike's perspective NNUE (both v1 and SPK2 v2), evaluate(fen) MUST equal
    evaluate(mirror_fen_colors(fen)).
    """
    parts = fen.split()
    ranks = parts[0].split("/")
    mirrored_ranks = [r.swapcase() for r in reversed(ranks)]
    new_stm = "b" if parts[1] == "w" else "w"
    rest = parts[2:] if len(parts) > 2 else ["-", "-", "0", "1"]
    return " ".join(["/".join(mirrored_ranks), new_stm, "-", "-", *rest[2:]])


def mirror_fen_files(fen: str) -> str:
    """
    Horizontally mirror files (a<->h, b<->g, c<->f, d<->e) keeping colors & STM unchanged.
    For SPK2 with king_buckets > 1 (horizontal mirroring enabled), evaluate(fen) MUST equal
    evaluate(mirror_fen_files(fen)).
    """
    parts = fen.split()
    ranks = parts[0].split("/")
    mirrored_ranks = [r[::-1] for r in ranks]
    rest = parts[2:] if len(parts) > 2 else ["-", "-", "0", "1"]
    return " ".join(["/".join(mirrored_ranks), parts[1], "-", "-", *rest[2:]])


def inspect_header(data: bytes) -> Tuple[str, int, int, int, int, Tuple[int, int, int]]:
    """
    Detect NNUE format from raw bytes, matching src/nnue.rs::parse_bytes.

    Returns:
        (fmt, king_buckets, hidden_size, out_buckets, payload_offset, (qa, qb, scale))
        where fmt is one of "legacy", "spk2", or "spk3".
    """
    if len(data) >= SPK2_HEADER_BYTES and data[:4] in (SPK2_MAGIC, SPK3_MAGIC):
        magic, kb, hid, ob, qa, qb, scale = SPK2_HEADER_STRUCT.unpack_from(data, 0)
        fmt = "spk3" if magic == SPK3_MAGIC else "spk2"
        if hid == 0 or ob != OUTPUT_BUCKETS or kb not in SUPPORTED_KING_BUCKETS:
            raise ValueError(
                f"Unsupported {fmt.upper()} dims: kb={kb}, hidden={hid}, out_buckets={ob}"
            )
        if fmt == "spk3" and (hid % 2 != 0):
            raise ValueError(f"Unsupported SPK3 hidden_size={hid} (must be even)")
        return fmt, kb, hid, ob, SPK2_HEADER_BYTES, (qa, qb, scale)
    if len(data) >= LEGACY_PAYLOAD_BYTES:
        return "legacy", 1, HIDDEN_SIZE, OUTPUT_BUCKETS, 0, (0, 0, 0)
    raise ValueError(
        f"NNUE file too small: got {len(data)} bytes, expected >= {LEGACY_PAYLOAD_BYTES}"
    )


class NnueModel:
    """Pure-Python representation of src/nnue.rs::NnueNetwork (v1 legacy, SPK2 v2, and SPK3 v3)."""

    def __init__(
        self,
        ft_weights: array.array,
        ft_bias: array.array,
        out_weights: List[array.array],
        out_bias: List[int],
        king_buckets: int = 1,
        is_spk2: bool = False,
        hidden_size: int = HIDDEN_SIZE,
        header_meta: Tuple[int, int, int] = (QA, QB, SCALE),
        is_spk3: bool = False,
    ):
        if king_buckets not in SUPPORTED_KING_BUCKETS:
            raise ValueError(
                f"Unsupported king_buckets={king_buckets} (expected one of {SUPPORTED_KING_BUCKETS})"
            )
        if hidden_size <= 0:
            raise ValueError(f"Unsupported hidden_size={hidden_size} (must be > 0)")
        if is_spk3 and (hidden_size % 2 != 0):
            raise ValueError(f"SPK3 requires even hidden_size, got {hidden_size}")
        if is_spk2 and is_spk3:
            raise ValueError("Cannot set both is_spk2=True and is_spk3=True")
        if (king_buckets > 1 or hidden_size != HIDDEN_SIZE) and not (is_spk2 or is_spk3):
            raise ValueError("Legacy headerless format only supports king_buckets=1 and hidden=512")

        out_per_persp = (hidden_size // 2) if is_spk3 else hidden_size
        num_ft_weights = king_buckets * BASE_INPUT_SIZE * hidden_size
        num_bucket_weights = 2 * out_per_persp
        assert len(ft_weights) == num_ft_weights
        assert len(ft_bias) == hidden_size
        assert len(out_weights) == OUTPUT_BUCKETS
        assert all(len(w) == num_bucket_weights for w in out_weights)
        assert len(out_bias) == OUTPUT_BUCKETS
        self.king_buckets = king_buckets
        self.hidden_size = hidden_size
        self.out_per_persp = out_per_persp
        self.is_spk2 = is_spk2
        self.is_spk3 = is_spk3
        self.fmt = "spk3" if is_spk3 else ("spk2" if is_spk2 else "legacy")
        self.header_meta = header_meta
        self.ft_weights = ft_weights
        self.ft_bias = ft_bias
        self.out_weights = out_weights
        self.out_bias = out_bias

    @property
    def format_name(self) -> str:
        if self.is_spk3:
            return f"SPK3 v3 Pairwise (kb={self.king_buckets}, hidden={self.hidden_size})"
        if self.is_spk2:
            return f"SPK2 v2 SCReLU (kb={self.king_buckets}, hidden={self.hidden_size})"
        return "Legacy v1 (headerless, kb=1, hidden=512)"

    @property
    def expected_bytes(self) -> int:
        return expected_file_bytes(
            self.king_buckets, self.is_spk2, self.hidden_size, is_spk3=self.is_spk3
        )

    @classmethod
    def from_bytes(cls, data: bytes) -> "NnueModel":
        fmt, kb, hid, _, payload_off, meta = inspect_header(data)
        is_spk2 = fmt == "spk2"
        is_spk3 = fmt == "spk3"
        out_per_persp = (hid // 2) if is_spk3 else hid
        num_ft_weights = kb * BASE_INPUT_SIZE * hid
        num_bucket_weights = 2 * out_per_persp
        total_i16 = expected_i16_count(kb, hid, is_spk3=is_spk3)
        expected_len = payload_off + total_i16 * 2
        if len(data) < expected_len:
            raise ValueError(
                f"NNUE file truncated: got {len(data)} bytes, expected >= {expected_len}"
            )

        vals = array.array("h")
        vals.frombytes(data[payload_off:expected_len])
        if sys.byteorder != "little":
            vals.byteswap()

        off = 0
        ft_weights = vals[off : off + num_ft_weights]
        off += num_ft_weights
        ft_bias = vals[off : off + hid]
        off += hid

        out_weights: List[array.array] = []
        out_bias: List[int] = []
        for _ in range(OUTPUT_BUCKETS):
            out_weights.append(vals[off : off + num_bucket_weights])
            off += num_bucket_weights
            out_bias.append(int(vals[off]))
            off += 1
        assert off == total_i16

        return cls(
            ft_weights=ft_weights,
            ft_bias=ft_bias,
            out_weights=out_weights,
            out_bias=out_bias,
            king_buckets=kb,
            is_spk2=is_spk2,
            hidden_size=hid,
            header_meta=meta,
            is_spk3=is_spk3,
        )

    def to_bytes(self) -> bytes:
        qa_h, qb_h, scale_h = self.header_meta
        if self.is_spk3:
            header = SPK2_HEADER_STRUCT.pack(
                SPK3_MAGIC, self.king_buckets, self.hidden_size, OUTPUT_BUCKETS, qa_h, qb_h, scale_h
            )
        elif self.is_spk2:
            header = SPK2_HEADER_STRUCT.pack(
                SPK2_MAGIC, self.king_buckets, self.hidden_size, OUTPUT_BUCKETS, qa_h, qb_h, scale_h
            )
        else:
            header = b""
        buf = array.array("h")
        buf.extend(self.ft_weights)
        buf.extend(self.ft_bias)
        for b in range(OUTPUT_BUCKETS):
            buf.extend(self.out_weights[b])
            buf.append(self.out_bias[b])
        if sys.byteorder != "little":
            buf.byteswap()
        raw = header + buf.tobytes()
        assert len(raw) == self.expected_bytes
        return raw

    def evaluate_fen(self, fen: str) -> Tuple[int, int, bool, bool]:
        """
        Evaluate a FEN using exact src/nnue.rs integer SCReLU (Legacy/SPK2) or
        Pairwise CReLU (SPK3) arithmetic.

        Returns:
            (eval_cp_stm, bucket, scalar_avx2_match, acc_wrapped)
        """
        stm, pieces = parse_fen(fen)
        bucket = output_bucket(len(pieces))
        hid = self.hidden_size

        king_sq = [-1, -1]
        for c, p, sq in pieces:
            if p == 5:
                king_sq[c] = sq
        if king_sq[0] < 0 or king_sq[1] < 0:
            raise ValueError(f"FEN missing king(s): {fen}")

        w_kb, w_mirror = king_bucket_and_mirror(0, king_sq[0], self.king_buckets)
        b_kb, b_mirror = king_bucket_and_mirror(1, king_sq[1], self.king_buckets)

        white_acc = list(self.ft_bias)
        black_acc = list(self.ft_bias)
        acc_wrapped = False

        ft_w = self.ft_weights
        for c, p, sq in pieces:
            wi = feature_index(0, w_kb, w_mirror, c, p, sq) * hid
            bi = feature_index(1, b_kb, b_mirror, c, p, sq) * hid
            for j in range(hid):
                ws = white_acc[j] + ft_w[wi + j]
                bs = black_acc[j] + ft_w[bi + j]
                if ws < -32768 or ws > 32767 or bs < -32768 or bs > 32767:
                    acc_wrapped = True
                white_acc[j] = wrapping_add_i16(white_acc[j], ft_w[wi + j])
                black_acc[j] = wrapping_add_i16(black_acc[j], ft_w[bi + j])

        if stm == 0:
            us_acc, them_acc = white_acc, black_acc
        else:
            us_acc, them_acc = black_acc, white_acc

        out_w = self.out_weights[bucket]
        out_b = self.out_bias[bucket]

        if self.is_spk3:
            half = hid // 2
            us_sum_scalar = 0
            them_sum_scalar = 0
            us_sum_avx2 = 0
            them_sum_avx2 = 0
            for j in range(half):
                ca_u = max(0, min(QA, us_acc[j]))
                cb_u = max(0, min(QA, us_acc[half + j]))
                wu = out_w[j]
                us_sum_scalar += cb_u * (ca_u * wu)
                # Mirror AVX2: _mm256_madd_epi16(cb, _mm256_mullo_epi16(ca, w))
                us_sum_avx2 += cb_u * wrapping_mul_i16(ca_u, wu)

                ca_t = max(0, min(QA, them_acc[j]))
                cb_t = max(0, min(QA, them_acc[half + j]))
                wt = out_w[half + j]
                them_sum_scalar += cb_t * (ca_t * wt)
                them_sum_avx2 += cb_t * wrapping_mul_i16(ca_t, wt)

            eval_cp = rust_div_i32(
                (rust_div_i32(us_sum_scalar, QA) + rust_div_i32(them_sum_scalar, QA) + out_b) * SCALE,
                QA * QB,
            )
            avx2_match = (us_sum_scalar == us_sum_avx2) and (them_sum_scalar == them_sum_avx2)
            return eval_cp, bucket, avx2_match, acc_wrapped

        sum_scalar = 0
        sum_avx2 = 0
        for j in range(hid):
            cu = max(0, min(QA, us_acc[j]))
            ct = max(0, min(QA, them_acc[j]))
            wu = out_w[j]
            wt = out_w[hid + j]

            sum_scalar += cu * cu * wu + ct * ct * wt
            # Mirror AVX2: _mm256_madd_epi16(clamped, _mm256_mullo_epi16(clamped, w))
            sum_avx2 += cu * wrapping_mul_i16(cu, wu) + ct * wrapping_mul_i16(ct, wt)

        eval_cp = rust_div_i32((rust_div_i32(sum_scalar, QA) + out_b) * SCALE, QA * QB)
        return eval_cp, bucket, (sum_scalar == sum_avx2), acc_wrapped


def generate_synthetic_nnue(
    out_path: str,
    king_buckets: int = 4,
    is_spk2: Optional[bool] = None,
    hidden_size: int = HIDDEN_SIZE,
    is_spk3: bool = False,
) -> NnueModel:
    """
    Create a deterministic, realistic synthetic Multi-Bucket NNUE for verification.

    By default generates SPK2 v2 with king_buckets=4, hidden_size=512. Passing
    king_buckets=1 and hidden_size=512 generates a legacy v1 headerless binary
    (unless is_spk2=True or is_spk3=True is explicitly requested).

    Features:
      - Exercises all king buckets (1, 4, 8, or 12) with distinct per-king-bucket weights
      - Exercises all `hidden_size` hidden neurons (SCReLU for SPK2/Legacy, Pairwise CReLU for SPK3)
      - Exercises all 8 output buckets with distinct per-bucket weights and biases
      - Includes positive & negative ft_weights, ft_bias, out_weights, and non-zero out_bias
      - Encodes material + piece-square incentives so stronger sides score higher
      - Keeps all out_weights inside [-127, 127] (|w| <= 128) for guaranteed AVX2 i16 safety
    """
    if king_buckets not in SUPPORTED_KING_BUCKETS:
        raise ValueError(
            f"Unsupported king_buckets={king_buckets} (expected one of {SUPPORTED_KING_BUCKETS})"
        )
    if hidden_size <= 0:
        raise ValueError(f"Unsupported hidden_size={hidden_size} (must be > 0)")
    if is_spk3:
        if hidden_size % 2 != 0:
            raise ValueError(f"SPK3 requires even hidden_size, got {hidden_size}")
        is_spk2 = False
    elif is_spk2 is None:
        is_spk2 = (king_buckets > 1) or (hidden_size != HIDDEN_SIZE)

    piece_strength = [10, 32, 33, 50, 90, 0]  # P, N, B, R, Q, K

    out_per_persp = (hidden_size // 2) if is_spk3 else hidden_size
    num_ft_weights = king_buckets * BASE_INPUT_SIZE * hidden_size
    num_bucket_weights = 2 * out_per_persp
    ft_weights = array.array("h", [0] * num_ft_weights)
    ft_bias = array.array("h", [0] * hidden_size)
    out_weights = [array.array("h", [0] * num_bucket_weights) for _ in range(OUTPUT_BUCKETS)]
    out_bias: List[int] = [0] * OUTPUT_BUCKETS

    # Biases spanning values so some neurons clamp to 0 and some activate
    for j in range(hidden_size):
        ft_bias[j] = 40 + ((j * 13) % 55) - 20  # in [20, 74]

    # Material + square-aware weights across all king buckets and all hidden neurons
    for kb in range(king_buckets):
        kb_off = kb * BASE_INPUT_SIZE
        kb_mod = kb * 2
        for rel_c in range(2):
            sign = 1 if rel_c == 0 else -1
            for p in range(6):
                base = piece_strength[p]
                for sq in range(64):
                    feat = kb_off + rel_c * 384 + p * 64 + sq
                    row_off = feat * hidden_size
                    rank = sq >> 3
                    file = sq & 7
                    center_bonus = 3 - abs(file - 3) + (rank if rel_c == 0 else (7 - rank)) // 2
                    for j in range(hidden_size):
                        if j % 4 == 0:
                            val = sign * (base // 2 + center_bonus + kb_mod)
                        elif j % 4 == 1:
                            val = -sign * (base // 3 + ((sq + kb) % 5))
                        elif j % 4 == 2:
                            # Exercises negative clamping and square parity
                            val = ((feat * 17 + j * 7) % 19) - 9 + sign * (base // 4)
                        else:
                            val = sign * ((base * 3) // 8) - (((j + kb) % 7) - 3)
                        ft_weights[row_off + j] = max(-500, min(500, val))

    # Distinct per-bucket output weights & biases across all 8 buckets, strictly within [-127, 127]
    for b in range(OUTPUT_BUCKETS):
        bw = out_weights[b]
        for j in range(out_per_persp):
            if j % 4 == 0:
                wu = 16 + ((j + b * 3) % 16) + b
            elif j % 4 == 1:
                wu = -(12 + ((j + b * 5) % 13) + b)
            elif j % 4 == 2:
                wu = (9 + b) if ((j + b) % 8 == 2) else -(7 + b)
            else:
                wu = 10 + ((j + b * 7) % 9) + b
            bw[j] = max(-127, min(127, wu))
            bw[out_per_persp + j] = max(-127, min(127, -wu // 2))
        # Distinct non-zero tempo bias per bucket (~ +5 to +13 cp)
        out_bias[b] = 204 + b * 48

    model = NnueModel(
        ft_weights=ft_weights,
        ft_bias=ft_bias,
        out_weights=out_weights,
        out_bias=out_bias,
        king_buckets=king_buckets,
        is_spk2=bool(is_spk2),
        hidden_size=hidden_size,
        header_meta=(QA, QB, SCALE) if (is_spk2 or is_spk3) else (0, 0, 0),
        is_spk3=is_spk3,
    )
    raw = model.to_bytes()
    out_dir = os.path.dirname(os.path.abspath(out_path))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    with open(out_path, "wb") as f:
        f.write(raw)
    return model


def array_stats(arr: Sequence[int]) -> Dict[str, float]:
    n = len(arr)
    mn = min(arr)
    mx = max(arr)
    mean = sum(arr) / n
    var = sum((x - mean) ** 2 for x in arr) / n
    nz = sum(1 for x in arr if x != 0)
    return {
        "min": float(mn),
        "max": float(mx),
        "mean": mean,
        "std": math.sqrt(var),
        "nonzero_pct": 100.0 * nz / n,
    }


def find_default_engine() -> Optional[str]:
    script_dir = os.path.dirname(os.path.abspath(__file__))
    candidates = [
        os.path.join(script_dir, "..", "target", "release", "spike"),
        os.path.join(script_dir, "..", "target", "debug", "spike"),
    ]
    for c in candidates:
        c_abs = os.path.abspath(c)
        if os.path.isfile(c_abs) and os.access(c_abs, os.X_OK):
            return c_abs
    return None


def cross_check_engine(
    engine_path: str, nnue_path: str, fens: List[Tuple[str, str]]
) -> Tuple[bool, Dict[str, int], List[str]]:
    """Run UCI EvalFile + position + eval on Spike and return per-FEN centipawn scores."""
    cmds = ["uci", f"setoption name EvalFile value {os.path.abspath(nnue_path)}", "isready"]
    for _, fen in fens:
        cmds.append(f"position fen {fen}")
        cmds.append("eval")
    cmds.append("quit")

    proc = subprocess.run(
        [engine_path],
        input="\n".join(cmds) + "\n",
        text=True,
        capture_output=True,
        timeout=30,
        check=False,
    )
    lines = proc.stdout.splitlines()
    errors: List[str] = []
    loaded = False
    evals: List[int] = []

    for line in lines:
        if "NNUE load error:" in line:
            errors.append(line.strip())
        elif "Loaded NNUE from" in line:
            loaded = True
        elif line.startswith("static eval:"):
            # "static eval: 123 cp"
            toks = line.split()
            evals.append(int(toks[2]))

    if not loaded:
        errors.append(
            f"Engine did not confirm NNUE load (was it compiled with --features nnue? "
            f"returncode={proc.returncode})"
        )
    if len(evals) != len(fens):
        errors.append(f"Expected {len(fens)} eval lines from engine, got {len(evals)}")

    result = {name: val for (name, _), val in zip(fens, evals)}
    return (len(errors) == 0), result, errors


def verify_file(
    path: str,
    engine_path: Optional[str] = None,
    expect_material_ordering: bool = False,
) -> bool:
    ok = True
    print(f"=== Verifying NNUE: {path} ===")

    if not os.path.isfile(path):
        print(f"[FAIL] File not found: {path}")
        return False

    with open(path, "rb") as f:
        data = f.read()

    size = len(data)
    try:
        fmt, kb, hid, ob, payload_off, header_meta = inspect_header(data)
    except ValueError as exc:
        print(f"[FAIL] {exc}")
        return False

    is_spk2 = fmt == "spk2"
    is_spk3 = fmt == "spk3"
    has_header = is_spk2 or is_spk3
    total_i16 = expected_i16_count(kb, hid, is_spk3=is_spk3)
    expected_bytes = expected_file_bytes(kb, is_spk2, hid, is_spk3=is_spk3)
    input_total = kb * BASE_INPUT_SIZE
    qa_h, qb_h, scale_h = header_meta
    if is_spk3:
        meta_str = f"qa={qa_h}, qb={qb_h}, scale={scale_h}"
        fmt_label = f"SPK3 v3 Pairwise (kb={kb}, hidden={hid}, header={SPK3_HEADER_BYTES}B, {meta_str})"
    elif is_spk2:
        meta_str = f"qa={qa_h}, qb={qb_h}, scale={scale_h}" if header_meta != (0, 0, 0) else "meta=legacy-zero"
        fmt_label = f"SPK2 v2 SCReLU (kb={kb}, hidden={hid}, header={SPK2_HEADER_BYTES}B, {meta_str})"
    else:
        fmt_label = "Legacy v1 (headerless, kb=1, hidden=512)"
    if is_spk3:
        arch_str = (
            f"({kb}x{BASE_INPUT_SIZE}={input_total}->{hid}->{hid // 2}pw)x2->{ob}"
            if kb > 1
            else f"({BASE_INPUT_SIZE}->{hid}->{hid // 2}pw)x2->{ob}"
        )
    else:
        arch_str = (
            f"({kb}x{BASE_INPUT_SIZE}={input_total}->{hid})x2->{ob}"
            if kb > 1
            else f"({BASE_INPUT_SIZE}->{hid})x2->{ob}"
        )

    print(f"Format   : {fmt_label}")
    print(
        f"File size: {size:,} bytes "
        f"(expected={expected_bytes:,} bytes = {payload_off}B hdr + {total_i16:,} i16, "
        f"arch={arch_str})"
    )

    if has_header and header_meta not in ((0, 0, 0), (QA, QB, SCALE)):
        print(
            f"[WARN] Non-standard {fmt.upper()} quant header (qa={qa_h}, qb={qb_h}, scale={scale_h}); "
            f"expected (0, 0, 0) or ({QA}, {QB}, {SCALE})"
        )

    if size < expected_bytes:
        print(f"[FAIL] File smaller than expected size ({size:,} < {expected_bytes:,} bytes)")
        return False
    elif size == expected_bytes:
        print(
            f"[PASS] Exact byte size matches src/nnue.rs "
            f"({payload_off}B hdr + {total_i16:,} i16 = {expected_bytes:,} bytes)"
        )
    else:
        print(
            f"[WARN] File has {size - expected_bytes:,} extra trailing bytes beyond {expected_bytes:,}"
        )

    try:
        model = NnueModel.from_bytes(data)
    except ValueError as exc:
        print(f"[FAIL] {exc}")
        return False

    # Round-trip serialization check
    if model.to_bytes() != data[:expected_bytes]:
        print("[FAIL] Binary round-trip serialization mismatch!")
        ok = False

    # Verify output_bucket formula boundary mapping
    expected_buckets = [
        (0, 0), (1, 0), (2, 0), (5, 0),
        (6, 1), (9, 1),
        (10, 2), (13, 2),
        (14, 3), (17, 3),
        (18, 4), (21, 4),
        (22, 5), (25, 5),
        (26, 6), (29, 6),
        (30, 7), (32, 7), (36, 7),
    ]
    for pc, exp_b in expected_buckets:
        got_b = output_bucket(pc)
        if got_b != exp_b:
            print(f"[FAIL] output_bucket({pc}) = {got_b}, expected {exp_b}")
            ok = False

    # Verify king_bucket_and_mirror formula boundary mapping (matches src/nnue.rs)
    kb_cases = [
        # (persp, king_sq, kb_count, expected_bucket, expected_mirror)
        (0, 0, 1, 0, 0),   # a1, legacy kb=1
        (0, 6, 1, 0, 0),   # g1, legacy kb=1
        (1, 62, 1, 0, 0),  # g8, legacy kb=1
        (0, 0, 4, 0, 0),   # a1 -> flank, no mirror
        (0, 9, 4, 0, 0),   # b2 -> flank, no mirror
        (0, 6, 4, 0, 7),   # g1 -> flank, mirrored
        (0, 15, 4, 0, 7),  # h2 -> flank, mirrored
        (0, 2, 4, 1, 0),   # c1 -> center, no mirror
        (0, 11, 4, 1, 0),  # d2 -> center, no mirror
        (0, 4, 4, 1, 7),   # e1 -> center, mirrored
        (0, 13, 4, 1, 7),  # f2 -> center, mirrored
        (0, 16, 4, 2, 0),  # a3 -> ranks 3..4, no mirror
        (0, 31, 4, 2, 7),  # h4 -> ranks 3..4, mirrored
        (0, 32, 4, 3, 0),  # a5 -> ranks 5..8, no mirror
        (0, 63, 4, 3, 7),  # h8 -> ranks 5..8, mirrored
        (1, 56, 4, 0, 0),  # a8 (black rel a1) -> flank, no mirror
        (1, 62, 4, 0, 7),  # g8 (black rel g1) -> flank, mirrored
        (1, 60, 4, 1, 7),  # e8 (black rel e1) -> center, mirrored
        (1, 51, 4, 1, 0),  # d7 (black rel d2) -> center, no mirror
        (1, 34, 4, 2, 0),  # c5 (black rel c4) -> ranks 3..4, no mirror
        (1, 29, 4, 3, 7),  # f4 (black rel f5) -> ranks 5..8, mirrored
        # kb=8 full 8-bucket boundary checks
        (0, 0, 8, 0, 0),   # a1 -> rank 0 flank, no mirror
        (0, 6, 8, 0, 7),   # g1 -> rank 0 flank, mirrored
        (0, 2, 8, 1, 0),   # c1 -> rank 0 center, no mirror
        (0, 4, 8, 1, 7),   # e1 -> rank 0 center, mirrored
        (0, 9, 8, 2, 0),   # b2 -> rank 1 flank, no mirror
        (0, 15, 8, 2, 7),  # h2 -> rank 1 flank, mirrored
        (0, 11, 8, 3, 0),  # d2 -> rank 1 center, no mirror
        (0, 12, 8, 3, 7),  # e2 -> rank 1 center, mirrored
        (0, 16, 8, 4, 0),  # a3 -> ranks 2..3 flank, no mirror
        (0, 30, 8, 4, 7),  # g4 -> ranks 2..3 flank, mirrored
        (0, 18, 8, 5, 0),  # c3 -> ranks 2..3 center, no mirror
        (0, 28, 8, 5, 7),  # e4 -> ranks 2..3 center, mirrored
        (0, 32, 8, 6, 0),  # a5 -> ranks 4..5, no mirror
        (0, 47, 8, 6, 7),  # h6 -> ranks 4..5, mirrored
        (0, 48, 8, 7, 0),  # a7 -> ranks 6..7, no mirror
        (0, 63, 8, 7, 7),  # h8 -> ranks 6..7, mirrored
        (1, 62, 8, 0, 7),  # g8 (black rel g1) -> rank 0 flank, mirrored
        (1, 60, 8, 1, 7),  # e8 (black rel e1) -> rank 0 center, mirrored
        (1, 54, 8, 2, 7),  # g7 (black rel g2) -> rank 1 flank, mirrored
        (1, 51, 8, 3, 0),  # d7 (black rel d2) -> rank 1 center, no mirror
        (1, 46, 8, 4, 7),  # g6 (black rel g3) -> ranks 2..3 flank, mirrored
        (1, 34, 8, 5, 0),  # c5 (black rel c4) -> ranks 2..3 center, no mirror
        (1, 29, 8, 6, 7),  # f4 (black rel f5) -> ranks 4..5, mirrored
        (1, 10, 8, 7, 0),  # c2 (black rel c7) -> ranks 6..7, no mirror
        # kb=12 full 12-bucket boundary checks (separates a1, b1, c1, d1 on rank 0)
        (0, 0, 12, 0, 0),   # a1 -> rank 0, mfile 0, no mirror
        (0, 7, 12, 0, 7),   # h1 -> rank 0, mfile 0, mirrored
        (0, 1, 12, 1, 0),   # b1 -> rank 0, mfile 1, no mirror
        (0, 6, 12, 1, 7),   # g1 -> rank 0, mfile 1, mirrored
        (0, 2, 12, 2, 0),   # c1 -> rank 0, mfile 2, no mirror
        (0, 5, 12, 2, 7),   # f1 -> rank 0, mfile 2, mirrored
        (0, 3, 12, 3, 0),   # d1 -> rank 0, mfile 3, no mirror
        (0, 4, 12, 3, 7),   # e1 -> rank 0, mfile 3, mirrored
        (0, 8, 12, 4, 0),   # a2 -> rank 1 flank, no mirror
        (0, 15, 12, 4, 7),  # h2 -> rank 1 flank, mirrored
        (0, 10, 12, 5, 0),  # c2 -> rank 1 center, no mirror
        (0, 12, 12, 5, 7),  # e2 -> rank 1 center, mirrored
        (0, 16, 12, 6, 0),  # a3 -> rank 2 flank, no mirror
        (0, 22, 12, 6, 7),  # g3 -> rank 2 flank, mirrored
        (0, 18, 12, 7, 0),  # c3 -> rank 2 center, no mirror
        (0, 20, 12, 7, 7),  # e3 -> rank 2 center, mirrored
        (0, 24, 12, 8, 0),  # a4 -> rank 3 flank, no mirror
        (0, 30, 12, 8, 7),  # g4 -> rank 3 flank, mirrored
        (0, 26, 12, 9, 0),  # c4 -> rank 3 center, no mirror
        (0, 28, 12, 9, 7),  # e4 -> rank 3 center, mirrored
        (0, 32, 12, 10, 0), # a5 -> ranks 4..5, no mirror
        (0, 47, 12, 10, 7), # h6 -> ranks 4..5, mirrored
        (0, 48, 12, 11, 0), # a7 -> ranks 6..7, no mirror
        (0, 63, 12, 11, 7), # h8 -> ranks 6..7, mirrored
        (1, 56, 12, 0, 0),  # a8 (black rel a1) -> rank 0, mfile 0
        (1, 63, 12, 0, 7),  # h8 (black rel h1) -> rank 0, mfile 0, mirrored
        (1, 62, 12, 1, 7),  # g8 (black rel g1) -> rank 0, mfile 1, mirrored
        (1, 58, 12, 2, 0),  # c8 (black rel c1) -> rank 0, mfile 2
        (1, 60, 12, 3, 7),  # e8 (black rel e1) -> rank 0, mfile 3, mirrored
        (1, 54, 12, 4, 7),  # g7 (black rel g2) -> rank 1 flank, mirrored
        (1, 51, 12, 5, 0),  # d7 (black rel d2) -> rank 1 center
        (1, 46, 12, 6, 7),  # g6 (black rel g3) -> rank 2 flank, mirrored
        (1, 43, 12, 7, 0),  # d6 (black rel d3) -> rank 2 center
        (1, 38, 12, 8, 7),  # g5 (black rel g4) -> rank 3 flank, mirrored
        (1, 34, 12, 9, 0),  # c5 (black rel c4) -> rank 3 center
        (1, 29, 12, 10, 7), # f4 (black rel f5) -> ranks 4..5, mirrored
        (1, 10, 12, 11, 0), # c2 (black rel c7) -> ranks 6..7
    ]
    for persp, ksq, kbc, exp_kb, exp_m in kb_cases:
        got_kb, got_m = king_bucket_and_mirror(persp, ksq, kbc)
        if (got_kb, got_m) != (exp_kb, exp_m):
            print(
                f"[FAIL] king_bucket_and_mirror({persp}, {ksq}, {kbc}) = "
                f"({got_kb}, {got_m}), expected ({exp_kb}, {exp_m})"
            )
            ok = False

    # Verify rust_div_i32 matches C/Rust truncation-toward-zero int(x / d) on signed i32 values
    for test_x in (
        0, 1, -1, 254, -254, 255, -255, 256, -256,
        16319, -16319, 16320, -16320, 16321, -16321,
        2_000_000_000, -2_000_000_000, 2_147_483_647, -2_147_483_647,
    ):
        for test_d in (QA, QA * QB):
            if rust_div_i32(test_x, test_d) != int(test_x / test_d):
                print(
                    f"[FAIL] rust_div_i32({test_x}, {test_d})={rust_div_i32(test_x, test_d)} "
                    f"!= int(x/d)={int(test_x / test_d)}"
                )
                ok = False

    # Weight statistics & sanity checks
    ft_w_s = array_stats(model.ft_weights)
    ft_b_s = array_stats(model.ft_bias)
    all_out_w = array.array("h")
    for bw in model.out_weights:
        all_out_w.extend(bw)
    out_w_s = array_stats(all_out_w)

    print(
        f"ft_weights : min={ft_w_s['min']:7.0f} max={ft_w_s['max']:7.0f} "
        f"mean={ft_w_s['mean']:+7.2f} std={ft_w_s['std']:6.2f} nz={ft_w_s['nonzero_pct']:5.1f}% "
        f"({model.king_buckets} king bucket{'s' if model.king_buckets != 1 else ''})"
    )
    if model.king_buckets > 1:
        stride = BASE_INPUT_SIZE * model.hidden_size
        for k in range(model.king_buckets):
            ks = array_stats(model.ft_weights[k * stride : (k + 1) * stride])
            print(
                f"  kb[{k}]     : w=[{ks['min']:+5.0f}, {ks['max']:+5.0f}] "
                f"mean={ks['mean']:+7.2f} std={ks['std']:6.2f} nz={ks['nonzero_pct']:5.1f}%"
            )
    print(
        f"ft_bias    : min={ft_b_s['min']:7.0f} max={ft_b_s['max']:7.0f} "
        f"mean={ft_b_s['mean']:+7.2f} std={ft_b_s['std']:6.2f} nz={ft_b_s['nonzero_pct']:5.1f}%"
    )
    print(
        f"out_weights: min={out_w_s['min']:7.0f} max={out_w_s['max']:7.0f} "
        f"mean={out_w_s['mean']:+7.2f} std={out_w_s['std']:6.2f} nz={out_w_s['nonzero_pct']:5.1f}% "
        f"(all {OUTPUT_BUCKETS} buckets)"
    )
    for b in range(OUTPUT_BUCKETS):
        bs = array_stats(model.out_weights[b])
        ob_val = model.out_bias[b]
        print(
            f"  bucket[{b}] : w=[{bs['min']:+4.0f}, {bs['max']:+4.0f}] "
            f"std={bs['std']:5.2f} nz={bs['nonzero_pct']:5.1f}% | "
            f"bias={ob_val:+6d} ({ob_val * SCALE / (QA * QB):+6.1f} cp)"
        )

    if ft_w_s["nonzero_pct"] == 0.0 or out_w_s["nonzero_pct"] == 0.0:
        print("[FAIL] Degenerate all-zero weights detected")
        ok = False
    else:
        print("[PASS] Non-degenerate weight tensors")

    max_abs_out = max(abs(int(out_w_s["min"])), abs(int(out_w_s["max"])))
    if max_abs_out > 128:
        print(
            f"[FAIL] max(|out_weights|) = {max_abs_out} > 128! "
            f"AVX2 _mm256_mullo_epi16(clamped[0..255], w) will overflow signed i16!"
        )
        ok = False
    else:
        print(f"[PASS] AVX2 i16 multiply safety: max(|out_weights|) = {max_abs_out} <= 128")

    # Exact integer evaluation across test positions + perspective/file mirror symmetry
    act_label = "Pairwise CReLU (SPK3)" if model.is_spk3 else "SCReLU"
    print(f"\n--- Exact Integer {act_label} Inference (src/nnue.rs math) ---")
    py_scores: Dict[str, int] = {}
    buckets_seen = set()
    king_buckets_seen = set()
    mirrors_seen = set()
    any_avx2_mismatch = False
    any_acc_wrap = False
    any_color_mirror_mismatch = False
    any_file_mirror_mismatch = False

    for name, fen in TEST_FENS:
        _, pieces = parse_fen(fen)
        ksq = [-1, -1]
        for c, p, sq in pieces:
            if p == 5:
                ksq[c] = sq
        w_kb, w_m = king_bucket_and_mirror(0, ksq[0], model.king_buckets)
        b_kb, b_m = king_bucket_and_mirror(1, ksq[1], model.king_buckets)
        king_buckets_seen.update((w_kb, b_kb))
        mirrors_seen.update((w_m, b_m))

        cp, bucket, avx2_ok, wrapped = model.evaluate_fen(fen)
        cmir_cp, cmir_bucket, _, _ = model.evaluate_fen(mirror_fen_colors(fen))
        py_scores[name] = cp
        buckets_seen.add(bucket)
        if not avx2_ok:
            any_avx2_mismatch = True
        if wrapped:
            any_acc_wrap = True
        if cp != cmir_cp or bucket != cmir_bucket:
            any_color_mirror_mismatch = True

        extra_str = ""
        if model.king_buckets > 1:
            fmir_cp, fmir_bucket, _, _ = model.evaluate_fen(mirror_fen_files(fen))
            if cp != fmir_cp or bucket != fmir_bucket:
                any_file_mirror_mismatch = True
            extra_str = f" | hmir={fmir_cp:+6d} cp | kb=({w_kb}/{w_m},{b_kb}/{b_m})"

        if abs(cp) > 30000:
            print(f"[FAIL] Unreasonable eval magnitude on {name}: {cp} cp")
            ok = False
        print(
            f"  {name:14s} [b{bucket}]: {cp:+6d} cp (STM) | cmir={cmir_cp:+6d} cp"
            f"{extra_str} | avx2_eq={avx2_ok} | acc_wrap={wrapped}"
        )

    if len(buckets_seen) != OUTPUT_BUCKETS:
        print(f"[FAIL] Test suite covered only buckets {sorted(buckets_seen)}, expected 0..{OUTPUT_BUCKETS - 1}")
        ok = False
    else:
        print(f"[PASS] All {OUTPUT_BUCKETS} material output buckets (0..{OUTPUT_BUCKETS - 1}) verified")

    if model.king_buckets > 1:
        if len(king_buckets_seen) != model.king_buckets or mirrors_seen != {0, 7}:
            print(
                f"[FAIL] Test suite king-bucket coverage incomplete: "
                f"kb={sorted(king_buckets_seen)}, mirrors={sorted(mirrors_seen)}"
            )
            ok = False
        else:
            print(
                f"[PASS] All {model.king_buckets} king buckets (0..{model.king_buckets - 1}) "
                f"and both horizontal mirror states (0, 7) verified"
            )

    if any_avx2_mismatch:
        print("[FAIL] Scalar vs AVX2 i16 dot-product divergence detected!")
        ok = False
    else:
        print(f"[PASS] Scalar and AVX2 {act_label} integer arithmetic match bit-for-bit")

    if any_acc_wrap:
        print("[WARN] i16 accumulator wrapped on at least one test position")
    else:
        print("[PASS] No i16 accumulator overflow on test suite")

    if any_color_mirror_mismatch:
        print("[FAIL] Color-mirror perspective symmetry invariant violated!")
        ok = False
    else:
        print("[PASS] Color-mirror perspective symmetry holds identically on all positions")

    if model.king_buckets > 1:
        if any_file_mirror_mismatch:
            print("[FAIL] Horizontal file-mirror symmetry invariant violated!")
            ok = False
        else:
            print("[PASS] Horizontal file-mirror symmetry holds identically on all positions")

    if expect_material_ordering:
        if not (py_scores["white_up_q_w"] > py_scores["startpos_w"] > py_scores["black_up_q_w"]):
            print(
                f"[FAIL] Synthetic material ordering failed: "
                f"white_up_q={py_scores['white_up_q_w']}, startpos={py_scores['startpos_w']}, "
                f"black_up_q={py_scores['black_up_q_w']}"
            )
            ok = False
        elif not (py_scores["black_up_q_b"] > py_scores["startpos_b"] > py_scores["white_up_q_b"]):
            print("[FAIL] Synthetic Black-to-move material ordering failed")
            ok = False
        else:
            print("[PASS] Synthetic material & side-to-move sign ordering verified")

    # Optional cross-check against compiled Rust Spike engine
    if engine_path:
        print(f"\n--- Cross-Checking Against Rust Engine: {engine_path} ---")
        eng_ok, eng_scores, errs = cross_check_engine(engine_path, path, TEST_FENS)
        if not eng_ok:
            for e in errs:
                print(f"[FAIL] {e}")
            ok = False
        else:
            all_exact = True
            for name, _ in TEST_FENS:
                p_cp = py_scores[name]
                r_cp = eng_scores[name]
                match = p_cp == r_cp
                if not match:
                    all_exact = False
                status = "OK" if match else "MISMATCH"
                print(f"  {name:14s}: python={p_cp:+6d} cp | rust={r_cp:+6d} cp [{status}]")
            if all_exact:
                print("[PASS] Bit-exact 0 cp agreement between Python verifier and Rust src/nnue.rs!")
            else:
                print("[FAIL] Eval mismatch between Python verifier and Rust engine!")
                ok = False

    print(f"\nResult: {'PASS' if ok else 'FAIL'}")
    return ok


def main() -> int:
    ap = argparse.ArgumentParser(
        description=(
            "Verify Spike Multi-Bucket quantized i16 NNUE files "
            "(supports legacy v1 headerless, SPK2 v2 SCReLU, and SPK3 v3 Pairwise CReLU; stdlib-only)."
        )
    )
    ap.add_argument(
        "positional_file",
        nargs="?",
        default="",
        help="Optional .nnue file path to verify (same as --file)",
    )
    ap.add_argument(
        "--file",
        default="",
        help="Path to an existing .nnue file to verify (auto-detects legacy v1 vs SPK2 v2 vs SPK3 v3)",
    )
    ap.add_argument(
        "--generate",
        default="",
        help="Generate a synthetic test .nnue at this path and verify it",
    )
    ap.add_argument(
        "--king-buckets",
        type=int,
        choices=list(SUPPORTED_KING_BUCKETS),
        default=4,
        help="King buckets for synthetic generation: 1, 4 (default), 8, or 12",
    )
    ap.add_argument(
        "--hidden",
        type=int,
        default=HIDDEN_SIZE,
        help="Hidden layer size for synthetic generation (default: 512; e.g. 512, 768, 1024)",
    )
    ap.add_argument(
        "--format",
        choices=["auto", "spk2", "spk3", "legacy"],
        default="auto",
        help="Binary format for synthetic generation (default: auto -> spk2 for kb>1 or hidden!=512)",
    )
    ap.add_argument(
        "--engine",
        default="",
        help="Path to compiled Spike binary for live Rust bit-exact cross-check",
    )
    ap.add_argument(
        "--check-engine",
        action="store_true",
        help="Auto-detect target/release/spike and cross-check live Rust inference",
    )
    args = ap.parse_args()

    engine_path: Optional[str] = args.engine or None
    if not engine_path and args.check_engine:
        engine_path = find_default_engine()
        if not engine_path:
            print("[WARN] --check-engine requested, but no compiled spike binary was found.")

    if args.format == "legacy" and (args.king_buckets != 1 or args.hidden != HIDDEN_SIZE):
        print("[FAIL] --format legacy only supports --king-buckets 1 --hidden 512")
        return 1
    synth_is_spk3 = args.format == "spk3"
    synth_is_spk2 = (
        False
        if synth_is_spk3
        else (
            (args.king_buckets > 1 or args.hidden != HIDDEN_SIZE)
            if args.format == "auto"
            else (args.format == "spk2")
        )
    )

    target_file = args.file or args.positional_file

    if args.generate:
        generate_synthetic_nnue(
            args.generate,
            king_buckets=args.king_buckets,
            is_spk2=synth_is_spk2,
            hidden_size=args.hidden,
            is_spk3=synth_is_spk3,
        )
        ok = verify_file(
            args.generate,
            engine_path=engine_path,
            expect_material_ordering=True,
        )
        return 0 if ok else 1

    if target_file:
        ok = verify_file(
            target_file,
            engine_path=engine_path,
            expect_material_ordering=False,
        )
        return 0 if ok else 1

    # Default mode: generate a temporary synthetic NNUE, verify it, clean up
    with tempfile.NamedTemporaryFile(prefix="spike_synth_", suffix=".nnue", delete=False) as tf:
        tmp_path = tf.name
    try:
        generate_synthetic_nnue(
            tmp_path,
            king_buckets=args.king_buckets,
            is_spk2=synth_is_spk2,
            hidden_size=args.hidden,
            is_spk3=synth_is_spk3,
        )
        ok = verify_file(
            tmp_path,
            engine_path=engine_path,
            expect_material_ordering=True,
        )
        return 0 if ok else 1
    finally:
        if os.path.exists(tmp_path):
            os.remove(tmp_path)


if __name__ == "__main__":
    sys.exit(main())
