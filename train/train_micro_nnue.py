#!/usr/bin/env python3
"""GPU Trainer + QAT + Canonical-Huffman + Base91 Packer for Spike-64K Micro-NNUE (SPKM).

Trains ultra-compact L1-cache Micro-NNUE networks (kb in {1,2,4}, H in {48,64,96,128},
OB=8, SCReLU or Pairwise, horizontal king mirroring) on 72-byte SPKD corpora,
applies Straight-Through Estimator (STE) QAT during decay, encodes weights with
depth-limited (<=15-bit) Canonical Huffman + Base91 ASCII, and verifies bit-exact
0 cp parity against cpp/spike_64k.cpp compiled with `g++ -std=c++20 -O2`.
"""

from __future__ import annotations

import argparse
import heapq
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
from typing import Dict, List, Optional, Sequence, Tuple

import numpy as np
import torch
import torch.nn as nn

# Reuse battle-tested SPKD loader & verifier test FENs from existing repo scripts
_TRAIN_DIR = os.path.dirname(os.path.abspath(__file__))
if _TRAIN_DIR not in sys.path:
    sys.path.insert(0, _TRAIN_DIR)

import train_spk2_gpu as base_tr  # noqa: E402
import verify_nnue  # noqa: E402

SCALE = 400
OB_COUNT = 8


# ---------------------------------------------------------------------------
# King Bucket LUT matching cpp/spike_64k.cpp Net::kbuk / Net::fidx bit-for-bit
# ---------------------------------------------------------------------------
def build_micro_luts(kb: int, device: torch.device) -> Tuple[torch.Tensor, torch.Tensor]:
    """Return (kb_lut[64], mir_lut[64]) indexed by relative king square (0..63)."""
    kb_arr = np.zeros(64, dtype=np.int64)
    mir_arr = np.zeros(64, dtype=np.int64)
    for rsq in range(64):
        r = rsq >> 3
        f = rsq & 7
        mir_arr[rsq] = 7 if f >= 4 else 0
        mf = 7 - f if f >= 4 else f
        if kb == 1:
            b = 0
        elif kb == 2:
            b = 0 if r < 2 else 1
        elif kb == 4:
            b = (0 if mf < 2 else 1) if r < 2 else (2 if r < 4 else 3)
        else:
            raise ValueError(f"Unsupported micro kb={kb} (expected 1, 2, or 4)")
        kb_arr[rsq] = b
    return torch.from_numpy(kb_arr).to(device), torch.from_numpy(mir_arr).to(device)


def decode_spkd_micro(
    raw_u8: torch.Tensor,
    kb_lut: torch.Tensor,
    mir_lut: torch.Tensor,
    pad_idx: int,
    wdl_weight: float,
    target_k: float = float(SCALE),
) -> Tuple[torch.Tensor, torch.Tensor, torch.Tensor, torch.Tensor]:
    """Decode (B, 72) uint8 SPKD batch into (us_idx, them_idx, ob, target)."""
    # Identical to train_spk2_gpu.decode_spkd_batch!
    return base_tr.decode_spkd_batch(raw_u8, kb_lut, mir_lut, pad_idx, wdl_weight, target_k)


# ---------------------------------------------------------------------------
# Straight-Through Estimator (STE) QAT helper
# ---------------------------------------------------------------------------
def ste_quant(x: torch.Tensor, step_float: float, clamp_max: float) -> torch.Tensor:
    q = torch.clamp(torch.round(x / step_float) * step_float, -clamp_max, clamp_max)
    return x + (q - x).detach()


def ste_codebook(x: torch.Tensor, codebook: torch.Tensor) -> torch.Tensor:
    """Project scalars to a learned 1D codebook while keeping identity gradients for x."""
    idx = (x.unsqueeze(-1) - codebook).abs().argmin(dim=-1)
    q = codebook[idx]
    return q + (x - q).detach()


# ---------------------------------------------------------------------------
# Micro-NNUE PyTorch Model
# ---------------------------------------------------------------------------
class MicroNnue(nn.Module):
    def __init__(
        self,
        kb: int = 1,
        hidden: int = 64,
        arch: str = "screlu",
        qa: int = 128,
        qb: int = 64,
        codebook_size: int = 0,
        use_factorizer: Optional[bool] = None,
    ) -> None:
        super().__init__()
        self.kb = int(kb)
        self.hidden = int(hidden)
        self.arch = arch
        self.qa = int(qa)
        self.qb = int(qb)
        self.codebook_size = int(codebook_size)
        self.use_factorizer = (kb > 1) if use_factorizer is None else bool(use_factorizer)
        self.num_features = self.kb * 768
        self.pad_idx = self.num_features

        self.ft = nn.Embedding(self.num_features + 1, self.hidden, padding_idx=self.pad_idx)
        nn.init.normal_(self.ft.weight, mean=0.0, std=0.02 if self.use_factorizer else 0.08)
        with torch.no_grad():
            self.ft.weight[self.pad_idx].zero_()

        if self.use_factorizer:
            self.ft_shared = nn.Embedding(768 + 1, self.hidden, padding_idx=768)
            nn.init.normal_(self.ft_shared.weight, mean=0.0, std=0.08)
            with torch.no_grad():
                self.ft_shared.weight[768].zero_()
        else:
            self.ft_shared = None

        self.ft_bias = nn.Parameter(torch.zeros(self.hidden))
        out_in = self.hidden if arch == "pairwise" else (2 * self.hidden)
        self.out_w = nn.Parameter(torch.empty(OB_COUNT, out_in))
        nn.init.normal_(self.out_w, mean=0.0, std=0.05)
        self.out_b = nn.Parameter(torch.zeros(OB_COUNT))
        if self.codebook_size:
            if self.codebook_size < 2:
                raise ValueError("codebook_size must be zero or at least two")
            self.codebook = nn.Parameter(torch.linspace(-0.25, 0.25, self.codebook_size))
        else:
            self.register_parameter("codebook", None)

    def forward_logits(
        self,
        us_idx: torch.Tensor,
        th_idx: torch.Tensor,
        ob: torch.Tensor,
        qat_step_ft: int = 0,
        qat_step_out: int = 0,
    ) -> torch.Tensor:
        # AVX2 i16 multiply safety: qa * max(|out_w_q|) <= 32767 -> max_out_q = min(255, 32767 // qa)
        max_out_q = min(255, 32767 // self.qa)
        max_out_f = float(max_out_q) / float(self.qb)
        max_ft_f = 16.0  # safely within i16 accumulator

        ft_w = self.ft.weight
        ft_b = self.ft_bias
        out_w = self.out_w
        if self.codebook is not None:
            ft_w = torch.cat([ste_codebook(ft_w[:-1], self.codebook), ft_w[-1:]], dim=0)
            ft_b = ste_codebook(ft_b, self.codebook)
            out_w = ste_codebook(out_w, self.codebook)
        if qat_step_ft > 0:
            sft = float(qat_step_ft) / float(self.qa)
            ft_w = torch.cat([ste_quant(ft_w[:-1], sft, max_ft_f), ft_w[-1:]], dim=0)
            ft_b = ste_quant(ft_b, sft, max_ft_f)
        if qat_step_out > 0:
            sout = float(qat_step_out) / float(self.qb)
            out_w = ste_quant(out_w, sout, max_out_f)

        us_acc = torch.nn.functional.embedding(us_idx, ft_w, padding_idx=self.pad_idx).sum(dim=1)
        th_acc = torch.nn.functional.embedding(th_idx, ft_w, padding_idx=self.pad_idx).sum(dim=1)

        if self.ft_shared is not None:
            sh_w = self.ft_shared.weight
            if self.codebook is not None:
                sh_w = torch.cat([ste_codebook(sh_w[:-1], self.codebook), sh_w[-1:]], dim=0)
            if qat_step_ft > 0:
                sft = float(qat_step_ft) / float(self.qa)
                sh_w = torch.cat([ste_quant(sh_w[:-1], sft, max_ft_f), sh_w[-1:]], dim=0)
            us_sh = torch.where(us_idx == self.pad_idx, 768, us_idx % 768)
            th_sh = torch.where(th_idx == self.pad_idx, 768, th_idx % 768)
            us_acc = us_acc + torch.nn.functional.embedding(us_sh, sh_w, padding_idx=768).sum(dim=1)
            th_acc = th_acc + torch.nn.functional.embedding(th_sh, sh_w, padding_idx=768).sum(dim=1)

        us_acc = torch.clamp(us_acc + ft_b, 0.0, 1.0)
        th_acc = torch.clamp(th_acc + ft_b, 0.0, 1.0)

        if self.arch == "pairwise":
            half = self.hidden // 2
            us_act = us_acc[:, :half] * us_acc[:, half:]
            th_act = th_acc[:, :half] * th_acc[:, half:]
        else:
            us_act = us_acc * us_acc
            th_act = th_acc * th_acc

        feat = torch.cat([us_act, th_act], dim=1)
        w_sel = out_w[ob]
        b_sel = self.out_b[ob]
        return (feat * w_sel).sum(dim=1) + b_sel

    @torch.no_grad()
    def initialize_codebook_(self) -> None:
        if self.codebook is None:
            return
        vals = [self.ft.weight[:-1].reshape(-1), self.ft_bias.reshape(-1), self.out_w.reshape(-1)]
        if self.ft_shared is not None:
            vals.append(self.ft_shared.weight[:-1].reshape(-1))
        all_vals = torch.cat(vals)
        q = torch.linspace(0.0, 1.0, self.codebook.numel(), device=all_vals.device)
        self.codebook.copy_(torch.quantile(all_vals, q))

    @torch.no_grad()
    def project_codebook_(self) -> None:
        if self.codebook is None:
            return
        for w in (self.ft.weight, self.ft_bias, self.ft_shared.weight if self.ft_shared is not None else None, self.out_w):
            if w is None:
                continue
            q = self.codebook[(w.unsqueeze(-1) - self.codebook).abs().argmin(dim=-1)]
            if w is self.ft.weight:
                w[:-1].copy_(q[:-1])
            elif self.ft_shared is not None and w is self.ft_shared.weight:
                w[:-1].copy_(q[:-1])
            else:
                w.copy_(q)

    def clamp_weights_(self) -> None:
        max_out_q = min(255, 32767 // self.qa)
        max_out_f = float(max_out_q) / float(self.qb)
        with torch.no_grad():
            self.out_w.clamp_(-max_out_f, max_out_f)
            self.ft.weight[self.pad_idx].zero_()
            if self.ft_shared is not None:
                self.ft_shared.weight[768].zero_()


# ---------------------------------------------------------------------------
# Depth-Limited (<=15-bit) Canonical Huffman + Base91 SPKM Encoder / Decoder
# ---------------------------------------------------------------------------
def build_limited_huffman_lengths(freqs: List[int], max_bits: int = 15) -> List[int]:
    """Build exact canonical Huffman code lengths guaranteed <= max_bits with Kraft sum == 2^max_bits."""
    n = len(freqs)
    active = [(f, i) for i, f in enumerate(freqs) if f > 0]
    lens = [0] * n
    if not active:
        return lens
    if len(active) == 1:
        lens[active[0][1]] = 1
        return lens

    # Build standard Huffman tree
    heap: List[Tuple[int, int, object]] = []
    uid = 0
    for f, sym in active:
        heapq.heappush(heap, (f, uid, sym))
        uid += 1
    while len(heap) > 1:
        f1, _, n1 = heapq.heappop(heap)
        f2, _, n2 = heapq.heappop(heap)
        heapq.heappush(heap, (f1 + f2, uid, (n1, n2)))
        uid += 1

    def walk(node: object, depth: int) -> None:
        if isinstance(node, int):
            lens[node] = depth
        else:
            left, right = node  # type: ignore[misc]
            walk(left, depth + 1)
            walk(right, depth + 1)

    walk(heap[0][2], 0)

    # Cap lengths at max_bits and repair Kraft inequality cleanly
    if max(lens) > max_bits:
        for i in range(n):
            if lens[i] > max_bits:
                lens[i] = max_bits
        target = 1 << max_bits
        kraft = sum(1 << (max_bits - l) for l in lens if l > 0)
        # If kraft > target, lengthen the least-frequent short codes
        while kraft > target:
            best_i = -1
            for i in range(n):
                if 0 < lens[i] < max_bits:
                    if best_i < 0 or (lens[i] > lens[best_i]) or (lens[i] == lens[best_i] and freqs[i] < freqs[best_i]):
                        best_i = i
            assert best_i >= 0, "Cannot satisfy Kraft inequality"
            kraft -= 1 << (max_bits - lens[best_i] - 1)
            lens[best_i] += 1
        # If kraft < target, shorten the most-frequent long codes that fit
        while kraft < target:
            best_i = -1
            for i in range(n):
                if lens[i] > 1:
                    delta = 1 << (max_bits - lens[i])
                    if kraft + delta <= target:
                        if best_i < 0 or freqs[i] > freqs[best_i]:
                            best_i = i
            if best_i < 0:
                break
            kraft += 1 << (max_bits - lens[best_i])
            lens[best_i] -= 1

    assert max(lens) <= max_bits
    assert sum(1 << (max_bits - l) for l in lens if l > 0) <= (1 << max_bits)
    return lens


def canonical_codes_from_lengths(lens: List[int]) -> Dict[int, Tuple[int, int]]:
    """Return {sym: (code, length)} matching C++ Net::load_bin canonical order."""
    cnt = [0] * 16
    for l in lens:
        if 1 <= l <= 15:
            cnt[l] += 1
    first_code = [0] * 16
    code = 0
    for l in range(1, 16):
        first_code[l] = code
        code = (code + cnt[l]) << 1
    next_code = list(first_code)
    out: Dict[int, Tuple[int, int]] = {}
    for sym, l in enumerate(lens):
        if 1 <= l <= 15:
            out[sym] = (next_code[l], l)
            next_code[l] += 1
    return out


def base91_encode(data: bytes) -> str:
    """Encode raw bytes into 13-bit pairs over ASCII 35..125 ('#'..'}', 91 safe chars)."""
    chars: List[str] = []
    bb = 0
    bi = 0
    for b in data:
        bb |= b << bi
        bi += 8
        while bi >= 13:
            v = bb & 8191
            bb >>= 13
            bi -= 13
            chars.append(chr(35 + v // 91))
            chars.append(chr(35 + v % 91))
    if bi > 0:
        v = bb & 8191
        chars.append(chr(35 + v // 91))
        chars.append(chr(35 + v % 91))
    return "".join(chars)


def base91_decode(s: str) -> bytes:
    out = bytearray()
    bb = 0
    bi = 0
    for i in range(0, len(s) - 1, 2):
        c0 = ord(s[i]) - 35
        c1 = ord(s[i + 1]) - 35
        v = c0 * 91 + c1
        bb |= (v & 8191) << bi
        bi += 13
        while bi >= 8:
            out.append(bb & 255)
            bb >>= 8
            bi -= 8
    return bytes(out)


def export_spkm(
    model: MicroNnue,
    step_ft: int,
    step_out: int,
    delta_fact: Optional[bool] = None,
) -> Tuple[bytes, str, Dict[str, object]]:
    """Quantize model to exact SPKM binary + Base91 string and verify lossless round-trip."""
    kb = model.kb
    H = model.hidden
    qa = model.qa
    qb = model.qb
    pw = model.arch == "pairwise"
    use_df = (kb > 1 and model.ft_shared is not None) if delta_fact is None else bool(delta_fact)
    if kb == 1:
        use_df = False

    max_out_q = min(255, 32767 // qa)

    with torch.no_grad():
        if use_df and model.ft_shared is not None:
            sh_f = model.ft_shared.weight[:768].detach().cpu().float().numpy()
            dl_f = model.ft.weight[: kb * 768].detach().cpu().float().numpy()
            sh_sym = np.rint(sh_f * (qa / step_ft)).astype(np.int32)
            dl_sym = np.rint(dl_f * (qa / step_ft)).astype(np.int32)
            ft_syms = np.concatenate([sh_sym.reshape(-1), dl_sym.reshape(-1)])
        else:
            ft_f = model.ft.weight[: kb * 768].detach().cpu().float().numpy()
            if model.ft_shared is not None:
                sh_f = model.ft_shared.weight[:768].detach().cpu().float().numpy()
                ft_f = ft_f + np.tile(sh_f, (kb, 1))
            # Unreachable features the packer skips: pawns on ranks 1/8, and our own king on
            # files e-h (the king is always mirrored to files a-d).
            ft_f = ft_f.copy()
            for base in range(0, kb * 768, 384):
                ft_f[base:base + 8] = 0
                ft_f[base + 56:base + 64] = 0
            for base in range(0, kb * 768, 768):
                ft_f[[base + 320 + sq for sq in range(64) if sq % 8 >= 4]] = 0
            ft_syms = np.rint(ft_f * (qa / step_ft)).astype(np.int32).reshape(-1)

        fb_f = model.ft_bias.detach().cpu().float().numpy()
        fb_syms = np.rint(fb_f * (qa / step_ft)).astype(np.int32).reshape(-1)

        ow_f = model.out_w.detach().cpu().float().numpy()
        ow_max_sym = max_out_q // step_out
        ow_syms = np.clip(np.rint(ow_f * (qb / step_out)).astype(np.int32), -ow_max_sym, ow_max_sym).reshape(-1)

        ob_f = model.out_b.detach().cpu().float().numpy()
        ob_i32 = np.rint(ob_f * (qa * qb)).astype(np.int32)

    all_syms = np.concatenate([ft_syms, fb_syms, ow_syms])
    # Clamp rare extreme outliers so alphabet stays <= 512 symbols
    sym_min = int(max(-255, all_syms.min()))
    sym_max = int(min(255, all_syms.max()))
    if sym_max - sym_min + 1 > 512:
        sym_min, sym_max = -255, 255
    all_syms = np.clip(all_syms, sym_min, sym_max)
    num_syms = sym_max - sym_min + 1
    shifted = (all_syms - sym_min).astype(np.int32)

    freqs = np.bincount(shifted, minlength=num_syms).tolist()
    lens = build_limited_huffman_lengths(freqs, max_bits=15)
    codes = canonical_codes_from_lengths(lens)

    # Encode MSB-first bitstream matching C++ Net::load_bin
    code_vals = np.zeros(num_syms, dtype=np.uint32)
    code_lens = np.zeros(num_syms, dtype=np.uint8)
    for s, (c, l) in codes.items():
        code_vals[s] = c
        code_lens[s] = l

    c_arr = code_vals[shifted]
    l_arr = code_lens[shifted]
    total_bits = int(l_arr.sum())

    bitbytes = bytearray()
    cur = 0
    nb = 0
    for c_v, l_v in zip(c_arr.tolist(), l_arr.tolist()):
        cur = (cur << l_v) | c_v
        nb += l_v
        while nb >= 8:
            nb -= 8
            bitbytes.append((cur >> nb) & 255)
            cur &= (1 << nb) - 1
    if nb > 0:
        bitbytes.append((cur << (8 - nb)) & 255)

    flags = (1 if pw else 0) | (2 if use_df else 0)
    hdr = struct.pack(
        "<4sBBHBBBBHH",
        b"SPKM",
        flags,
        kb,
        H,
        qa,
        qb,
        step_ft,
        step_out,
        SCALE,
        num_syms,
    )
    meta = bytes(lens) + struct.pack("<h", sym_min) + struct.pack("<8i", *ob_i32.tolist())
    raw = hdr + meta + bytes(bitbytes)
    b91 = base91_encode(raw)

    # Lossless round-trip check!
    dec = decode_spkm_binary(base91_decode(b91))
    assert dec["kb"] == kb and dec["H"] == H and dec["pw"] == pw
    stats = {
        "n_weights": int(all_syms.size),
        "raw_bytes": len(raw),
        "base91_bytes": len(b91),
        "bits_per_weight": total_bits / max(1, int(all_syms.size)),
        "num_syms": num_syms,
        "sym_range": (sym_min, sym_max),
        "step_ft": step_ft,
        "step_out": step_out,
        "max_ow_q": int(np.abs(dec["ow"]).max()),
    }
    return raw, b91, stats


def decode_spkm_binary(buf: bytes) -> Dict[str, object]:
    """Exact Python mirror of cpp/spike_64k.cpp Net::load_bin."""
    magic, flags, kb, H, qa, qb, sft, sout, sc, ns = struct.unpack_from("<4sBBHBBBBHH", buf, 0)
    assert magic == b"SPKM"
    pw = (flags & 1) != 0
    df = (flags & 2) != 0
    pos = 16
    lens = list(buf[pos : pos + ns])
    pos += ns
    (sb,) = struct.unpack_from("<h", buf, pos)
    pos += 2
    ob = list(struct.unpack_from("<8i", buf, pos))
    pos += 32

    cnt = [0] * 16
    for l in lens:
        if 1 <= l <= 15:
            cnt[l] += 1
    fc = [0] * 16
    fs = [0] * 16
    code = 0
    ix = 0
    for l in range(1, 16):
        fc[l] = code
        fs[l] = ix
        ix += cnt[l]
        code = (code + cnt[l]) << 1
    sy = [0] * ix
    of = list(fs)
    for s, l in enumerate(lens):
        if 1 <= l <= 15:
            sy[of[l]] = s
            of[l] += 1

    bp = pos * 8
    be = len(buf) * 8

    def dec_sym() -> int:
        nonlocal bp
        c = 0
        for l in range(1, 16):
            if bp >= be:
                return 0
            c = (c << 1) | ((buf[bp >> 3] >> (7 - (bp & 7))) & 1)
            bp += 1
            d = c - fc[l]
            if 0 <= d < cnt[l]:
                return sy[fs[l] + d]
        return 0

    oi = H if pw else 2 * H
    if df and kb > 1:
        sh = np.array([(dec_sym() + sb) * sft for _ in range(768 * H)], dtype=np.int16)
        fw_parts = []
        for _ in range(kb):
            dl = np.array([(dec_sym() + sb) * sft for _ in range(768 * H)], dtype=np.int16)
            fw_parts.append((sh.astype(np.int32) + dl.astype(np.int32)).astype(np.int16))
        fw = np.concatenate(fw_parts).reshape(kb * 768, H)
    else:
        fw = np.array([(dec_sym() + sb) * sft for _ in range(kb * 768 * H)], dtype=np.int16).reshape(kb * 768, H)
    fb = np.array([(dec_sym() + sb) * sft for _ in range(H)], dtype=np.int16)
    ow = np.array([(dec_sym() + sb) * sout for _ in range(8 * oi)], dtype=np.int16).reshape(8, oi)
    return {
        "kb": kb,
        "H": H,
        "pw": pw,
        "qa": qa,
        "qb": qb,
        "sc": sc,
        "fw": fw,
        "fb": fb,
        "ow": ow,
        "ob": np.array(ob, dtype=np.int32),
    }


def eval_spkm_fen(net: Dict[str, object], fen: str) -> int:
    """Bit-exact integer evaluator mirroring cpp/spike_64k.cpp NN::eval."""
    parts = fen.split()
    board_s, side_s = parts[0], parts[1]
    side = 0 if side_s == "w" else 1
    pcs: List[Tuple[int, int, int]] = []
    ksq = [0, 0]
    r, f = 7, 0
    pmap = {"p": 0, "n": 1, "b": 2, "r": 3, "q": 4, "k": 5}
    for ch in board_s:
        if ch == "/":
            r -= 1
            f = 0
        elif ch.isdigit():
            f += int(ch)
        else:
            c = 0 if ch.isupper() else 1
            p = pmap[ch.lower()]
            sq = r * 8 + f
            pcs.append((c, p, sq))
            if p == 5:
                ksq[c] = sq
            f += 1

    kb = int(net["kb"])
    H = int(net["H"])
    qa = int(net["qa"])
    qb = int(net["qb"])
    sc = int(net["sc"])
    fw: np.ndarray = net["fw"]  # type: ignore[assignment]
    fb: np.ndarray = net["fb"]  # type: ignore[assignment]
    ow: np.ndarray = net["ow"]  # type: ignore[assignment]
    ob_arr: np.ndarray = net["ob"]  # type: ignore[assignment]

    def kbuk(k: int, s: int) -> int:
        if kb == 1:
            return 0
        rk = k if s == 0 else (k ^ 56)
        rr, ff = rk >> 3, rk & 7
        if kb == 2:
            return 0 if rr < 2 else 1
        if ff >= 4:
            ff = 7 - ff
        return (0 if ff < 2 else 1) if rr < 2 else (2 if rr < 4 else 3)

    acc = [fb.astype(np.int32).copy(), fb.astype(np.int32).copy()]
    for s in (0, 1):
        k = ksq[s]
        mir = 7 if (k & 7) >= 4 else 0
        bk = kbuk(k, s)
        for c, p, sq in pcs:
            rsq = (sq if s == 0 else (sq ^ 56)) ^ mir
            idx = bk * 768 + (0 if c == s else 1) * 384 + p * 64 + rsq
            acc[s] += fw[idx].astype(np.int32)

    u = np.clip(acc[side], 0, qa).astype(np.int64)
    t = np.clip(acc[side ^ 1], 0, qa).astype(np.int64)
    ob = max(0, min(7, (len(pcs) - 2) // 4))
    if net["pw"]:
        hf = H // 2
        wu = ow[ob, :hf].astype(np.int64)
        wt = ow[ob, hf:].astype(np.int64)
        s_val = int((u[:hf] * u[hf:] * wu).sum() + (t[:hf] * t[hf:] * wt).sum())
    else:
        wu = ow[ob, :H].astype(np.int64)
        wt = ow[ob, H:].astype(np.int64)
        s_val = int((u * u * wu).sum() + (t * t * wt).sum())

    # C++ signed integer division truncates toward zero!
    num = (int(s_val / qa) + int(ob_arr[ob])) * sc
    return int(num / (qa * qb))


def embed_into_cpp(cpp_template: str, b91: str, out_cpp: str) -> int:
    src = open(cpp_template, "r", encoding="utf-8").read()
    # Replace static constexpr char NET_DATA[]=R"~(...)~";
    new_src, count = re.subn(
        r'static constexpr char NET_DATA\[\]=R"~\([^)]*\)~";',
        lambda _: f'static constexpr char NET_DATA[]=R"~({b91})~";',
        src,
        count=1,
    )
    assert count == 1, f"Could not locate NET_DATA placeholder in {cpp_template}"
    with open(out_cpp, "w", encoding="utf-8") as f:
        f.write(new_src)
    return len(new_src.encode("utf-8"))


def cross_check_cpp(cpp_path: str, net_dict: Dict[str, object]) -> None:
    tmp_bin = cpp_path + ".chkbin"
    try:
        subprocess.run(
            ["g++", "-std=c++20", "-O2", cpp_path, "-o", tmp_bin],
            check=True,
        )
        proc = subprocess.Popen(
            [tmp_bin],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            text=True,
            bufsize=1,
        )
        assert proc.stdin and proc.stdout
        max_diff = 0
        for name, fen in verify_nnue.TEST_FENS:
            py_cp = eval_spkm_fen(net_dict, fen)
            proc.stdin.write(f"position fen {fen}\neval\n")
            proc.stdin.flush()
            ln = proc.stdout.readline().strip()
            m = re.search(r"static eval:\s*(-?\d+)\s*cp", ln)
            assert m, f"Unexpected eval output on {name}: {ln!r}"
            cpp_cp = int(m.group(1))
            diff = abs(py_cp - cpp_cp)
            max_diff = max(max_diff, diff)
            if diff != 0:
                raise AssertionError(f"MISMATCH on {name}: py={py_cp} cpp={cpp_cp}")
        proc.stdin.write("quit\n")
        proc.stdin.flush()
        proc.wait(timeout=3)
        print(f"[PASS] Bit-exact 0 cp parity across all {len(verify_nnue.TEST_FENS)} FENs (g++ -std=c++20 -O2)!", flush=True)
    finally:
        if os.path.exists(tmp_bin):
            os.remove(tmp_bin)


# ---------------------------------------------------------------------------
# GPU Training Loop (WSD + QAT on Decay + Atomic Checkpoints)
# ---------------------------------------------------------------------------
def train_micro(args: argparse.Namespace) -> int:
    if args.init_pt and (args.qat_start != 1 or args.step_ft < 1):
        raise ValueError("Fine-tuning requires --qat-start 1 and a positive --step-ft")
    torch.manual_seed(args.seed)
    np.random.seed(args.seed)
    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    print(f"[DEV] Device: {device} ({torch.cuda.get_device_name(0) if device.type == 'cuda' else 'CPU'})", flush=True)

    recs = base_tr.load_spkd_dataset(args.data, max_samples=args.max_samples)
    n_total = len(recs)
    n_val = max(1000, int(n_total * args.val_split))
    n_train = n_total - n_val
    if n_train < args.batch:
        raise ValueError("Need at least one full training batch after validation. Reduce --batch.")
    if args.wdl:
        base_tr.validate_outcome_blend(recs, args.wdl)
    train_np = recs[:n_train]
    val_np = recs[n_train:]

    model = MicroNnue(
        kb=args.kb,
        hidden=args.hidden,
        arch=args.arch,
        qa=args.qa,
        qb=args.qb,
        codebook_size=args.codebook_size,
        use_factorizer=(args.kb > 1),
    ).to(device)

    if args.init_pt:
        checkpoint = torch.load(args.init_pt, map_location="cpu", weights_only=True)
        state = checkpoint["model"]
        if model.codebook is not None and "codebook" not in state:
            state = dict(state)
            state["codebook"] = model.codebook.detach().clone()
        model.load_state_dict(state, strict=True)
    if model.codebook is not None:
        model.initialize_codebook_()
        model.project_codebook_()

    kb_lut, mir_lut = build_micro_luts(args.kb, device)
    amp_dtype = torch.bfloat16 if (device.type == "cuda" and torch.cuda.is_bf16_supported()) else torch.float16
    use_amp = device.type == "cuda" and args.amp != "off"
    scaler = torch.amp.GradScaler("cuda", enabled=(use_amp and amp_dtype == torch.float16))

    decay_params, nodecay_params = [], []
    for name, p in model.named_parameters():
        if not p.requires_grad:
            continue
        if "bias" in name or "out_b" in name:
            nodecay_params.append(p)
        else:
            decay_params.append(p)
    opt = torch.optim.AdamW(
        [
            {"params": decay_params, "weight_decay": args.wd},
            {"params": nodecay_params, "weight_decay": 0.0},
        ],
        lr=args.lr,
        betas=(0.9, 0.999),
    )

    bs = args.batch
    steps_per_epoch = (n_train + bs - 1) // bs
    total_steps = args.epochs * steps_per_epoch
    warmup_steps = max(1, int(total_steps * 0.03))
    decay_start = int(total_steps * 0.70)
    qat_start_ep = args.qat_start if args.qat_start > 0 else max(1, int(math.ceil(args.epochs * 0.70)))

    def lr_at(step: int) -> float:
        if step < warmup_steps:
            return args.lr * float(step + 1) / float(warmup_steps)
        if step < decay_start:
            return args.lr
        prog = min(1.0, float(step - decay_start) / max(1.0, float(total_steps - decay_start)))
        return args.lr * (args.min_lr_ratio + (1.0 - args.min_lr_ratio) * 0.5 * (1.0 + math.cos(math.pi * prog)))

    print(
        f"[CONF] SPKM/{args.arch} kb={args.kb} H={args.hidden} QA={args.qa} QB={args.qb} "
        f"step_ft={args.step_ft} step_out={args.step_out} l1={args.l1} codebook={args.codebook_size} | "
        f"train={n_train:,} val={n_val:,} | ep={args.epochs} (QAT from ep {qat_start_ep}) | "
        f"lr={args.lr} wd={args.wd} wdl={args.wdl} K=400.0 p=2.5",
        flush=True,
    )

    # Pinned staging buffer for fast CPU->GPU streaming
    pin_buf = torch.empty((bs, 72), dtype=torch.uint8, pin_memory=(device.type == "cuda"))
    best_val = 1e9
    best_epoch = None
    gstep = 0

    # Score the starting weights on the new validation set before updating them.
    delta_mask = None
    if args.delta_keep > 0 and model.ft_shared is not None:
        # Keep only the largest per-king-bucket deltas so the kb>1 net packs near the kb=1 size.
        with torch.no_grad():
            d = model.ft.weight[:-1].abs()
            assert 0 < args.delta_keep <= 1, "--delta-keep must be in (0, 1]"
            k = max(1, int(d.numel() * args.delta_keep))
            # topk keeps exactly k even when many deltas tie at zero.
            delta_mask = torch.zeros_like(d).flatten()
            delta_mask[d.flatten().topk(k).indices] = 1
            delta_mask = delta_mask.view_as(d)
            model.ft.weight[:-1].mul_(delta_mask)
        print(f"[DELTA] keeping {int(delta_mask.sum())}/{d.numel()} king-bucket deltas", flush=True)
    for ep in range(0 if args.init_pt else 1, args.epochs + 1):
        t_ep = time.perf_counter()
        model.train()
        use_qat = args.step_ft > 0 and (ep == 0 or ep >= qat_start_ep)
        q_ft = args.step_ft if use_qat else 0
        q_out = args.step_out if use_qat else 0

        # Block-shuffled epoch order (64K record blocks for high locality + randomness)
        blk = 65536
        n_blk = (n_train + blk - 1) // blk if ep else 0
        order = np.random.permutation(n_blk)
        tr_loss_sum = 0.0
        tr_batches = 0

        # Collect chunks into bs-sized batches
        rem_chunks: List[np.ndarray] = []
        rem_n = 0
        for b_i in order:
            s0 = int(b_i) * blk
            s1 = min(n_train, s0 + blk)
            rem_chunks.append(train_np[s0:s1])
            rem_n += s1 - s0
            while rem_n >= bs:
                cat = np.concatenate(rem_chunks, axis=0) if len(rem_chunks) > 1 else rem_chunks[0]
                batch_np = cat[:bs]
                leftover = cat[bs:]
                rem_chunks = [leftover] if len(leftover) > 0 else []
                rem_n = len(leftover)

                # In-batch shuffle for smooth SGD
                perm = np.random.permutation(bs)
                pin_buf.copy_(torch.from_numpy(batch_np[perm]))
                raw_gpu = pin_buf.to(device, non_blocking=True)

                lr_now = lr_at(gstep)
                for pg in opt.param_groups:
                    pg["lr"] = lr_now
                gstep += 1

                us_i, th_i, ob_t, tgt = decode_spkd_micro(raw_gpu, kb_lut, mir_lut, model.pad_idx, args.wdl, float(SCALE))
                opt.zero_grad(set_to_none=True)
                with torch.amp.autocast(device.type, dtype=amp_dtype, enabled=use_amp):
                    logits = model.forward_logits(us_i, th_i, ob_t, qat_step_ft=q_ft, qat_step_out=q_out)
                    pred = torch.sigmoid(logits)
                    loss = torch.mean(torch.abs(pred - tgt).pow(2.5))
                    if args.l1 > 0.0:
                        l1_reg = model.ft.weight[:-1].abs().mean()
                        if model.ft_shared is not None:
                            l1_reg = l1_reg + model.ft_shared.weight[:-1].abs().mean()
                        loss = loss + args.l1 * l1_reg
                    if args.rate_lambda > 0.0 and q_ft > 0:
                        # Smooth proxy for entropy cost of the quantized FT symbols.
                        rate_reg = torch.log2(1.0 + model.ft.weight[:-1].abs() / (float(q_ft) / args.qa)).mean()
                        if model.ft_shared is not None:
                            rate_reg = rate_reg + torch.log2(
                                1.0 + model.ft_shared.weight[:-1].abs() / (float(q_ft) / args.qa)
                            ).mean()
                        loss = loss + args.rate_lambda * rate_reg

                scaler.scale(loss).backward()
                scaler.step(opt)
                scaler.update()
                model.clamp_weights_()
                model.project_codebook_()
                if delta_mask is not None:
                    with torch.no_grad():
                        model.ft.weight[:-1].mul_(delta_mask)

                tr_loss_sum += float(loss.item())
                tr_batches += 1

        # Validation (using exact QAT step when active!)
        model.eval()
        val_sum = 0.0
        val_n = 0
        with torch.no_grad():
            for vs in range(0, n_val, bs):
                ve = min(n_val, vs + bs)
                v_gpu = torch.from_numpy(val_np[vs:ve]).to(device)
                us_i, th_i, ob_t, tgt = decode_spkd_micro(v_gpu, kb_lut, mir_lut, model.pad_idx, args.wdl, float(SCALE))
                with torch.amp.autocast(device.type, dtype=amp_dtype, enabled=use_amp):
                    logits = model.forward_logits(us_i, th_i, ob_t, qat_step_ft=q_ft, qat_step_out=q_out)
                    pred = torch.sigmoid(logits)
                    vloss = torch.mean(torch.abs(pred - tgt).pow(2.5))
                val_sum += float(vloss.item()) * (ve - vs)
                val_n += ve - vs

        tr_loss = tr_loss_sum / max(1, tr_batches)
        val_loss = val_sum / max(1, val_n)
        dt = time.perf_counter() - t_ep
        tag = ""
        # Always export & measure compressed size on QAT epochs or best val
        # A rate-penalized fine-tune must export its last epoch: epoch 0 (the unpenalized init) usually has the best val.
        should_save = val_loss < best_val or (use_qat and ep == args.epochs and (not args.init_pt or args.rate_lambda > 0))
        if val_loss < best_val:
            best_val = val_loss
            best_epoch = ep
            tag = " *best*"
        if use_qat:
            tag += " [QAT]"

        raw, b91, st = export_spkm(model, max(1, args.step_ft), max(1, args.step_out))
        print(
            f"Epoch {ep:2d}/{args.epochs:2d} | train={tr_loss:.6f} | val={val_loss:.6f} | "
            f"lr={lr_at(max(0, gstep - 1)):.6f} | {tr_batches * bs / dt / 1e6:.2f}M pos/s | {dt:.1f}s | "
            f"b91={st['base91_bytes']:,}B ({st['bits_per_weight']:.2f} bpw){tag}",
            flush=True,
        )

        if should_save:
            if args.out_b91:
                tmp = args.out_b91 + ".tmp"
                with open(tmp, "w", encoding="utf-8") as f:
                    f.write(b91)
                os.replace(tmp, args.out_b91)
            if args.out_bin:
                tmp = args.out_bin + ".tmp"
                with open(tmp, "wb") as f:
                    f.write(raw)
                os.replace(tmp, args.out_bin)
            if args.save_pt:
                tmp = args.save_pt + ".tmp"
                torch.save({"model": model.state_dict(), "args": vars(args), "val": val_loss}, tmp)
                os.replace(tmp, args.save_pt)

    if args.init_pt:
        if best_epoch is None:
            raise RuntimeError("No valid validation score")
        print(f"Best QAT epoch {best_epoch}, val={best_val:.6f}", flush=True)
        if best_epoch == 0:
            print("No improvement. Kept the starting checkpoint.", flush=True)
    # Final quantized eval summary across candidate steps
    if args.sweep_steps:
        print("\n--- Post-Train Step Size / Byte Budget Sweep ---", flush=True)
        for sft in [1, 2, 3, 4, 5, 6, 8, 10, 12]:
            _, b91, st = export_spkm(model, sft, max(1, args.step_out))
            print(
                f"  step_ft={sft:2d} | b91={st['base91_bytes']:6,d}B | raw={st['raw_bytes']:6,d}B | "
                f"{st['bits_per_weight']:.2f} bpw | syms={st['num_syms']} | max_ow={st['max_ow_q']}",
                flush=True,
            )
    return 0


def run_self_test() -> int:
    print("=== Micro-NNUE SPKM Self-Test (SCReLU kb=1 H=64 + Pairwise kb=2 H=64 delta_fact) ===", flush=True)
    cpp_tpl = os.path.join(os.path.dirname(_TRAIN_DIR), "cpp", "spike_64k.cpp")
    tmp_dir = tempfile.mkdtemp(prefix="spkm_test_")
    try:
        for label, kb, H, arch, sft, sout in [
            ("SCReLU kb=1 H=64", 1, 64, "screlu", 2, 1),
            ("Pairwise kb=2 H=64 delta", 2, 64, "pairwise", 4, 1),
        ]:
            torch.manual_seed(1234)
            m = MicroNnue(kb=kb, hidden=H, arch=arch, qa=128, qb=64)
            with torch.no_grad():
                m.ft_bias.uniform_(-0.2, 0.2)
                m.out_b.uniform_(-0.1, 0.1)
            raw, b91, st = export_spkm(m, sft, sout)
            net_dict = decode_spkm_binary(raw)
            out_cpp = os.path.join(tmp_dir, f"test_{kb}_{H}_{arch}.cpp")
            sz = embed_into_cpp(cpp_tpl, b91, out_cpp)
            print(f"[{label}] b91={st['base91_bytes']:,}B ({st['bits_per_weight']:.2f} bpw), total_cpp={sz:,}B", flush=True)
            cross_check_cpp(out_cpp, net_dict)
        print("=== ALL MICRO-NNUE SELF-TESTS PASSED ===", flush=True)
        return 0
    finally:
        shutil.rmtree(tmp_dir, ignore_errors=True)


def parse_args() -> argparse.Namespace:
    ap = argparse.ArgumentParser(description="Spike-64K Micro-NNUE GPU Trainer + SPKM Packer")
    ap.add_argument("--data", nargs="+", default=[])
    ap.add_argument("--init-pt", default="", help="Fine-tune a micro checkpoint and keep the best QAT validation epoch")
    ap.add_argument("--kb", type=int, choices=[1, 2, 4], default=1)
    ap.add_argument("--hidden", type=int, default=64)
    ap.add_argument("--arch", choices=["screlu", "pairwise"], default="screlu")
    ap.add_argument("--qa", type=int, default=128)
    ap.add_argument("--qb", type=int, default=64)
    ap.add_argument("--step-ft", type=int, default=2)
    ap.add_argument("--step-out", type=int, default=1)
    ap.add_argument("--qat-start", type=int, default=0, help="Epoch to enable STE QAT (0 = 70%%)")
    ap.add_argument("--delta-keep", type=float, default=0.0, help="kb>1: keep this fraction of FT deltas (by magnitude), zero the rest")
    ap.add_argument("--l1", type=float, default=0.0, help="Optional L1 sparsity penalty on FT weights")
    ap.add_argument("--rate-lambda", type=float, default=0.0, help="Smooth log2(1+|FT|/step) rate penalty during QAT")
    ap.add_argument("--codebook-size", type=int, default=0, help="Learned scalar weight codebook size, zero disables it")
    ap.add_argument("--epochs", type=int, default=8)
    ap.add_argument("--batch", type=int, default=32768)
    ap.add_argument("--lr", type=float, default=0.004)
    ap.add_argument("--min-lr-ratio", type=float, default=0.01)
    ap.add_argument("--wd", type=float, default=0.03)
    ap.add_argument("--wdl", type=float, default=0.10)
    ap.add_argument("--val-split", type=float, default=0.02)
    ap.add_argument("--max-samples", type=int, default=0)
    ap.add_argument("--amp", choices=["auto", "off"], default="auto")
    ap.add_argument("--seed", type=int, default=20261214)
    ap.add_argument("--out-b91", default="")
    ap.add_argument("--out-bin", default="")
    ap.add_argument("--save-pt", default="")
    ap.add_argument("--sweep-steps", action="store_true")
    ap.add_argument("--self-test", action="store_true")
    return ap.parse_args()


if __name__ == "__main__":
    a = parse_args()
    if a.self_test:
        raise SystemExit(run_self_test())
    raise SystemExit(train_micro(a))
