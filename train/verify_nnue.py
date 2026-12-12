#!/usr/bin/env python3
"""
Standalone verifier for Spike's Multi-Bucket quantized i16 NNUE binaries.

Uses ONLY Python standard library (no PyTorch or NumPy required).
Matches `src/nnue.rs` byte-for-byte:
  - INPUT_SIZE     = 768
  - HIDDEN_SIZE    = 512
  - OUTPUT_BUCKETS = 8   (output_bucket(pc) = min(max(pc - 2, 0) // 4, 7))
  - QA = 255, QB = 64, SCALE = 400
  - Little-endian i16 layout:
      1. ft_weights[768][512]          (393,216 i16 = 786,432 bytes)
      2. ft_bias[512]                  (    512 i16 =   1,024 bytes)
      3. For each bucket b in 0..8:
           out_weights[b][0][512]      (    512 i16 =   1,024 bytes, STM / us)
           out_weights[b][1][512]      (    512 i16 =   1,024 bytes, NSTM / them)
           out_bias[b]                 (      1 i16 =       2 bytes)
      Total = 401,928 i16 = 803,856 bytes.

Usage:
    # Generate a synthetic test NNUE, verify it in pure Python, and clean up:
    python3 train/verify_nnue.py

    # Validate an existing trained NNUE:
    python3 train/verify_nnue.py --file spike.nnue

    # Also cross-check bit-exact parity against compiled Spike binary:
    python3 train/verify_nnue.py --file spike.nnue --check-engine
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

INPUT_SIZE = 768
HIDDEN_SIZE = 512
OUTPUT_BUCKETS = 8
QA = 255
QB = 64
SCALE = 400

NUM_FT_WEIGHTS = INPUT_SIZE * HIDDEN_SIZE                  # 393,216
NUM_FT_BIAS = HIDDEN_SIZE                                  # 512
NUM_BUCKET_WEIGHTS = 2 * HIDDEN_SIZE                       # 1,024
NUM_BUCKET_I16 = NUM_BUCKET_WEIGHTS + 1                    # 1,025
NUM_OUT_WEIGHTS = OUTPUT_BUCKETS * NUM_BUCKET_WEIGHTS      # 8,192
NUM_TOTAL_I16 = NUM_FT_WEIGHTS + NUM_FT_BIAS + OUTPUT_BUCKETS * NUM_BUCKET_I16  # 401,928

PAYLOAD_BYTES = NUM_TOTAL_I16 * 2                          # 803,856

PIECE_MAP = {
    "P": (0, 0), "N": (0, 1), "B": (0, 2), "R": (0, 3), "Q": (0, 4), "K": (0, 5),
    "p": (1, 0), "n": (1, 1), "b": (1, 2), "r": (1, 3), "q": (1, 4), "k": (1, 5),
}

# Covers all 8 material buckets (0..7) plus material & STM ordering checks.
TEST_FENS: List[Tuple[str, str]] = [
    ("bucket0_kp_w", "8/8/4k3/8/8/4P3/4K3/8 w - - 0 1"),                                         #  3 pcs -> b0
    ("bucket1_rk_w", "8/5pk1/6p1/8/3R4/5P2/5PK1/r7 w - - 0 1"),                                  #  8 pcs -> b1
    ("bucket2_end_b", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 b - - 0 1"),                              # 10 pcs -> b2
    ("bucket3_mid_w", "2r3k1/5ppp/p3p3/8/3P4/4PN2/P4PPP/2R3K1 w - - 0 1"),                       # 16 pcs -> b3
    ("bucket4_mid_b", "3r2k1/pp3ppp/2n1pn2/8/3P4/2NB1N2/PP3PPP/3R2K1 b - - 0 1"),                # 21 pcs -> b4
    ("bucket5_mid_w", "r2q1rk1/pp2bppp/2n1pn2/8/3P4/2NB1N2/P3QPPP/R4RK1 w - - 0 1"),             # 25 pcs -> b5
    ("bucket6_opn_b", "r1bq1rk1/pp2bppp/4pn2/3p4/3P4/2NBP3/PP3PPP/R1BQ1RK1 b - - 0 1"),          # 28 pcs -> b6
    ("startpos_w", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"),                  # 32 pcs -> b7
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


def feature_index(perspective: int, piece_color: int, piece: int, sq: int) -> int:
    """Exact match to src/nnue.rs::feature_index."""
    rel_color = 0 if perspective == piece_color else 1
    rel_sq = sq if perspective == 0 else (sq ^ 56)
    return rel_color * 384 + piece * 64 + rel_sq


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
    For Spike's perspective NNUE, evaluate(fen) MUST equal evaluate(mirror_fen_colors(fen)).
    """
    parts = fen.split()
    ranks = parts[0].split("/")
    mirrored_ranks = [r.swapcase() for r in reversed(ranks)]
    new_stm = "b" if parts[1] == "w" else "w"
    rest = parts[2:] if len(parts) > 2 else ["-", "-", "0", "1"]
    return " ".join(["/".join(mirrored_ranks), new_stm, "-", "-", *rest[2:]])


class NnueModel:
    """Pure-Python representation of src/nnue.rs::NnueNetwork."""

    def __init__(
        self,
        ft_weights: array.array,
        ft_bias: array.array,
        out_weights: List[array.array],
        out_bias: List[int],
    ):
        assert len(ft_weights) == NUM_FT_WEIGHTS
        assert len(ft_bias) == NUM_FT_BIAS
        assert len(out_weights) == OUTPUT_BUCKETS
        assert all(len(w) == NUM_BUCKET_WEIGHTS for w in out_weights)
        assert len(out_bias) == OUTPUT_BUCKETS
        self.ft_weights = ft_weights
        self.ft_bias = ft_bias
        self.out_weights = out_weights
        self.out_bias = out_bias

    @classmethod
    def from_bytes(cls, data: bytes) -> "NnueModel":
        if len(data) < PAYLOAD_BYTES:
            raise ValueError(
                f"Data too short: {len(data)} bytes < {PAYLOAD_BYTES} payload bytes"
            )
        vals = array.array("h")
        vals.frombytes(data[:PAYLOAD_BYTES])
        if sys.byteorder != "little":
            vals.byteswap()

        off = 0
        ft_weights = vals[off : off + NUM_FT_WEIGHTS]
        off += NUM_FT_WEIGHTS
        ft_bias = vals[off : off + NUM_FT_BIAS]
        off += NUM_FT_BIAS

        out_weights: List[array.array] = []
        out_bias: List[int] = []
        for _ in range(OUTPUT_BUCKETS):
            out_weights.append(vals[off : off + NUM_BUCKET_WEIGHTS])
            off += NUM_BUCKET_WEIGHTS
            out_bias.append(int(vals[off]))
            off += 1
        assert off == NUM_TOTAL_I16

        return cls(
            ft_weights=ft_weights,
            ft_bias=ft_bias,
            out_weights=out_weights,
            out_bias=out_bias,
        )

    def to_bytes(self) -> bytes:
        buf = array.array("h")
        buf.extend(self.ft_weights)
        buf.extend(self.ft_bias)
        for b in range(OUTPUT_BUCKETS):
            buf.extend(self.out_weights[b])
            buf.append(self.out_bias[b])
        if sys.byteorder != "little":
            buf.byteswap()
        raw = buf.tobytes()
        assert len(raw) == PAYLOAD_BYTES
        return raw

    def evaluate_fen(self, fen: str) -> Tuple[int, int, bool, bool]:
        """
        Evaluate a FEN using exact src/nnue.rs integer SCReLU arithmetic.

        Returns:
            (eval_cp_stm, bucket, scalar_avx2_match, acc_wrapped)
        """
        stm, pieces = parse_fen(fen)
        bucket = output_bucket(len(pieces))
        white_acc = list(self.ft_bias)
        black_acc = list(self.ft_bias)
        acc_wrapped = False

        ft_w = self.ft_weights
        for c, p, sq in pieces:
            wi = feature_index(0, c, p, sq) * HIDDEN_SIZE
            bi = feature_index(1, c, p, sq) * HIDDEN_SIZE
            for j in range(HIDDEN_SIZE):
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
        sum_scalar = 0
        sum_avx2 = 0
        for j in range(HIDDEN_SIZE):
            cu = max(0, min(QA, us_acc[j]))
            ct = max(0, min(QA, them_acc[j]))
            wu = out_w[j]
            wt = out_w[HIDDEN_SIZE + j]

            sum_scalar += cu * cu * wu + ct * ct * wt
            # Mirror AVX2: _mm256_madd_epi16(clamped, _mm256_mullo_epi16(clamped, w))
            sum_avx2 += cu * wrapping_mul_i16(cu, wu) + ct * wrapping_mul_i16(ct, wt)

        eval_cp = rust_div_i32((rust_div_i32(sum_scalar, QA) + out_b) * SCALE, QA * QB)
        return eval_cp, bucket, (sum_scalar == sum_avx2), acc_wrapped


def generate_synthetic_nnue(out_path: str) -> NnueModel:
    """
    Create a deterministic, realistic synthetic Multi-Bucket NNUE for verification.

    Features:
      - Exercises all 512 hidden neurons (all 32 AVX2 16-lane chunks)
      - Exercises all 8 output buckets with distinct per-bucket weights and biases
      - Includes positive & negative ft_weights, ft_bias, out_weights, and non-zero out_bias
      - Encodes material + piece-square incentives so stronger sides score higher
      - Keeps all out_weights inside [-127, 127] (|w| <= 128) for guaranteed AVX2 i16 safety
    """
    piece_strength = [10, 32, 33, 50, 90, 0]  # P, N, B, R, Q, K

    ft_weights = array.array("h", [0] * NUM_FT_WEIGHTS)
    ft_bias = array.array("h", [0] * NUM_FT_BIAS)
    out_weights = [array.array("h", [0] * NUM_BUCKET_WEIGHTS) for _ in range(OUTPUT_BUCKETS)]
    out_bias: List[int] = [0] * OUTPUT_BUCKETS

    # Biases spanning values so some neurons clamp to 0 and some activate
    for j in range(HIDDEN_SIZE):
        ft_bias[j] = 40 + ((j * 13) % 55) - 20  # in [20, 74]

    # Material + square-aware weights across all 512 hidden neurons
    for rel_c in range(2):
        sign = 1 if rel_c == 0 else -1
        for p in range(6):
            base = piece_strength[p]
            for sq in range(64):
                feat = rel_c * 384 + p * 64 + sq
                row_off = feat * HIDDEN_SIZE
                rank = sq >> 3
                file = sq & 7
                center_bonus = 3 - abs(file - 3) + (rank if rel_c == 0 else (7 - rank)) // 2
                for j in range(HIDDEN_SIZE):
                    if j % 4 == 0:
                        val = sign * (base // 2 + center_bonus)
                    elif j % 4 == 1:
                        val = -sign * (base // 3 + (sq % 5))
                    elif j % 4 == 2:
                        # Exercises negative clamping and square parity
                        val = ((feat * 17 + j * 7) % 19) - 9 + sign * (base // 4)
                    else:
                        val = sign * ((base * 3) // 8) - ((j % 7) - 3)
                    ft_weights[row_off + j] = max(-500, min(500, val))

    # Distinct per-bucket output weights & biases across all 8 buckets, strictly within [-127, 127]
    for b in range(OUTPUT_BUCKETS):
        bw = out_weights[b]
        for j in range(HIDDEN_SIZE):
            if j % 4 == 0:
                wu = 16 + ((j + b * 3) % 16) + b
            elif j % 4 == 1:
                wu = -(12 + ((j + b * 5) % 13) + b)
            elif j % 4 == 2:
                wu = (9 + b) if ((j + b) % 8 == 2) else -(7 + b)
            else:
                wu = 10 + ((j + b * 7) % 9) + b
            bw[j] = max(-127, min(127, wu))
            bw[HIDDEN_SIZE + j] = max(-127, min(127, -wu // 2))
        # Distinct non-zero tempo bias per bucket (~ +5 to +13 cp)
        out_bias[b] = 204 + b * 48

    model = NnueModel(ft_weights, ft_bias, out_weights, out_bias)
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
    print(
        f"File size: {size:,} bytes "
        f"(expected={PAYLOAD_BYTES:,} bytes = {NUM_TOTAL_I16:,} i16, "
        f"arch=({INPUT_SIZE}->{HIDDEN_SIZE})x2->{OUTPUT_BUCKETS})"
    )

    if size < PAYLOAD_BYTES:
        print(f"[FAIL] File smaller than payload size ({size:,} < {PAYLOAD_BYTES:,} bytes)")
        return False
    elif size == PAYLOAD_BYTES:
        print(
            f"[PASS] Exact byte size matches src/nnue.rs "
            f"({NUM_TOTAL_I16:,} i16 = {PAYLOAD_BYTES:,} bytes)"
        )
    else:
        print(
            f"[WARN] File has {size - PAYLOAD_BYTES:,} extra trailing bytes beyond {PAYLOAD_BYTES:,}"
        )

    model = NnueModel.from_bytes(data)

    # Round-trip serialization check
    if model.to_bytes() != data[:PAYLOAD_BYTES]:
        print("[FAIL] Binary round-trip serialization mismatch!")
        ok = False

    # Verify bucket formula boundary mapping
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

    # Weight statistics & sanity checks
    ft_w_s = array_stats(model.ft_weights)
    ft_b_s = array_stats(model.ft_bias)
    all_out_w = array.array("h")
    for bw in model.out_weights:
        all_out_w.extend(bw)
    out_w_s = array_stats(all_out_w)

    print(
        f"ft_weights : min={ft_w_s['min']:7.0f} max={ft_w_s['max']:7.0f} "
        f"mean={ft_w_s['mean']:+7.2f} std={ft_w_s['std']:6.2f} nz={ft_w_s['nonzero_pct']:5.1f}%"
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
        ob = model.out_bias[b]
        print(
            f"  bucket[{b}] : w=[{bs['min']:+4.0f}, {bs['max']:+4.0f}] "
            f"std={bs['std']:5.2f} nz={bs['nonzero_pct']:5.1f}% | "
            f"bias={ob:+6d} ({ob * SCALE / (QA * QB):+6.1f} cp)"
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

    # Exact integer SCReLU evaluation across test positions + perspective mirror symmetry
    print("\n--- Exact Integer SCReLU Inference (src/nnue.rs math) ---")
    py_scores: Dict[str, int] = {}
    buckets_seen = set()
    any_avx2_mismatch = False
    any_acc_wrap = False
    any_mirror_mismatch = False

    for name, fen in TEST_FENS:
        cp, bucket, avx2_ok, wrapped = model.evaluate_fen(fen)
        mir_cp, mir_bucket, _, _ = model.evaluate_fen(mirror_fen_colors(fen))
        py_scores[name] = cp
        buckets_seen.add(bucket)
        if not avx2_ok:
            any_avx2_mismatch = True
        if wrapped:
            any_acc_wrap = True
        if cp != mir_cp or bucket != mir_bucket:
            any_mirror_mismatch = True
        if abs(cp) > 30000:
            print(f"[FAIL] Unreasonable eval magnitude on {name}: {cp} cp")
            ok = False
        print(
            f"  {name:14s} [b{bucket}]: {cp:+6d} cp (STM) | mirror={mir_cp:+6d} cp | "
            f"avx2_eq={avx2_ok} | acc_wrap={wrapped}"
        )

    if len(buckets_seen) != OUTPUT_BUCKETS:
        print(f"[FAIL] Test suite covered only buckets {sorted(buckets_seen)}, expected 0..{OUTPUT_BUCKETS - 1}")
        ok = False
    else:
        print(f"[PASS] All {OUTPUT_BUCKETS} material output buckets (0..{OUTPUT_BUCKETS - 1}) verified")

    if any_avx2_mismatch:
        print("[FAIL] Scalar vs AVX2 i16 dot-product divergence detected!")
        ok = False
    else:
        print("[PASS] Scalar and AVX2 SCReLU integer arithmetic match bit-for-bit")

    if any_acc_wrap:
        print("[WARN] i16 accumulator wrapped on at least one test position")
    else:
        print("[PASS] No i16 accumulator overflow on test suite")

    if any_mirror_mismatch:
        print("[FAIL] Color-mirror perspective symmetry invariant violated!")
        ok = False
    else:
        print("[PASS] Color-mirror perspective symmetry holds identically on all positions")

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
        description="Verify Spike Multi-Bucket quantized i16 NNUE files (stdlib-only, no torch needed)."
    )
    ap.add_argument(
        "positional_file",
        nargs="?",
        default="",
        help="Optional .nnue file path to verify (same as --file)",
    )
    ap.add_argument("--file", default="", help="Path to an existing .nnue file to verify")
    ap.add_argument(
        "--generate",
        default="",
        help="Generate a synthetic test .nnue at this path and verify it",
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

    target_file = args.file or args.positional_file

    if args.generate:
        generate_synthetic_nnue(args.generate)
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

    # Default mode: generate a temporary synthetic NNUE, verify it (plus engine if available), clean up
    with tempfile.NamedTemporaryFile(prefix="spike_synth_", suffix=".nnue", delete=False) as tf:
        tmp_path = tf.name
    try:
        generate_synthetic_nnue(tmp_path)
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
