#!/usr/bin/env python3
"""Lexer-safe 64KB C++20 submission packager for Spike-64K.

Reads cpp/spike_64k.cpp, strips unused fallback/arch/king-bucket branches, applies
lexer-exact frequency-optimal identifier/macro minification and bounded safe line
joining (<=400 B/line), and embeds a net as Base125 text: --npz nets of
train/fast_train.py through net_walk() (adaptive context mixing), older --spkm nets
through Codec 4f (2D prediction, six static rANS contexts). Enforces the byte cap;
--verify also compiles with `g++` and `clang++` (`-std=c++20 -O2 -Wall -Wextra
-Wpedantic -Werror`) and runs strict-UCI/low-clock checks, plus 19-FEN bit-exact
parity for .spkm nets. train/test_parity.py checks the parity of .npz nets.
"""

from __future__ import annotations

import argparse
import math
import os
import re
import string
import struct
import subprocess
import sys
import time

import numpy as np


# ---------------------------------------------------------------------------
# Codec 4f: SPKM Loader + Unreachable-Square Skip + 6-Ctx rANS + Base125
# ---------------------------------------------------------------------------
BASE = 125
BASE_HALF = 64
BASE_ESC = BASE - 1
def _b125_byte(v: int) -> int:
    return v + 1 if v < 12 else v + 2
def _b94_c1(v: int) -> str:
    assert 0 <= v < BASE, f"base c1 out of range: {v}"
    return chr(_b125_byte(v))


def _b94_c2(v: int) -> str:
    assert 0 <= v < BASE * BASE, f"base c2 out of range: {v}"
    return chr(_b125_byte(v // BASE)) + chr(_b125_byte(v % BASE))


def _b94_cn(v: int, n: int) -> str:
    assert 0 <= v < BASE ** n, f"base c{n} out of range: {v}"
    out = []
    for _ in range(n):
        out.append(chr(_b125_byte(v % BASE)))
        v //= BASE
    return "".join(reversed(out))


def load_spkm(path: str) -> dict[str, object]:
    """Decode a .spkm file into exact quantized symbol arrays (before *sft / *sout)."""
    buf = open(path, "rb").read()
    magic, flags, kb, H, qa, qb, sft, sout, sc, ns = struct.unpack_from("<4sBBHBBBBHH", buf, 0)
    assert magic == b"SPKM", f"Bad SPKM magic: {magic!r}"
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
    fc, fs = [0] * 16, [0] * 16
    code, ix = 0, 0
    for l in range(1, 16):
        fc[l], fs[l] = code, ix
        ix += cnt[l]
        code = (code + cnt[l]) << 1
    sy, of = [0] * ix, list(fs)
    for s, l in enumerate(lens):
        if 1 <= l <= 15:
            sy[of[l]] = s
            of[l] += 1

    bp, be = pos * 8, len(buf) * 8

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
        sh = np.array([dec_sym() + sb for _ in range(768 * H)], dtype=np.int32)
        ft = np.empty((kb, 768 * H), dtype=np.int32)
        for bk in range(kb):
            delta = np.array([dec_sym() + sb for _ in range(768 * H)], dtype=np.int32)
            ft[bk] = sh + delta
    else:
        ft = np.array([dec_sym() + sb for _ in range(kb * 768 * H)], dtype=np.int32).reshape(kb, 768 * H)

    fb = np.array([dec_sym() + sb for _ in range(H)], dtype=np.int32)
    ow = np.array([dec_sym() + sb for _ in range(8 * oi)], dtype=np.int32)
    return {
        "flags": flags,
        "pw": pw,
        "df": df,
        "kb": kb,
        "H": H,
        "qa": qa,
        "qb": qb,
        "sft": sft,
        "sout": sout,
        "sc": sc,
        "ob": ob,
        "ft_syms": ft,   # shape (kb, 768*H), exact int32 before *sft
        "fb_syms": fb,   # shape (H,), exact int32 before *sft
        "ow_syms": ow,   # shape (8*oi,), exact int32 before *sout
    }


def load_npz(path: str) -> dict[str, object]:
    """Integer weights written by train/fast_train.py --npz."""
    z = np.load(path)
    H = z["ft"].shape[1]
    if "l2" not in z:
        raise SystemExit("this net has one hidden layer: pack it with the revision of this file that shipped it (git log docs/decisions.md)")
    return {
        "pw": False, "kb": 1, "H": H, "qa": 32, "qb": 64, "sft": 1, "sout": 1, "sc": 400,
        "ft_syms": z["ft"].reshape(1, -1), "fb_syms": z["fb"], "ow_syms": z["ow"].reshape(-1), "ob": z["ob"].tolist(),
        "extra": {k: z[k] for k in ("do", "l1", "d1", "lb", "v", "v2", "v3", "l2", "b2")},
    }


def _rle_runa_runb_encode(signed_syms: np.ndarray) -> tuple[list[int], int, int]:
    nz = signed_syms[signed_syms != 0]
    smin = int(nz.min()) if len(nz) else -1
    smax = int(nz.max()) if len(nz) else 1
    num_syms = (smax - smin + 1) + 2
    out: list[int] = []
    zrun = 0
    for v in signed_syms.tolist():
        if v == 0:
            zrun += 1
        else:
            if zrun > 0:
                r = zrun
                while r > 0:
                    r -= 1
                    out.append(r & 1)
                    r >>= 1
                zrun = 0
            out.append(v - smin + 2)
    if zrun > 0:
        r = zrun
        while r > 0:
            r -= 1
            out.append(r & 1)
            r >>= 1
        # Sentinel non-RUNA symbol terminates C++ dec() trailing zero-run cleanly.
        out.append(2)
    return out, smin, num_syms


def _quantize_freqs_rans(counts: list[int], scale_bits: int = 12) -> list[int]:
    M = 1 << scale_bits
    total = sum(counts)
    n = len(counts)
    scaled = [0] * n
    active = [i for i, c in enumerate(counts) if c > 0]
    assert len(active) <= M
    for i in active:
        scaled[i] = max(1, int(round(counts[i] * M / total)))
    diff = M - sum(scaled)
    if diff > 0:
        for _ in range(diff):
            best_i = max(active, key=lambda i: counts[i] * math.log((scaled[i] + 1) / scaled[i]))
            scaled[best_i] += 1
    elif diff < 0:
        for _ in range(-diff):
            cands = [i for i in active if scaled[i] > 1]
            best_i = min(cands, key=lambda i: counts[i] * math.log(scaled[i] / (scaled[i] - 1)))
            scaled[best_i] -= 1
    assert sum(scaled) == M
    return scaled


def _rans_encode_b94(syms: list[int], freqs: list[int], scale_bits: int = 12, L: int = 1 << 19) -> tuple[list[int], int]:
    M = 1 << scale_bits
    cum = [0] * (len(freqs) + 1)
    for i, f in enumerate(freqs):
        cum[i + 1] = cum[i] + f
    x = L
    digits: list[int] = []
    l_div_m = L >> scale_bits
    for s in reversed(syms):
        f_s = freqs[s]
        x_max = l_div_m * BASE * f_s
        while x >= x_max:
            digits.append(x % BASE)
            x //= BASE
        x = (x // f_s) * M + (x % f_s) + cum[s]
    digits.reverse()
    return digits, x


def _encode_rans_b94(syms: list[int] | np.ndarray) -> str:
    """Codec 4f per-context stream: RUNA/RUNB RLE + zero-run freq table + Base94 rANS."""
    arr = np.asarray(syms)
    if len(arr) == 0:
        v = 4096 - BASE_HALF
        return (
            _b94_c2(4096)
            + _b94_c2(1)
            + _b94_c1(BASE_HALF + v // BASE)
            + _b94_c1(v % BASE)
            + _b94_cn(1 << 19, 4)
            + _b94_cn(0, 3)
        )
    stream, smin, ns = _rle_runa_runb_encode(arr)
    assert -4096 <= smin < BASE * BASE - 4096, f"4f smin out of range: {smin}"
    assert ns <= 2048, f"4f ns {ns} exceeds C++ table limit 2048"
    counts = [0] * ns
    for s in stream:
        counts[s] += 1
    freqs = _quantize_freqs_rans(counts, 12)
    digits, init_x = _rans_encode_b94(stream, freqs, 12, 1 << 19)
    out = [_b94_c2(smin + 4096), _b94_c2(ns)]
    i = 0
    while i < ns:
        if freqs[i] == 0:
            j = i
            while j < ns and freqs[j] == 0 and j - i < BASE:
                j += 1
            run = j - i
            if run >= 2:
                out.append(_b94_c1(BASE_ESC))
                out.append(_b94_c1(run - 1))
            else:
                out.append(_b94_c1(0))
            i = j
        else:
            f = freqs[i]
            if f < BASE_HALF:
                out.append(_b94_c1(f))
            else:
                v = f - BASE_HALF
                out.append(_b94_c1(BASE_HALF + v // BASE))
                out.append(_b94_c1(v % BASE))
            i += 1
    out.append(_b94_cn(init_x, 4))
    out.append(_b94_cn(len(digits), 3))
    return "".join(out) + "".join(chr(_b125_byte(d)) for d in digits)


def _pick_raw_delim(wrapped_payload: str) -> str:
    """Choose a 1-char (or 2-char fallback) C++ raw-string delimiter absent from payload."""
    cands = "~#%^&*+=:;?!|" + string.ascii_letters + string.digits  # g++ rejects @ and $
    for d in cands:
        if f'){d}"' not in wrapped_payload:
            return d
    for a in cands:
        for b in cands:
            d = a + b
            if f'){d}"' not in wrapped_payload:
                return d
    raise RuntimeError("Could not find unused raw-string delimiter")


def net_walk(m: dict[str, object], digits: list[int] | None = None) -> tuple[list[int], dict[str, np.ndarray]]:
    """Code a net with a hidden layer, or decode it again when digits are given. Mirrors nload() in cpp/spike_64k.cpp.

    Every weight becomes a few binary decisions. Six adaptive context models predict each one, a mixer combines them in the
    logistic domain, and a single rANS state codes it. Encoding records the decisions and feeds the coder in reverse."""
    from math import isqrt

    H, ex = int(m["H"]), m["extra"]  # type: ignore[call-overload]
    M, ND2 = len(ex["lb"]), ex["do"].shape[1] // 2  # type: ignore[index]
    L = len(ex["b2"])  # type: ignore[arg-type,index]
    A = np.asarray(m["ow_syms"]).size // 8  # activations: two sides
    NI, K = A + 2 * ND2, 8 + max(M, L)
    NJ = NI + 2 * M
    NZ, enc = NJ + L, digits is None
    if enc:
        ft = np.asarray(m["ft_syms"]).reshape(768, H).tolist()
        fb, ob = (np.asarray(v).tolist() for v in (m["fb_syms"], m["ob"]))  # type: ignore[index]
        nw = np.concatenate([np.asarray(m["ow_syms"]).reshape(8, A), ex["do"], ex["v"], ex["v2"], ex["v3"]], 1)  # type: ignore[index]
        nw[1:] -= nw[:-1].copy()
        nw = nw.T.tolist()
        # columns 8 and up of each row of the second table: next layer, biases
        nm = [np.concatenate([ex["l1"], ex["d1"]], 1).T, ex["l2"], np.zeros((L, 0), int), ex["lb"][None], ex["b2"][None]]  # type: ignore[index]
        nm = [r for q in nm for r in np.asarray(q).tolist()]
        x = 0
    else:
        src = iter(digits)
        x = 0
        for _ in range(3):
            x = x << 16 | next(src)
    out: dict[str, list] = {"ft": [[0] * H for _ in range(768)], "fb": [], "ob": [], "nw": [], "nm": []}
    P, N, W = ([[0] * (1 << 20) for _ in range(6)] for _ in range(2)), None, [[11000] * 6 for _ in range(1500)]
    P, N = P
    sg, lo, y, j = [0] * 4096, [], 1 << 29, 0
    for i in range(2048):
        sg[2048 + i] = min(y >> 14, 65504)
        sg[2048 - i] = 65536 - sg[2048 + i]
        y += y * ((1 << 30) - y) >> 38
    for i in range(1, 4096):
        while j < 4096 and (j <= sg[i] >> 4 or i > 4094):
            lo.append(i - 2048)
            j += 1
    c, log = [0] * 6, []

    def bit(n: int, b: bool) -> int:
        nonlocal x
        w, base = W[n], n << 9
        ks = [base | v for v in c]
        s = [lo[(p[k] >> 10) + 2048] for p, k in zip(P, ks)]
        a = sum(u * v for u, v in zip(w, s)) >> 16
        q = sg[max(-2047, min(2047, a)) + 2048]
        if enc:
            log.append((b, q))
        else:
            r = x & 65535
            b = r < q
            x = (x >> 16) * (q if b else 65536 - q) + (r if b else r - q)
            if not x >> 32:
                x = x << 16 | next(src)
        e = (b << 16) - q
        for i in range(6):
            p, k = P[i], ks[i]
            w[i] += s[i] * e >> 14
            d, v = ((b << 22) - (1 << 21) - p[k]) * 2, 2 * N[i][k] + 3
            p[k] += d // v if d >= 0 else -(-d // v)
            N[i][k] += 1
        return b

    def val(n: int, v: int) -> int:
        n *= 300
        if not bit(n, v != 0):
            return 0
        s, u, a, k = bit(n + 1, v > 0), abs(v), 1, 0
        while bit(n + 2 + k, u >> k + 1 != 0):
            k += 1
        for i in range(k - 1, -1, -1):
            a += a + bit(n + 16 + min(a, 31) + 32 * min(k, 7), u >> i & 1 != 0)
        return a if s else -a

    def cl(v: int, lim: int) -> int:
        return max(-lim, min(lim, v)) + lim

    out["fb"] = [val(4, fb[i] if enc else 0) for i in range(H)]
    out["ob"] = [val(4, ob[i] if enc else 0) for i in range(8)]
    C, zero = [60] * H, [0] * H
    E: list[list[int]] = [zero] * 1168  # residuals, 400 empty rows first
    for i in range(768):
        k, r, f = i // 64, i // 8 % 8, i % 8
        if (k == 5 and f > 3) if k % 6 else r % 7 == 0:
            assert not enc or not any(ft[i]), "weight on a square that is never used"
            continue
        g, R, W0 = r == (not k % 6), 60, out["ft"]
        b = (not f) + 2 * g
        e1, e2, e7, e8, e9, e16, e64, e128, e384 = (E[i + 400 - o] for o in (1, 2, 7, 8, 9, 16, 64, 128, 384))
        wl, wu, wd, cur, row = W0[i - 1] if f else zero, zero if g else W0[i - 8], zero if b else W0[i - 9], W0[i], [0] * H
        E[i + 400] = row
        for h in range(H):
            la, u = wl[h], wu[h]
            p = la + u if b else la + u + 1 >> 1
            c[0] = cl(e1[h], 2) * 5 + cl(e8[h], 2) + 25 * b
            c[1] = 0 if b else cl(la + u - 2 * wd[h], 40)
            c[2] = isqrt(C[h] * 2) * 4 + b
            c[3] = cl(e64[h], 3) * 7 + cl(e384[h], 3)
            c[4] = isqrt(((abs(e1[h]) + abs(e8[h])) * 3 + (abs(e2[h]) + abs(e7[h]) + abs(e9[h]) + abs(e16[h])) * 2
                          + (abs(e64[h]) + abs(e384[h])) * 4) * 4 + (C[h] + R) * 2)
            c[5] = cl(p, 30) + 64 * cl(e128[h], 1)
            v = row[h] = val(0, ft[i][h] - p if enc else 0)
            cur[h] = p + v
            C[h] += min(abs(v), 40) * 16 - C[h] >> 3
            R += min(abs(v), 40) * 16 - R >> 3
    C, X = [60] * K, []
    for i in range(NZ + 2):
        t, R = (i >= A) + (i >= NI), 60
        o = i // (A // 2) * (A // 2) if i < A else (i - A) // ND2 * ND2 if i < NI else (i - NI) // M * M if i < NJ else 0
        n = 8 + (M if i < NI or i == NZ else L if i < NJ or i == NZ + 1 else 0)
        row = [0] * K
        X.append(row)
        for j in range(0 if i < NZ else 8, n):
            z, g = X[i - o][j] if o else 0, j > 7
            c[0] = isqrt(C[j] * 2) * 4 + t
            c[1] = isqrt(R * 2) * 4 + t
            c[2] = cl(z, 60) + 128 * (o > 0)
            c[3] = min(isqrt(C[j] * R // 160), 127) * 4 + t
            c[4] = isqrt(abs(z) * 16 + R) * 4 + (o > 0)
            c[5] = j if g else cl(row[j - 1] if j else 0, 30) + (100 if j else 164)
            v = row[j] = val(1 + g if i < NZ else 4, (nm[i][j - 8] if g else nw[i][j]) if enc else 0)
            C[j] += min(abs(v), 100) * 16 - C[j] >> 3
            R += min(abs(v), 100) * 16 - R >> 3
    out["nw"], out["nm"] = [q[:8] for q in X[:NZ]], [q[8:] for q in X]
    if not enc:
        return [], {k: np.array(v) for k, v in out.items()}
    x, digits = 1 << 32, []
    for b, q in reversed(log):
        fr = q if b else 65536 - q
        if x >= fr << 32:
            digits.append(x & 65535)
            x >>= 16
        x = (x // fr << 16) + x % fr + (0 if b else q)
    for _ in range(3):
        digits.append(x & 65535)
        x >>= 16
    assert not x
    return digits[::-1], {k: np.array(v) for k, v in out.items()}


def words_to_text(words: list[int], start: int) -> tuple[str, int]:
    """16-bit words as UTF-8 text, 7.17 bits per byte. nload() in the engine is an rANS coder that turns characters into words,
    so this is its decoder: it runs backwards and pops characters off the words. Returns the text and the engine's start state."""
    M, y, out = 125 * 143 + 1920, start, []
    src = reversed(words)
    while True:
        s = y % M
        if s < 125 * 143:
            d, y = s // 143, y // M * 143 + s % 143
            out.append(_b125_byte(d))
        else:
            out.append(0x80 + s - 125 * 143)
            y //= M
        if y < M << 16:
            w = next(src, None)
            if w is None:
                break
            y = y << 16 | w
    return "".join(map(chr, reversed(out))), y


def text_to_words(text: str, t: int) -> list[int]:
    """The engine's side of words_to_text(), to check it."""
    out = []
    for c in map(ord, text):
        f, d = (1, 125 * 143 + c - 0x80) if c > 127 else (143, (c - 1 - (c > 13)) * 143)
        if t >= f << 32:
            out.append(t & 65535)
            t >>= 16
        t = t // f * (125 * 143 + 1920) + t % f + d
    return out


def encode_net(m: dict[str, object]) -> str:
    """Payload for a net with a hidden layer, checked by decoding it again."""
    ex = m["extra"]
    # The engine adds up the products of activations (at most 128) and weights in 16-bit lanes: inputs 2n and 2n + 1 of every 32.
    lanes = ex["l1"].T.reshape(-1, 16, 2, len(ex["lb"]))  # type: ignore[index]
    assert max(np.clip(lanes, 0, None).sum((0, 2)).max(), -np.clip(lanes, None, 0).sum((0, 2)).min()) * 128 < 32768, "hidden layer can overflow"
    digits, sent = net_walk(m)
    _, got = net_walk(m, digits)
    assert all(np.array_equal(sent[k], got[k]) for k in sent), "net round-trip mismatch"
    for start in range((125 * 143 + 1920) << 16, 1 << 40):
        payload, m["state"] = words_to_text(digits, start)
        if not re.search(r"\\[ \t\v\f]+\n", payload):  # g++ would join these lines, see encode_spkm_codec4f
            break
    assert text_to_words(payload, m["state"]) == digits, "text round-trip mismatch"  # type: ignore[arg-type]
    return payload


def encode_spkm_codec4f(m: dict[str, object], wrap_col: int = 400) -> str:
    """Encode loaded SPKM model into Codec 4f Direct Base94 string and self-verify bit-exact."""
    pw = bool(m["pw"])
    kb = int(m["kb"])
    H = int(m["H"])
    qa = int(m["qa"])
    sout = int(m["sout"])
    ft_orig: np.ndarray = np.asarray(m["ft_syms"], dtype=np.int32).copy()  # type: ignore[arg-type]
    # Zero unreachable pawn ranks and mirrored own-king files before delta coding.
    dead = [c * 384 + sq for c in (0, 1) for sq in range(64) if sq < 8 or sq >= 56]
    dead += [320 + sq for sq in range(64) if sq % 8 >= 4]
    ft_orig[:, np.asarray(dead)[:, None] * H + np.arange(H)] = 0
    fb_orig: np.ndarray = m["fb_syms"]  # type: ignore[assignment]
    ow_orig: np.ndarray = m["ow_syms"]  # type: ignore[assignment]

    max_ow = int(np.max(np.abs(ow_orig))) * sout if len(ow_orig) else 0
    assert qa * max_ow <= 32767, f"i16(qa*ow) overflow risk: qa={qa} * max|ow|={max_ow} > 32767"

    ft_enc = ft_orig.copy()
    for bk in range(1, kb):
        ft_enc[bk] = ft_orig[bk] - ft_orig[0]
    arr = np.transpose(ft_enc.reshape(kb, 12, 64, H), (0, 3, 1, 2)).reshape(kb, H, 12, 8, 8)

    # Verify unreachable squares (pawns on rank 0/7, horizontally-mirrored own king on files 4..7) are 0.
    assert np.all(arr[:, :, 0, 0, :] == 0) and np.all(arr[:, :, 0, 7, :] == 0), "Nonzero own-pawn rank 0/7 weight"
    assert np.all(arr[:, :, 6, 0, :] == 0) and np.all(arr[:, :, 6, 7, :] == 0), "Nonzero opp-pawn rank 0/7 weight"
    assert np.all(arr[:, :, 5, :, 4:] == 0), "Nonzero mirrored own-king file 4..7 weight"

    seq: list[list[int]] = [[] for _ in range(6)]
    for bk in range(kb):
        for h in range(H):
            for pc in range(12):
                r0 = 1 if pc % 6 == 0 else 0
                r1 = 7 if pc % 6 == 0 else 8
                f1 = 4 if pc == 5 else 8
                g = arr[bk, h, pc]
                e = [[0] * 8 for _ in range(8)]
                for r in range(r0, r1):
                    for f in range(f1):
                        if f == 0 and r == r0:
                            pr = 0
                        elif r == r0:
                            pr = int(g[r, f - 1])
                        elif f == 0:
                            pr = int(g[r - 1, f])
                        else:
                            pr = (int(g[r, f - 1]) + int(g[r - 1, f]) + 1) >> 1
                        ev = int(g[r, f]) - pr
                        e[r][f] = ev
                        a = abs(e[r][f - 1]) if f else 0
                        u = abs(e[r - 1][f]) if r > r0 else 0
                        v = a + u
                        if f == 0 or r == r0:
                            kc = 0
                        elif v == 0:
                            kc = 1
                        elif v < 2:
                            kc = 2
                        elif v < 4:
                            kc = 3
                        elif v < 8:
                            kc = 4
                        else:
                            kc = 5
                        seq[kc].append(ev)

    oi = H if pw else 2 * H
    ow2 = ow_orig.reshape(8, oi).copy()
    ow_diff = ow2.copy()
    for b in range(7, 0, -1):
        ow_diff[b] = ow2[b] - ow2[b - 1]

    parts = [_encode_rans_b94(seq[k]) for k in range(6)]
    # Feature biases, then bucket-delta output weights.
    tails = [np.concatenate([fb_orig, ow_diff.reshape(-1)])]
    parts += [_encode_rans_b94(t) for t in tails]
    payload = "".join(parts)
    assert all(1 <= ord(c) <= 127 and ord(c) != 13 for c in payload), "Payload contains non-Base125 char"
    # g++ folds backslash + horizontal whitespace + newline even inside raw strings, which would
    # silently drop bytes. ponytail: rare (~0.2% of nets); retrain/reseed if it fires.
    assert not re.search(r"\\[ \t\v\f]+\n", payload), "payload has backslash-whitespace-newline"

    # Bit-exact self-verification mirroring C++ nload() line-for-line (with line wrapping!)
    wrapped = payload
    D = [ord(ch) - 1 if ord(ch) < 13 else ord(ch) - 2 for ch in wrapped if ord(ch) > 0 and ord(ch) != 13]
    p_idx = 0
    dlen = len(D)

    def r1() -> int:
        nonlocal p_idx
        if p_idx >= dlen:
            return 0
        v = D[p_idx]
        p_idx += 1
        return v

    def r2() -> int:
        return r1() * BASE + r1()

    def rn(n: int) -> int:
        v = 0
        for _ in range(n):
            v = v * BASE + r1()
        return v

    sb = [0] * 6
    fr = [[0] * 2048 for _ in range(6)]
    cm = [[0] * 2048 for _ in range(6)]
    lt = [[0] * 4096 for _ in range(6)]
    zr = [0] * 6
    nx = [-1] * 6
    x = [0] * 6
    dp = [0] * 6
    de = [0] * 6

    def init_s(k: int) -> None:
        nonlocal p_idx
        sb[k] = r2() - 4096
        ns = r2()
        c = 0
        zr[k] = 0
        nx[k] = -1
        s = 0
        while s < ns:
            f = r1()
            if f == BASE_ESC:
                s += r1() + 1
                continue
            if f >= BASE_HALF:
                f = (f - BASE_HALF) * BASE + r1() + BASE_HALF
            fr[k][s] = f
            cm[k][s] = c
            for _ in range(f):
                lt[k][c] = s
                c += 1
            s += 1
        assert c == 4096, f"Stream {k} freq sum {c} != 4096"
        x[k] = rn(4)
        nd = rn(3)
        dp[k] = p_idx
        p_idx = min(p_idx + nd, dlen)
        de[k] = p_idx

    def rs(k: int) -> int:
        sl = x[k] & 4095
        s = lt[k][sl]
        x[k] = fr[k][s] * (x[k] >> 12) + (sl - cm[k][s])
        while x[k] < (1 << 19):
            d = D[dp[k]] if dp[k] < de[k] else 0
            if dp[k] < de[k]:
                dp[k] += 1
            x[k] = x[k] * BASE + d
        return s

    def dec(k: int) -> int:
        if zr[k]:
            zr[k] -= 1
            return 0
        s = nx[k] if nx[k] >= 0 else rs(k)
        nx[k] = -1
        if s < 2:
            pw_ = 1
            while s < 2:
                zr[k] += (s + 1) * pw_
                pw_ <<= 1
                s = rs(k)
            nx[k] = s
            zr[k] -= 1
            return 0
        return s - 2 + sb[k]

    for k in range(6):
        init_s(k)
    ft_rec = np.zeros((kb, 768 * H), dtype=np.int32)
    for bk in range(kb):
        for h in range(H):
            for pc in range(12):
                r0 = 1 if pc % 6 == 0 else 0
                r1_ = 7 if pc % 6 == 0 else 8
                f1 = 4 if pc == 5 else 8
                g = [[0] * 8 for _ in range(8)]
                e = [[0] * 8 for _ in range(8)]
                for r in range(r0, r1_):
                    for f in range(f1):
                        a = abs(e[r][f - 1]) if f else 0
                        u = abs(e[r - 1][f]) if r > r0 else 0
                        v = a + u
                        kc = 0 if (f == 0 or r == r0) else (1 if v == 0 else (2 if v < 2 else (3 if v < 4 else (4 if v < 8 else 5))))
                        if f == 0 and r == r0:
                            pr = 0
                        elif r == r0:
                            pr = g[r][f - 1]
                        elif f == 0:
                            pr = g[r - 1][f]
                        else:
                            pr = (g[r][f - 1] + g[r - 1][f] + 1) >> 1
                        e[r][f] = dec(kc)
                        g[r][f] = pr + e[r][f]
                        ft_rec[bk, (pc * 64 + r * 8 + f) * H + h] = g[r][f]
    for bk in range(1, kb):
        ft_rec[bk] += ft_rec[0]
    assert np.array_equal(ft_rec, ft_orig), "4f FT round-trip mismatch!"
    for t in tails:
        init_s(0)
        assert [dec(0) for _ in t] == t.tolist(), "4f tail round-trip mismatch!"
    return payload


def scalar_codebook(values: np.ndarray, size: int) -> np.ndarray:
    """Return a small 1D Lloyd codebook for already-quantized symbols."""
    if size < 2:
        raise ValueError("codebook size must be at least 2")
    vals = np.asarray(values, dtype=np.int32)
    uniq = np.unique(vals)
    if len(uniq) <= size:
        return uniq
    centers = np.rint(np.linspace(int(uniq[0]), int(uniq[-1]), size)).astype(np.int32)
    for _ in range(32):
        dist = np.abs(vals[:, None] - centers[None, :])
        labels = np.argmin(dist, axis=1)
        new = centers.copy()
        for i in range(size):
            members = vals[labels == i]
            if len(members):
                new[i] = int(np.rint(members.mean()))
        if np.array_equal(new, centers):
            break
        centers = new
    return np.unique(centers)


def apply_scalar_codebook(m: dict[str, object], size: int) -> tuple[dict[str, object], np.ndarray]:
    """Project FT, bias and output symbols onto one shared integer codebook."""
    out = dict(m)
    arrays = [np.asarray(m["ft_syms"], dtype=np.int32), np.asarray(m["fb_syms"], dtype=np.int32),
              np.asarray(m["ow_syms"], dtype=np.int32)]
    codebook = scalar_codebook(np.concatenate([a.reshape(-1) for a in arrays]), size)
    for key, arr in zip(("ft_syms", "fb_syms", "ow_syms"), arrays):
        out[key] = codebook[np.argmin(np.abs(arr[..., None] - codebook), axis=-1)].astype(np.int32)
    return out, codebook


def specialize_fixed_decoder(src: str) -> str:
    """Use the one-bucket H64 screlu loader used by the shipped net."""
    start = src.index("bool nload(){")
    end = src.index("\n}\n\nstruct Board", start) + 2
    fixed = r'''bool nload(){
 vector<u8>D;for(const char*q=ND;*q;++q){u8 c=u8(*q);if(c&&c!=13)D.push_back(c<13?c-1:c-2);}
 u32 p=0,len=u32(D.size());
 auto r1=[&]{RT p<len?int(D[p++]):0;};
 auto r2=[&]{int a=r1();RT a*125+r1();};
 auto rn=[&](int n){u32 v=0;F(i,n)v=v*125+r1();RT v;};
 static int sb[6],fr[6][2048],cm[6][2048],zr[6],nx[6];static u16 lt[6][4096];static u32 x[6],dp[6],de[6];
 auto init_s=[&](int k){sb[k]=r2()-4096;int ns=r2(),c=0;zr[k]=0;nx[k]=-1;for(int s=0;s<ns;){int f=r1();if(f==124){s+=r1()+1;continue;}if(f>=64)f=(f-64)*125+r1()+64;fr[k][s]=f;cm[k][s]=c;while(f--)lt[k][c++]=s;++s;}x[k]=rn(4);u32 nd=rn(3);dp[k]=p;de[k]=p=min(p+nd,len);};
 auto rs=[&](int k){u32 sl=x[k]&4095;int s=lt[k][sl];x[k]=fr[k][s]*(x[k]>>12)+(sl-cm[k][s]);while(x[k]<(1u<<19))x[k]=x[k]*125+(dp[k]<de[k]?D[dp[k]++]:0);RT s;};
 auto dec=[&](int k){if(zr[k]){--zr[k];RT 0;}int s=nx[k]>=0?nx[k]:rs(k);nx[k]=-1;if(s<2){int pw=1;while(s<2){zr[k]+=(s+1)*pw;pw<<=1;s=rs(k);}nx[k]=s;--zr[k];RT 0;}RT s-2+sb[k];};
 F(k,6)init_s(k);
 F(h,64)F(pc,12){int g[8][8],e[8][8],r0=pc%6?0:1,r1_=pc%6?8:7,f1=pc==5?4:8;for(int r=r0;r<r1_;++r)F(f,f1){int a=f?abs(e[r][f-1]):0,u=r>r0?abs(e[r-1][f]):0,v=a+u;int kc=(!f||r==r0)?0:(!v?1:v<2?2:v<4?3:v<8?4:5);int pr=(!f&&r==r0)?0:(r==r0?g[r][f-1]:(!f?g[r-1][f]:(g[r][f-1]+g[r-1][f]+1)>>1));e[r][f]=dec(kc);g[r][f]=pr+e[r][f];nfw[(pc*64+r*8+f)*64+h]=g[r][f]*NSFT;}}
 init_s(0);F(i,64)nfb[i]=dec(0)*NSFT;F(i,1024)now_[i]=dec(0)*NSOUT;F(i,1024)if(i>=128)now_[i]+=now_[i-128];
 RT 1;
}'''
    return src[:start] + fixed + src[end:]


# ---------------------------------------------------------------------------
# Lexer-Exact C++20 Tokenizer, Dead-Branch Stripper, and Frequency-Optimal Minifier
# ---------------------------------------------------------------------------
def strip_block(src: str, tag: str) -> str:
    return re.sub(
        rf"//\s*@{tag}_START.*?//\s*@{tag}_END\r?\n?",
        "",
        src,
        flags=re.DOTALL,
    )


_MULTI_OPS = (
    "<<=", ">>=", "::", "->", "<<", ">>", "<=", ">=", "==", "!=",
    "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=",
)


def tokenize_line(line: str) -> list[tuple[str, str]]:
    """Lex a single non-preprocessor C++20 line into (kind, text) tokens.

    Kinds: 'RAW', 'STR', 'NUM', 'ID', 'OP', 'PUNC'. Whitespace is discarded.
    """
    toks: list[tuple[str, str]] = []
    i, n = 0, len(line)
    while i < n:
        ch = line[i]
        if ch.isspace():
            i += 1
            continue
        # Raw string literal R"delim(...)delim"
        if ch == "R" and i + 1 < n and line[i + 1] == '"':
            lp = line.find("(", i + 2)
            assert lp != -1, f"Unterminated raw string opener in: {line[i:i+20]}"
            delim = line[i + 2 : lp]
            end_pat = f'){delim}"'
            end = line.find(end_pat, lp + 1)
            assert end != -1, f"Unterminated raw string literal in: {line[i:i+20]}"
            toks.append(("RAW", line[i : end + len(end_pat)]))
            i = end + len(end_pat)
            continue
        # Quoted string or char literal
        if ch in ('"', "'"):
            q = ch
            j = i + 1
            while j < n:
                if line[j] == "\\" and j + 1 < n:
                    j += 2
                    continue
                if line[j] == q:
                    j += 1
                    break
                j += 1
            toks.append(("STR", line[i:j]))
            i = j
            continue
        # Numeric literal (hex, int, float with suffixes like ull, ll, u, f)
        if ch.isdigit() or (ch == "." and i + 1 < n and line[i + 1].isdigit()):
            j = i
            if line[j : j + 2] in ("0x", "0X"):
                j += 2
                while j < n and (line[j] in "0123456789abcdefABCDEF'"):
                    j += 1
            else:
                while j < n and (line[j].isdigit() or line[j] == "'"):
                    j += 1
                if j < n and line[j] == ".":
                    j += 1
                    while j < n and (line[j].isdigit() or line[j] == "'"):
                        j += 1
                if j < n and line[j] in "eE":
                    j += 1
                    if j < n and line[j] in "+-":
                        j += 1
                    while j < n and line[j].isdigit():
                        j += 1
            while j < n and line[j] in "uUlLfF":
                j += 1
            toks.append(("NUM", line[i:j]))
            i = j
            continue
        # Identifier
        if ch.isalpha() or ch == "_":
            j = i + 1
            while j < n and (line[j].isalnum() or line[j] == "_"):
                j += 1
            toks.append(("ID", line[i:j]))
            i = j
            continue
        # Multi-char operators
        matched = False
        for op in _MULTI_OPS:
            if line.startswith(op, i):
                toks.append(("OP", op))
                i += len(op)
                matched = True
                break
        if matched:
            continue
        toks.append(("PUNC", ch))
        i += 1
    return toks


def _is_ident_char(c: str) -> bool:
    return c.isalnum() or c == "_"


def _needs_space(left: str, right: str) -> bool:
    if not left or not right:
        return False
    c1, c2 = left[-1], right[0]
    if _is_ident_char(c1) and _is_ident_char(c2):
        return True
    if c1 == c2 and c1 in "+-<>&|:":
        return True
    if c1 == "/" and c2 in "/*":
        return True
    if c1 == "*" and c2 == "/":
        return True
    if c1 == "#" or c2 == "#":
        return True
    # Avoid forming >>= or <<= or <= etc. from separate tokens like > and =
    if c1 in "<>=!+-*/%&|^" and c2 == "=":
        return True
    if c1 == "-" and c2 == ">":
        return True
    # Avoid user-defined literal merge like `"str"foo` or `'a'foo`
    if c1 in ('"', "'") and _is_ident_char(c2):
        return True
    return False


def render_tokens(toks: list[tuple[str, str]]) -> str:
    out: list[str] = []
    for _, text in toks:
        if out and _needs_space(out[-1], text):
            out.append(" ")
        out.append(text)
    return "".join(out)


def compact_cpp(src: str) -> str:
    """Strip comments/blank lines and normalize whitespace per line without joining yet."""
    out_lines: list[str] = []
    for raw in src.splitlines():
        s = raw.strip()
        if not s or s.startswith("//"):
            continue
        if s.startswith("#"):
            out_lines.append(s)
            continue
        # Strip trailing // comment outside string/raw-string literals
        in_str = False
        esc = False
        cut = len(s)
        i = 0
        while i < len(s) - 1:
            ch = s[i]
            if esc:
                esc = False
                i += 1
                continue
            if not in_str and ch == "R" and s[i + 1] == '"':
                lp = s.find("(", i + 2)
                if lp != -1:
                    delim = s[i + 2 : lp]
                    end = s.find(f'){delim}"', lp + 1)
                    if end != -1:
                        i = end + len(delim) + 2
                        continue
            if ch == "\\" and in_str:
                esc = True
                i += 1
                continue
            if ch == '"':
                in_str = not in_str
            elif not in_str and ch == "/" and s[i + 1] == "/":
                cut = i
                break
            i += 1
        s = s[:cut].strip()
        if s:
            out_lines.append(render_tokens(tokenize_line(s)))
    return "\n".join(out_lines) + "\n"


def join_code_lines(code: str, max_line: int = 400, guard_tokens: set[str] | None = None) -> str:
    """Safely pack consecutive non-preprocessor lines up to `max_line` bytes without triggering -Wmisleading-indentation."""
    guards = guard_tokens or {"if", "for", "while", "else", "EI", "F"}

    def starts_with_guard(line: str) -> bool:
        m = re.match(r"([A-Za-z_][A-Za-z0-9_]*)", line)
        return bool(m and m.group(1) in guards)

    final_lines: list[str] = []
    buf = ""
    for line in code.splitlines():
        if line.startswith("#") or 'R"' in line:
            if buf:
                final_lines.append(buf)
                buf = ""
            final_lines.append(line)
            continue
        if not line:
            continue
        if not buf:
            if starts_with_guard(line):
                final_lines.append(line)
            else:
                buf = line
        else:
            sep = " " if _needs_space(buf, line) else ""
            if len(buf) + len(sep) + len(line) <= max_line:
                buf = buf + sep + line
            else:
                final_lines.append(buf)
                if starts_with_guard(line):
                    final_lines.append(line)
                    buf = ""
                else:
                    buf = line
    if buf:
        final_lines.append(buf)
    return "\n".join(final_lines) + "\n"


# Reserved C++20 keywords, stdlib symbols, builtins, and protected names that must
# NEVER be globally renamed as user identifiers.
_RESERVED_IDENTS: frozenset[str] = frozenset({
    "__builtin_bswap64", "vector_size",
    # C++ keywords
    "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor",
    "bool", "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t",
    "class", "compl", "concept", "const", "consteval", "constexpr", "constinit",
    "const_cast", "continue", "co_await", "co_return", "co_yield", "decltype",
    "default", "delete", "do", "double", "dynamic_cast", "else", "enum",
    "explicit", "export", "extern", "false", "float", "for", "friend", "goto",
    "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept",
    "not", "not_eq", "nullptr", "operator", "or", "or_eq", "private", "protected",
    "public", "register", "reinterpret_cast", "requires", "return", "short",
    "signed", "sizeof", "static", "static_assert", "static_cast", "struct",
    "switch", "template", "this", "thread_local", "throw", "true", "try",
    "typedef", "typeid", "typename", "union", "unsigned", "using", "virtual",
    "void", "volatile", "wchar_t", "while", "xor", "xor_eq",
    # Entry point, stdlib types/funcs/members, builtins, special macros
    "main", "std", "ND",
    "uint8_t", "uint16_t", "uint32_t", "uint64_t", "int8_t", "int16_t",
    "int32_t", "int64_t", "size_t", "ptrdiff_t",
    "vector", "string", "pair", "istringstream", "bad_alloc",
    "ios", "cin", "cout", "cerr", "endl", "sync_with_stdio", "tie",
    "chrono", "steady_clock", "time_point", "duration_cast", "milliseconds",
    "now", "count", "getline", "move", "find", "min", "max", "clamp", "abs",
    "log", "lround", "sqrt", "target", "__builtin_ia32_pmaddubsw256", "__builtin_ia32_pmaddwd256", "__builtin_ia32_phaddd256", "madvise", "__bss_start", "_end", "extern", "__builtin_clzll", "countr_zero", "popcount", "rotr",
    "memcpy", "memset", "memcmp", "strchr", "strtoll", "strlen", "tolower",
    "size", "empty", "clear", "begin", "end", "first", "second", "swap",
    "assign", "push_back", "c_str",
    "__builtin_prefetch", "__builtin_ctzll", "__builtin_popcountll", "__attribute__", "always_inline", "target_clones",
    "zz0", "zzp", "zzrr",
    "__restrict__",
    # Pre-defined macros handled explicitly
    "TC", "A2", "AI", "RS", "F", "RT", "Z", "B1", "CL", "EI",
    # Type aliases handled explicitly
    "u8", "u16", "u32", "u64", "i16", "i64", "Board",
})


def _fold_constants(code: str, kb_mode: str, nsout: int) -> str:
    """Fold trivial compile-time arithmetic left over from inlined network constants."""
    # Replace constant multiplications/expressions like 1*768*96, (96+15)&~15, 8*192, 128-1, etc.
    def eval_mul(m: re.Match[str]) -> str:
        return str(int(m.group(1)) * int(m.group(2)))

    # (NH+15)&~15
    code = re.sub(r"\((\d+)\+15\)&~15", lambda m: str((int(m.group(1)) + 15) & ~15), code)
    # 1*768*NH -> 768*NH -> numeric
    code = re.sub(r"\b1\*768\*(\d+)\b", lambda m: str(768 * int(m.group(1))), code)
    code = re.sub(r"\b(\d+)\*768\*(\d+)\b", lambda m: str(int(m.group(1)) * 768 * int(m.group(2))), code)
    code = re.sub(r"\[8\*(\d+)\]", lambda m: f"[{8 * int(m.group(1))}]", code)
    code = re.sub(r"<8\*(\d+);", lambda m: f"<{8 * int(m.group(1))};", code)
    code = re.sub(r"\*\(2\*(\d+)\)", lambda m: f"*{2 * int(m.group(1))}", code)
    code = re.sub(r"\?(\d+)-1:0", lambda m: f"?{int(m.group(1)) - 1}:0", code)
    code = re.sub(r"\?(\d+)\*(\d+)-1:0", lambda m: f"?{int(m.group(1)) * int(m.group(2)) - 1}:0", code)
    if nsout == 1:
        code = code.replace("*1;", ";")
    if kb_mode == "1":
        # Strip dead kbuk() and outer F(bk,1) loop when single king bucket
        code = re.sub(r"AI int kbuk\(int k,int s\)\{\(void\)k;\(void\)s;RT 0;\}\n?", "", code)
        code = code.replace("kbuk(k,s)*768+", "")
        code = code.replace("kbuk(nk,s)!=kbuk(ok,s)||", "")
        code = code.replace("F(bk,1)F(h,", "F(h,")
        code = code.replace("size_t(bk)*768+", "")
    return code


def minify_cpp(code: str, extra_consts: dict[str, str] | None = None, kb_mode: str = "1", nsout: int = 1) -> tuple[str, set[str]]:
    """Lexer-exact global + per-function-local frequency-optimal minifier."""
    const_inline: dict[str, str] = {
        "P": "0", "N": "1", "BI": "2", "R": "3", "Q": "4", "K": "5", "NO": "6",
        "FQ": "0", "FD": "1", "FK": "2", "FQC": "3", "FC": "4", "FE": "5",
        "HM": "16384", "CS": "16384", "CM_": "16383", "CSC": "256", "CMX": "8192",
        "PS": "256", "PM": "255",
    }
    if extra_consts:
        const_inline.update(extra_consts)

    # Remove inlined constant declarations
    code = re.sub(r"constexpr int P=0,N=1,BI=2,R=3,Q=4,K=5,NO=6,", "constexpr int ", code)
    code = re.sub(r"constexpr u16 FQ=0,FD=1,FK=2,FQC=3,FC=4,FE=5;\n?", "", code)
    code = re.sub(r"constexpr int HM=16384,CS=16384,CM_=CS-1,CSC=256,CMX=CSC\*32,PS=256,PM=PS-1;\n?", "", code)
    if extra_consts:
        code = re.sub(r"constexpr int NKB=[^;]+;\n?", "", code)
        code = re.sub(r"constexpr int NOI=[^;]+;\n?", "", code)

    # Phase 1: Inline compile-time constants via exact token replacement
    lines = code.splitlines()
    inlined_lines: list[str] = []
    for line in lines:
        if line.startswith("#") or line.startswith("using namespace "):
            inlined_lines.append(line)
            continue
        toks = tokenize_line(line)
        new_toks: list[tuple[str, str]] = []
        for idx, (k, v) in enumerate(toks):
            prev_cc = idx > 0 and toks[idx - 1] == ("OP", "::")
            if k == "ID" and not prev_cc and v in const_inline:
                new_toks.append(("NUM", const_inline[v]))
            else:
                new_toks.append((k, v))
        inlined_lines.append(render_tokens(new_toks))
    code = "\n".join(inlined_lines) + "\n"
    code = _fold_constants(code, kb_mode, nsout)

    # Phase 2: Identify T struct member names (ONLY accessed via T.<field>)
    t_members: list[str] = []
    m_t = re.search(r"struct\{([^}]+)\}T\{\};", code, flags=re.DOTALL)
    if m_t:
        t_body = m_t.group(1)
        for stmt in t_body.split(";"):
            stmt = stmt.strip()
            if not stmt:
                continue
            toks_s = tokenize_line(stmt)
            for idx, (k, v) in enumerate(toks_s):
                if k == "ID" and idx + 1 < len(toks_s) and toks_s[idx + 1] == ("PUNC", "["):
                    if v not in t_members:
                        t_members.append(v)
    t_member_set = set(t_members)

    # Tokenize every body line once and map each body line to its top-level block ID
    raw_lines = code.splitlines()
    body_tok_lines: list[list[tuple[str, str]] | None] = []
    line_block: list[int] = [-1] * len(raw_lines)
    t_access_lines: set[int] = set()
    in_t_struct = False
    cur_blk = 0
    bdepth_blk = 0
    for li, line in enumerate(raw_lines):
        if line.startswith("#") or line.startswith("using namespace "):
            body_tok_lines.append(None)
            continue
        if line.startswith("struct{"):
            in_t_struct = True
        if in_t_struct:
            t_access_lines.add(li)
        if "}T{};" in line:
            in_t_struct = False
        toks = tokenize_line(line)
        # Normalize `else if` -> `EI`, `continue;` -> `@CONT`, `break;` -> `@BRK`
        nt: list[tuple[str, str]] = []
        i = 0
        while i < len(toks):
            if i + 1 < len(toks) and toks[i] == ("ID", "else") and toks[i + 1] == ("ID", "if"):
                nt.append(("ID", "EI"))
                i += 2
            elif i + 1 < len(toks) and toks[i] == ("ID", "continue") and toks[i + 1] == ("PUNC", ";"):
                nt.append(("ID", "@CONT"))
                i += 2
            elif i + 1 < len(toks) and toks[i] == ("ID", "break") and toks[i + 1] == ("PUNC", ";"):
                nt.append(("ID", "@BRK"))
                i += 2
            else:
                nt.append(toks[i])
                i += 1
        body_tok_lines.append(nt)
        line_block[li] = cur_blk
        for _, v in nt:
            if v == "{":
                bdepth_blk += 1
            elif v == "}":
                bdepth_blk -= 1
        if bdepth_blk == 0:
            cur_blk += 1

    # Helper to check if token at (li, idx) is a scoped T.<member>
    def is_t_member_tok(li: int, toks: list[tuple[str, str]], idx: int) -> bool:
        k, v = toks[idx]
        if k != "ID" or v not in t_member_set:
            return False
        if idx >= 2 and toks[idx - 1] == ("PUNC", ".") and toks[idx - 2] == ("ID", "T"):
            return True
        if li in t_access_lines and idx + 1 < len(toks) and toks[idx + 1] == ("PUNC", "["):
            return True
        return False

    # Classify ALL user identifiers into `global_ids` vs `local_ids`!
    # An identifier is in `global_ids` if it:
    #   - appears at brace depth 0 outside () and [] (global vars, functions, structs, using aliases)
    #   - appears as a member declaration inside any struct{} at struct depth 1 outside () and []
    #   - appears immediately after `.` or `->`
    #   - is referenced by a compound idiom expansion (`b`, `m`, `mt`, `mf`, `T`, `Board`)
    global_ids: set[str] = {"b", "m", "mt", "mf", "T"}
    bdepth = 0
    pdepth = 0
    sdepth = 0
    in_struct_bdepth: list[int] = []
    prev_was_struct = False
    for li, toks in enumerate(body_tok_lines):
        if toks is None:
            continue
        for idx, (k, v) in enumerate(toks):
            if k == "ID" and v == "struct":
                prev_was_struct = True
            if v == "{":
                bdepth += 1
                if prev_was_struct:
                    in_struct_bdepth.append(bdepth)
                    prev_was_struct = False
            elif v == "}":
                if in_struct_bdepth and in_struct_bdepth[-1] == bdepth:
                    in_struct_bdepth.pop()
                bdepth -= 1
            elif v == "(":
                pdepth += 1
            elif v == ")":
                pdepth -= 1
            elif v == "[":
                sdepth += 1
            elif v == "]":
                sdepth -= 1
            elif v == ";":
                prev_was_struct = False

            if k != "ID" or v in _RESERVED_IDENTS or v.startswith("@"):
                continue
            if idx > 0 and toks[idx - 1] == ("OP", "::"):
                continue
            if is_t_member_tok(li, toks, idx):
                continue
            if idx > 0 and toks[idx - 1] in (("PUNC", "."), ("OP", "->")):
                global_ids.add(v)
            elif bdepth == 0 and pdepth == 0 and sdepth == 0:
                global_ids.add(v)
            elif in_struct_bdepth and bdepth == in_struct_bdepth[-1] and pdepth == 0 and sdepth == 0:
                global_ids.add(v)

    # Count compound patterns BEFORE global naming
    def count_pattern(pred) -> int:
        c = 0
        for toks in body_tok_lines:
            if toks is None:
                continue
            i = 0
            while i < len(toks):
                step = pred(toks, i)
                if step:
                    c += 1
                    i += step
                else:
                    i += 1
        return c

    def _match_rt0(toks, i):
        if i + 2 < len(toks) and toks[i] == ("ID", "RT") and toks[i + 1] == ("NUM", "0") and toks[i + 2] == ("PUNC", ";"):
            return 3
        return 0

    def _match_cboard(toks, i):
        if (
            i + 3 < len(toks)
            and toks[i] == ("ID", "const")
            and toks[i + 1] == ("ID", "Board")
            and toks[i + 2] == ("PUNC", "&")
            and toks[i + 3] == ("ID", "b")
            and (i + 4 >= len(toks) or toks[i + 4] in (("PUNC", ","), ("PUNC", ")")))
        ):
            return 4
        return 0

    def _match_endl(toks, i):
        if i + 2 < len(toks) and toks[i] == ("OP", "<<") and toks[i + 1] == ("ID", "endl") and toks[i + 2] == ("PUNC", ";"):
            return 3
        return 0

    def _match_255sh(toks, i):
        if i + 1 < len(toks) and toks[i] == ("NUM", "255ull") and toks[i + 1] == ("OP", "<<"):
            return 2
        return 0

    def _match_empty(toks, i):
        if i + 2 < len(toks) and toks[i] == ("ID", "empty") and toks[i + 1] == ("PUNC", "(") and toks[i + 2] == ("PUNC", ")"):
            return 3
        return 0

    def _match_size(toks, i):
        if i + 2 < len(toks) and toks[i] == ("ID", "size") and toks[i + 1] == ("PUNC", "(") and toks[i + 2] == ("PUNC", ")"):
            return 3
        return 0

    def _match_cout_sh(toks, i):
        if i + 1 < len(toks) and toks[i] == ("ID", "cout") and toks[i + 1] == ("OP", "<<"):
            return 2
        return 0

    def _match_mt_m(toks, i):
        if (
            i + 3 < len(toks)
            and toks[i] == ("ID", "mt")
            and toks[i + 1] == ("PUNC", "(")
            and toks[i + 2] == ("ID", "m")
            and toks[i + 3] == ("PUNC", ")")
            and (i == 0 or toks[i - 1] != ("ID", "int"))
        ):
            return 4
        return 0

    def _match_mf_m(toks, i):
        if (
            i + 3 < len(toks)
            and toks[i] == ("ID", "mf")
            and toks[i + 1] == ("PUNC", "(")
            and toks[i + 2] == ("ID", "m")
            and toks[i + 3] == ("PUNC", ")")
            and (i == 0 or toks[i - 1] != ("ID", "int"))
        ):
            return 4
        return 0

    idioms = [
        ("@RT0", _match_rt0, 4, 4),
        ("@CBB", _match_cboard, 5, 5),
        ("@ENDL", _match_endl, 7, 7),
        ("@B255", _match_255sh, 8, 8),
        ("@EMP", _match_empty, 7, 7),
        ("@SIZ", _match_size, 6, 6),
        ("@COUT", _match_cout_sh, 6, 6),
        ("@MTM", _match_mt_m, 4, 4),
        ("@MFM", _match_mf_m, 4, 4),
    ]
    active_idioms: dict[str, int] = {}
    for key, mfn, orig_b, def_body_b in idioms:
        cnt = count_pattern(mfn)
        if cnt * (orig_b - 2) > 12 + def_body_b:
            active_idioms[key] = cnt
            for li, toks in enumerate(body_tok_lines):
                if toks is None:
                    continue
                nt = []
                i = 0
                while i < len(toks):
                    step = mfn(toks, i)
                    if step:
                        nt.append(("ID", key))
                        i += step
                    else:
                        nt.append(toks[i])
                        i += 1
                body_tok_lines[li] = nt

    # Recompute exact token counts after idiom substitution
    tok_counts: dict[str, int] = {}
    for li, toks in enumerate(body_tok_lines):
        if toks is None:
            continue
        for idx, (k, v) in enumerate(toks):
            if k != "ID":
                continue
            if idx > 0 and toks[idx - 1] == ("OP", "::"):
                continue
            if is_t_member_tok(li, toks, idx):
                continue
            tok_counts[v] = tok_counts.get(v, 0) + 1

    const_total = tok_counts.get("const", 0) + tok_counts.get("constexpr", 0)
    u64_total = tok_counts.get("u64", 0) + tok_counts.get("size_t", 0)

    # Pure locals do NOT compete for global 52 slots — they get per-function 1-char names!
    all_user = {
        ident for ident, cnt in tok_counts.items()
        if ident not in _RESERVED_IDENTS and not ident.startswith("@") and cnt > 0
    }
    global_user = all_user & global_ids
    local_user = all_user - global_ids

    # Build the global candidate list (macros + types + global/member user idents)
    items: list[tuple[str, str, int, int]] = []

    pre_macros = ["AI", "RS", "TC", "A2", "F", "RT", "Z", "B1", "CL", "EI"]
    for pm in pre_macros:
        c = tok_counts.get(pm, 0)
        if c > 0 or pm == "RT":
            items.append(("PRE_MAC", pm, c + 1, len(pm)))

    type_aliases = [
        ("u64", u64_total),
        ("u16", tok_counts.get("u16", 0)),
        ("u8", tok_counts.get("u8", 0)),
        ("i16", tok_counts.get("i16", 0)),
        ("i64", tok_counts.get("i64", 0)),
        ("u32", tok_counts.get("u32", 0)),
        ("Board", tok_counts.get("Board", 0)),
    ]
    for tk, tc in type_aliases:
        if tc > 0:
            items.append(("TYPE", tk, tc + 1, len(tk)))

    kw_candidates = [
        ("if", "if"),
        ("int", "int"),
        ("const", "const"),
        ("bool", "bool"),
        ("for", "for"),
        ("void", "void"),
        ("auto", "auto"),
        ("@BRK", "break;"),
        ("@CONT", "continue;"),
        ("while", "while"),
        ("else", "else"),
        ("string", "string"),
        ("vector", "vector"),
        ("struct", "struct"),
        ("push_back", "push_back"),
        ("countr_zero", "countr_zero"),
        ("popcount", "popcount"),
        ("memcpy", "memcpy"),
        ("memset", "memset"),
        ("memcmp", "memcmp"),
        ("istringstream", "istringstream"),
        ("static", "static"),
        ("cout", "cout"),
        ("max", "max"),
        ("min", "min"),
        ("char", "char"),
        ("abs", "abs"),
        ("using", "using"),
    ]
    for kw, body_str in kw_candidates:
        cnt = const_total if kw == "const" else tok_counts.get(kw, 0)
        if cnt == 0:
            continue
        eff_len = len(body_str)
        if eff_len == 2:
            if cnt > 15:
                items.append(("KW_MAC", kw, cnt + 1, eff_len))
        else:
            if cnt * (eff_len - 2) > 12 + eff_len or (cnt >= 10 and cnt * (eff_len - 1) > 11 + eff_len):
                items.append(("KW_MAC", kw, cnt + 1, eff_len))

    for key, cnt in active_idioms.items():
        items.append(("IDIOM", key, cnt + 1, 5))

    for uid in sorted(global_user):  # ties in weight must not depend on the hash seed
        items.append(("USER", uid, tok_counts[uid], len(uid)))

    # Only forbid reserved 1-2 char tokens that remain unrenamed in output (`if`, `do`, `or`, `ND`)
    pre_macro_set = set(pre_macros)
    type_alias_set = {tk for tk, _ in type_aliases}
    forbidden_targets: set[str] = {"if", "do", "or", "ND"}
    for ident in tok_counts:
        if ident in _RESERVED_IDENTS and len(ident) <= 2 and ident not in pre_macro_set and ident not in type_alias_set:
            forbidden_targets.add(ident)

    alpha = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
    alnum = "0123456789" + alpha
    pool1 = [a for a in alpha if a not in forbidden_targets]
    pool2 = [a + b for a in alpha for b in alnum if (a + b) not in forbidden_targets]

    items.sort(key=lambda x: x[2], reverse=True)

    # Pre-group body lines by top-level block `blk` once
    blk_lines: dict[int, list[int]] = {}
    for li, b_id in enumerate(line_block):
        if b_id >= 0:
            blk_lines.setdefault(b_id, []).append(li)

    def build_variant(max_1char_macros: int) -> tuple[str, set[str]]:
        assigned: dict[str, str] = {}
        used_macros: set[str] = set()
        p1_idx = 0
        p2_idx = 0
        n_1char_macros = 0

        for kind, key, weight, orig_len in items:
            is_mac = kind in ("PRE_MAC", "KW_MAC", "IDIOM")
            can_take_1 = (p1_idx < len(pool1)) and (not is_mac or n_1char_macros < max_1char_macros)
            if can_take_1:
                name = pool1[p1_idx]
                p1_idx += 1
                if is_mac:
                    n_1char_macros += 1
            else:
                if kind == "KW_MAC":
                    cnt = weight - 1
                    if orig_len <= 2 or cnt * (orig_len - 2) <= 12 + orig_len:
                        continue
                name = pool2[p2_idx]
                p2_idx += 1
            assigned[key] = name
            if is_mac:
                used_macros.add(name)

        used_types = {assigned[tk] for tk, _ in type_aliases if tk in assigned}
        free_t_chars = [c for c in alpha if c not in used_macros and c not in used_types]
        assert len(free_t_chars) >= len(t_members), "Not enough non-macro 1-char names for T members"
        t_member_map = {m: free_t_chars[i] for i, m in enumerate(t_members)}

        rep: dict[str, str] = {}
        for kind, key, _, _ in items:
            if key in assigned:
                rep[key] = assigned[key]
        if "const" in assigned:
            rep["constexpr"] = assigned["const"]
        if "u64" in assigned:
            rep["size_t"] = assigned["u64"]
        if "@CONT" not in rep:
            rep["@CONT"] = "continue;"
        if "@BRK" not in rep:
            rep["@BRK"] = "break;"

        non_macro_pool1 = [c for c in pool1 if c not in used_macros]
        non_macro_pool2 = [c for c in pool2 if c not in used_macros]
        local_map_by_blk: dict[int, dict[str, str]] = {}

        for b_id, lis in blk_lines.items():
            used_in_blk: set[str] = set(used_macros) | forbidden_targets
            local_counts: dict[str, int] = {}
            for li in lis:
                toks = body_tok_lines[li]
                assert toks is not None
                for idx, (k, v) in enumerate(toks):
                    if k != "ID":
                        continue
                    if idx > 0 and toks[idx - 1] == ("OP", "::"):
                        continue
                    if is_t_member_tok(li, toks, idx):
                        continue
                    if v in local_user:
                        local_counts[v] = local_counts.get(v, 0) + 1
                    else:
                        used_in_blk.add(rep.get(v, v))
            if not local_counts:
                continue
            for li in lis:
                toks = body_tok_lines[li]
                assert toks is not None
                for k, v in toks:
                    if k == "ID" and v in active_idioms:
                        if v == "@CBB":
                            used_in_blk.update([rep.get("b", "b"), rep.get("Board", "Board")])
                        elif v == "@MTM":
                            used_in_blk.update([rep.get("mt", "mt"), rep.get("m", "m")])
                        elif v == "@MFM":
                            used_in_blk.update([rep.get("mf", "mf"), rep.get("m", "m")])
            avail = [c for c in non_macro_pool1 if c not in used_in_blk] + [
                c for c in non_macro_pool2 if c not in used_in_blk
            ]
            ranked_locals = sorted(local_counts.items(), key=lambda x: (-x[1], x[0]))
            local_map_by_blk[b_id] = {loc: avail[i_l] for i_l, (loc, _) in enumerate(ranked_locals)}

        kw_macro_defs = [f"#define {assigned[kw]} {body_str}" for kw, body_str in kw_candidates if kw in assigned]
        pre_rename = {pm: assigned[pm] for pm in pre_macros if pm in assigned}
        rt_name = assigned.get("RT", "RT")
        const_name = assigned.get("const", "const")
        board_name = assigned.get("Board", "Board")
        b_name = assigned.get("b", "b")
        m_name = assigned.get("m", "m")
        mt_name = assigned.get("mt", "mt")
        mf_name = assigned.get("mf", "mf")
        cout_name = assigned.get("cout", "cout")

        idiom_expansions = {
            "@RT0": f"{rt_name} 0;",
            "@CBB": f"{const_name} {board_name}&{b_name}",
            "@ENDL": "<<endl;",
            "@B255": "255ull<<",
            "@EMP": "empty()",
            "@SIZ": "size()",
            "@COUT": f"{cout_name}<<",
            "@MTM": f"{mt_name}({m_name})",
            "@MFM": f"{mf_name}({m_name})",
        }
        idiom_macro_defs = [
            f"#define {assigned[k]} {idiom_expansions[k]}"
            for k in active_idioms
            if k in assigned
        ]

        int_name = assigned.get("int", "int")
        for_name = assigned.get("for", "for")
        else_name = assigned.get("else", "else")
        if_name = assigned.get("if", "if")
        memset_name = assigned.get("memset", "memset")

        body_mac_set = {for_name, int_name, memset_name}
        safe_p = [c for c in "ijklxyzpqrstuvw" if c not in body_mac_set]
        fp1, fp2 = safe_p[0], safe_p[1]

        out_lines: list[str] = []
        injected_kw = False
        injected_idioms = False
        for li, raw in enumerate(raw_lines):
            if raw.startswith("#"):
                s = raw
                if s.startswith("#define "):
                    m_def = re.match(r"^#define\s+([A-Za-z_][A-Za-z0-9_]*)(\([^)]*\))?(.*)$", s)
                    if m_def:
                        mname, margs, mbody = m_def.group(1), m_def.group(2) or "", m_def.group(3)
                        if mname in pre_rename:
                            new_m = pre_rename[mname]
                            if mname == "F":
                                margs = f"({fp1},{fp2})"
                                mbody = f" {for_name}({int_name} {fp1}=0;{fp1}<({fp2});++{fp1})"
                            elif mname == "EI":
                                mbody = f" {else_name} {if_name}"
                            elif mname == "Z" and "memset" in assigned:
                                margs = f"({fp1})"
                                mbody = f" {memset_name}(&({fp1}),0,sizeof({fp1}))"
                            s = f"#define {new_m}{margs}{mbody}"
                out_lines.append(s)
                if not injected_idioms and re.match(r"^#define\s+EI\b", raw):
                    out_lines.extend(idiom_macro_defs)
                    injected_idioms = True
                continue

            if raw.startswith("using namespace "):
                out_lines.append(raw)
                if not injected_kw:
                    out_lines.extend(kw_macro_defs)
                    injected_kw = True
                continue

            toks = body_tok_lines[li]
            assert toks is not None
            lmap = local_map_by_blk.get(line_block[li], {})
            new_toks: list[tuple[str, str]] = []
            for idx, (k, v) in enumerate(toks):
                if k != "ID":
                    new_toks.append((k, v))
                    continue
                if idx > 0 and toks[idx - 1] == ("OP", "::"):
                    new_toks.append((k, v))
                    continue
                if is_t_member_tok(li, toks, idx):
                    new_toks.append(("ID", t_member_map[v]))
                    continue
                if v in lmap:
                    new_toks.append(("ID", lmap[v]))
                elif v in rep:
                    new_toks.append(("ID", rep[v]))
                else:
                    new_toks.append((k, v))
            out_lines.append(render_tokens(new_toks))

        if not injected_idioms and idiom_macro_defs:
            idx_u = next(i for i, l in enumerate(out_lines) if l.startswith("using namespace "))
            out_lines[idx_u + 1 + len(kw_macro_defs) : idx_u + 1 + len(kw_macro_defs)] = idiom_macro_defs

        guard_names = {
            assigned.get("if", "if"),
            assigned.get("for", "for"),
            assigned.get("while", "while"),
            assigned.get("else", "else"),
            assigned.get("EI", "EI"),
            assigned.get("F", "F"),
        }
        return "\n".join(out_lines) + "\n", guard_names

    # Auto-pick the exact 1-char macro cap minimizing total minified bytes
    best_res: tuple[str, set[str]] | None = None
    for mm in (6, 8, 10, 12, 14, 16, 20):
        cand = build_variant(mm)
        if best_res is None or len(cand[0]) < len(best_res[0]):
            best_res = cand
    assert best_res is not None
    return best_res


# ---------------------------------------------------------------------------
# Verification Suite (19-FEN 0cp NNUE Parity + Strict UCI + Low-Clock)
# ---------------------------------------------------------------------------
def _cdiv(a: int, b: int) -> int:
    return -((-a) // b) if a < 0 else a // b


def _assert_uci_line(ln: str) -> None:
    assert re.match(r"^(id |option |uciok$|readyok$|info |bestmove )", ln), f"Non-UCI stdout line: {ln!r}"
    assert not ln.endswith(" pv"), f"Malformed trailing pv on stdout: {ln!r}"


def verify_spkm_parity(bin_path: str, m: dict[str, object]) -> None:
    # Support running from scratch directory as well as repo cpp/
    here = os.path.dirname(os.path.abspath(__file__))
    cand_roots = [
        os.path.dirname(here),
        os.getcwd(),
        "/home/claude/Workspace/projects/spike-chess",
    ]
    for root in cand_roots:
        td = os.path.join(root, "train")
        if os.path.isdir(td) and td not in sys.path:
            sys.path.insert(0, td)
            break
    import verify_nnue  # type: ignore

    pw = bool(m["pw"])
    kb = int(m["kb"])
    H = int(m["H"])
    qa = int(m["qa"])
    qb = int(m["qb"])
    sft = int(m["sft"])
    sout = int(m["sout"])
    sc = int(m["sc"])
    ob_arr: list[int] = m["ob"]  # type: ignore[assignment]
    fw = (m["ft_syms"].reshape(-1) * sft).tolist()  # type: ignore[union-attr]
    fb = (m["fb_syms"] * sft).tolist()  # type: ignore[union-attr]
    ow = (m["ow_syms"] * sout).tolist()  # type: ignore[union-attr]

    def kbuk(k: int, s: int) -> int:
        if kb <= 1:
            return 0
        rk = (k ^ 56) if s else k
        r, f = rk >> 3, rk & 7
        if kb == 2:
            return 1 if r >= 2 else 0
        if f >= 4:
            f = 7 - f
        return (1 if f >= 2 else 0) if r < 2 else (2 if r < 4 else 3)

    def eval_fen(fen: str) -> int:
        parts = fen.split()
        side = 0 if parts[1] == "w" else 1
        pcs, ksq, r, f = [], [0, 0], 7, 0
        pmap = {"p": 0, "n": 1, "b": 2, "r": 3, "q": 4, "k": 5}
        for ch in parts[0]:
            if ch == "/":
                r -= 1
                f = 0
            elif ch.isdigit():
                f += int(ch)
            else:
                c, p, sq = (0 if ch.isupper() else 1), pmap[ch.lower()], r * 8 + f
                pcs.append((c, p, sq))
                if p == 5:
                    ksq[c] = sq
                f += 1
        acc = [list(fb), list(fb)]
        for s in (0, 1):
            k = ksq[s]
            bk = kbuk(k, s)
            mir = 7 if (k & 7) >= 4 else 0
            for c, p, sq in pcs:
                rsq = (sq if s == 0 else (sq ^ 56)) ^ mir
                idx = (bk * 768 + (0 if c == s else 1) * 384 + p * 64 + rsq) * H
                a = acc[s]
                for i in range(H):
                    a[i] += fw[idx + i]
        u = [max(0, min(qa, v)) for v in acc[side]]
        t = [max(0, min(qa, v)) for v in acc[side ^ 1]]
        ob = max(0, min(7, (len(pcs) - 2) // 4))
        if pw:
            hf = H // 2
            base = ob * H
            s_val = sum(u[i] * u[hf + i] * ow[base + i] + t[i] * t[hf + i] * ow[base + hf + i] for i in range(hf))
        else:
            base = ob * (2 * H)
            s_val = sum(u[i] * u[i] * ow[base + i] + t[i] * t[i] * ow[base + H + i] for i in range(H))
        return _cdiv((_cdiv(s_val, qa) + ob_arr[ob]) * sc, qa * qb)

    cmds = ["uci", "isready"]
    for _, fen in verify_nnue.TEST_FENS:
        cmds.append(f"position fen {fen}")
        cmds.append("eval")
    cmds.append("quit")
    res = subprocess.run([bin_path], input="\n".join(cmds) + "\n", capture_output=True, text=True, check=True)
    for ln in res.stdout.splitlines():
        s = ln.strip()
        if s:
            _assert_uci_line(s)
    evals = [int(mx.group(1)) for mx in re.finditer(r"static eval:\s*(-?\d+)\s*cp", res.stderr)]
    assert len(evals) == len(verify_nnue.TEST_FENS), f"Got {len(evals)} evals on stderr, expected {len(verify_nnue.TEST_FENS)}"
    for (name, fen), got in zip(verify_nnue.TEST_FENS, evals):
        exp = eval_fen(fen)
        assert got == exp, f"NNUE parity FAIL on {name}: got={got} exp={exp}"
    print(f"  [PASS] NNUE parity: {len(evals)}/{len(verify_nnue.TEST_FENS)} FENs 0 cp exact (stderr-only)!")


def verify_binary(bin_path: str, spkm_model: dict[str, object] | None = None) -> None:
    p = subprocess.Popen(
        [bin_path],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        bufsize=1,
    )
    assert p.stdin and p.stdout and p.stderr

    def send(cmd: str) -> None:
        p.stdin.write(cmd + "\n")
        p.stdin.flush()

    def read_until(pred, timeout: float = 5.0) -> list[str]:
        t0 = time.monotonic()
        out = []
        while time.monotonic() - t0 < timeout:
            ln = p.stdout.readline().strip()
            if ln:
                _assert_uci_line(ln)
            out.append(ln)
            if pred(ln):
                return out
        raise TimeoutError(f"Timeout; tail={out[-5:]}")

    send("uci")
    uci = read_until(lambda s: s == "uciok")
    assert any("id name Spike" in ln for ln in uci), uci
    send("isready")
    read_until(lambda s: s == "readyok")
    send("ucinewgame")
    send("position fen r1bqkb1r/1ppp1ppp/p1n2n2/4p3/B3P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 2 5 moves e1g1 f8e7")
    t0 = time.monotonic()
    send("go wtime 9500 btime 9800 winc 100 binc 100")
    lines = read_until(lambda s: s.startswith("bestmove "))
    dt = (time.monotonic() - t0) * 1000
    print(f"  [PASS] 10+0.1 Ruy Lopez: {dt:.1f}ms -> {lines[-1]} | {lines[-2] if len(lines) > 1 else ''}")

    t0 = time.monotonic()
    send("go wtime 500 btime 500 winc 100 binc 100")
    lines = read_until(lambda s: s.startswith("bestmove "))
    dt5 = (time.monotonic() - t0) * 1000
    assert dt5 < 220, f"500ms checker slow: {dt5:.1f}ms"
    print(f"  [PASS] 500ms checker: {dt5:.1f}ms -> {lines[-1]}")

    t0 = time.monotonic()
    send("go wtime 50 btime 50 winc 0 binc 0")
    lines = read_until(lambda s: s.startswith("bestmove "))
    dt0 = (time.monotonic() - t0) * 1000
    assert dt0 < 45, f"50ms panic clock slow: {dt0:.1f}ms"
    print(f"  [PASS] 50ms panic clock: {dt0:.1f}ms -> {lines[-1]}")

    send("position fen 6k1/8/8/8/8/8/6pP/4r2K w - - 0 1")
    t0 = time.monotonic()
    send("go wtime 9500 btime 9500 winc 100 binc 100")
    lines = read_until(lambda s: s.startswith("bestmove "))
    dt1 = (time.monotonic() - t0) * 1000
    assert dt1 < 25 and lines[-1] == "bestmove h1g2", f"1-legal-move slow or wrong: {dt1:.1f}ms {lines[-1]}"
    print(f"  [PASS] 1-legal-move instant: {dt1:.2f}ms -> {lines[-1]}")

    send("position startpos")
    send("go infinite")  # there is no pondering or analysis mode: answered after a tenth of a second
    lines = read_until(lambda s: s.startswith("bestmove "))
    print(f"  [PASS] go infinite: {lines[-1]}")

    send("position startpos")
    send("go")
    lines = read_until(lambda s: s.startswith("bestmove "))
    assert lines[-1] != "bestmove 0000", lines[-1]
    print(f"  [PASS] bare go: {lines[-1]}")

    send("quit")
    p.wait(timeout=3)
    if spkm_model is not None and spkm_model.get("extra"):
        print("  [SKIP] evaluation parity of this net type needs positions: python3 train/test_parity.py ENGINE net.npz positions.spkd")
    elif spkm_model is not None:
        verify_spkm_parity(bin_path, spkm_model)


def main() -> int:
    ap = argparse.ArgumentParser(description="Pack Spike-64K single-file <=64KB C++20 submission")
    ap.add_argument("--src", default="cpp/spike_64k.cpp")
    ap.add_argument("--spkm", default="", help="Micro-NNUE .spkm weight file (encoded with Codec 4f Direct Base94 rANS)")
    ap.add_argument("--npz", default="", help="Integer weights from train/fast_train.py --npz (dense features / MLP head)")
    ap.add_argument("--b91", default="", help="Optional weights file (.spkm auto-detected, or pre-encoded Base94 string)")
    ap.add_argument("--arch", choices=["auto", "screlu", "pairwise", "both"], default="auto")
    ap.add_argument("--kb", choices=["auto", "1", "multi"], default="auto")
    ap.add_argument("--ob", default="net", help="output bucket biases: net or 8 comma-separated integers")
    ap.add_argument("--keep-fallback", action="store_true")
    ap.add_argument("--no-minify", action="store_true")
    ap.add_argument("--out", default="cpp/spike_submit.cpp")
    ap.add_argument("--max-bytes", type=int, default=65536, help="Hard byte limit (default 65536)")
    ap.add_argument("--wrap-nd", type=int, default=400, help="Wrap ND raw string lines at this column width")
    ap.add_argument("--max-line", type=int, default=400, help="Wrap packed C++ code lines at this column width")
    ap.add_argument("--codec", choices=["4f"], default="4f", help="Codec 4f = 6-ctx Base94 rANS + unreachable skip + ow diff")
    ap.add_argument("--codebook", type=int, default=0, help="Project quantized symbols onto a shared scalar codebook")
    ap.add_argument("--fixed-decoder", action="store_true", help="Use the shipped kb1/H64/screlu-only decoder")
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args()

    src = open(args.src, "r", encoding="utf-8").read()
    src = re.sub(r"/\*@.*?\*/", "", src)  # drop /*@name lo hi*/ tuning annotations
    weights_path = args.npz or args.spkm or args.b91
    spkm_model: dict[str, object] | None = None
    payload = ""
    wcol = max(40, args.wrap_nd)
    if weights_path:
        if weights_path.endswith(".spkm") or args.spkm or args.npz:
            spkm_model = load_npz(weights_path) if args.npz else load_spkm(weights_path)
            if args.codebook:
                spkm_model, codebook = apply_scalar_codebook(spkm_model, args.codebook)
                print(f"USING SCALAR CODEBOOK k={len(codebook)} values={codebook.tolist()}")
            payload = encode_net(spkm_model) if spkm_model.get("extra") else encode_spkm_codec4f(spkm_model, wrap_col=wcol)
            if spkm_model.get("extra"):
                assert src.count("u64 nst0=0;") == 1
                src = src.replace("u64 nst0=0;", f"u64 nst0={spkm_model['state']}ull;")
        else:
            payload = open(weights_path, "r", encoding="utf-8").read().strip()

    arch = args.arch
    if arch == "auto":
        arch = ("pairwise" if spkm_model["pw"] else "screlu") if spkm_model else "screlu"
    kb_mode = args.kb
    if kb_mode == "auto":
        kb_mode = ("1" if int(spkm_model["kb"]) == 1 else "multi") if spkm_model else "multi"

    extra_consts: dict[str, str] | None = None
    nsout_c = 1
    nsa_c = 7
    if spkm_model is not None:
        pw_c = 1 if spkm_model["pw"] else 0
        kb_c = int(spkm_model["kb"])
        h_c = int(spkm_model["H"])
        qa_c = int(spkm_model["qa"])
        qb_c = int(spkm_model["qb"])
        sft_c = int(spkm_model["sft"])
        nsout_c = int(spkm_model["sout"])
        sc_c = int(spkm_model["sc"])
        ob_c: list[int] = list(spkm_model["ob"])  # type: ignore[arg-type]
        if args.ob != "net":
            ob_c = [int(v) for v in args.ob.split(",")]
            assert len(ob_c) == 8, "--ob needs 8 comma-separated integers"
            spkm_model["ob"] = ob_c
        print(f"USING OUTPUT BIAS ob={ob_c} ({args.ob})")
        if ((qa_c & (qa_c - 1)) | (qb_c & (qb_c - 1))) == 0:
            nsa_c = (qa_c & -qa_c).bit_length() - 1
            nsab_c = nsa_c + (qb_c & -qb_c).bit_length() - 1
        else:
            nsa_c, nsab_c = 0, 0
        oi_c = h_c if pw_c else 2 * h_c
        extra_consts = {
            "NKB": str(kb_c), "NH": str(h_c), "NQA": str(qa_c), "NQB": str(qb_c),
            "NSC": str(sc_c), "NSA": str(nsa_c), "NSAB": str(nsab_c),
            "NPW": str(pw_c), "NOI": str(oi_c), "NSFT": str(sft_c), "NSOUT": str(nsout_c),
        }
        ob_init = ",".join(str(v) for v in ob_c)
        net_const = (
            f"constexpr int NKB={kb_c},NH={h_c},NQA={qa_c},NQB={qb_c},"
            f"NSC={sc_c},NSA={nsa_c},NSAB={nsab_c},NPW={pw_c},NSFT={sft_c},NSOUT={nsout_c};\n"
            + (f"constexpr int NMH={len(spkm_model['extra']['lb'])},NL2={len(spkm_model['extra']['b2'])};\nint nob[8];\n" if "l1" in spkm_model.get("extra", {})
               else f"constexpr int nob[8]={{{ob_init}}};\n")
        )
        src = re.sub(
            r"//\s*@NET_CONST_START.*?//\s*@NET_CONST_END\r?\n?",
            net_const,
            src,
            flags=re.DOTALL,
        )

    if not args.keep_fallback and payload:
        src = strip_block(src, "FB")
        src = strip_block(src, "FB_CALL")
        # Eliminate `non` runtime guards when embedded weights are unconditionally loaded
        src = re.sub(r"bool non=0;\r?\n?", "", src)
        src = src.replace("if(non)upd(b);", "upd(b);")
        src = src.replace("RT non=1;", "RT 1;")
    ex_keys = spkm_model.get("extra", {}) if spkm_model is not None else {}
    src = re.sub(r"(// @(?:PLAIN|MLP)_START\n)#ifn?def PLAIN\n", r"\1", src)  # these only serve the bare template
    src = re.sub(r"#endif\n(// @(?:PLAIN|MLP)_END)", r"\1", src)
    if "l1" not in ex_keys:
        src = strip_block(src, "MLP")
    else:
        src = strip_block(src, "PLAIN")
    if kb_mode == "1":
        src = strip_block(src, "KB_MULTI")
    if arch == "screlu":
        src = strip_block(src, "PW")
        src = strip_block(src, "PW_CALL")
    elif arch == "pairwise":
        src = strip_block(src, "SCRELU")
        src = strip_block(src, "SCRELU_CALL")
        src = re.sub(r"if\(NPW\)\{", "{", src)
        src = re.sub(r"\}else\s*(?://[^\n]*\n\s*)*\{\s*\}", "}", src)
    if spkm_model is not None:
        if nsa_c > 0:
            src = strip_block(src, "NSA_DIV")
            src = re.sub(
                r"//\s*@NSA_SHIFT_START\r?\n\s*if\(NSA\)\{(.*?)\}\r?\n\s*//\s*@NSA_SHIFT_END",
                r"\1",
                src,
                flags=re.DOTALL,
            )
        else:
            src = strip_block(src, "NSA_SHIFT")

    if args.fixed_decoder:
        if (
            spkm_model is None
            or int(spkm_model["kb"]) != 1
            or int(spkm_model["H"]) != 64
            or bool(spkm_model["pw"])
        ):
            raise ValueError("--fixed-decoder requires kb=1, H=64, screlu SPKM model")
        src = specialize_fixed_decoder(src)
    compacted = compact_cpp(src)
    guard_names: set[str] | None = None
    if not args.no_minify:
        compacted, guard_names = minify_cpp(compacted, extra_consts, kb_mode=kb_mode, nsout=nsout_c)
    compacted = join_code_lines(compacted, max_line=max(80, args.max_line), guard_tokens=guard_names)
    code_bytes = len(compacted.encode("utf-8"))
    if payload:
        wrapped_payload = payload
        delim = _pick_raw_delim(wrapped_payload)
        m_nd = re.search(r'([A-Za-z_][A-Za-z0-9_]*\s+[A-Za-z_][A-Za-z0-9_]*\*ND=)R"~\([^)]*\)~";', compacted)
        assert m_nd is not None, "ND placeholder missing after compaction"
        nd_prefix = m_nd.group(1)
        # Keep ND opening and closing cleanly within line budget
        compacted = (
            compacted[: m_nd.start()]
            + f'{nd_prefix}R"{delim}({wrapped_payload}){delim}";'
            + compacted[m_nd.end() :]
        )

    payload_bytes = len(payload.encode("utf-8"))
    total_bytes = len(compacted.encode("utf-8"))
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        f.write(compacted)

    max_line = max(len(ln) for ln in compacted.splitlines())
    print(
        f"Packed {args.out}: code={code_bytes:,}B + weights={payload_bytes:,}B (+wrap={total_bytes - code_bytes - payload_bytes:,}B) = {total_bytes:,}B "
        f"(max_line={max_line}B, arch={arch}, kb={kb_mode}, limit={args.max_bytes:,}B, headroom={args.max_bytes - total_bytes:+,}B)"
    )
    if total_bytes > args.max_bytes:
        print(f"ERROR: Exceeds byte limit by {total_bytes - args.max_bytes} bytes!", file=sys.stderr)
        return 1

    if args.verify:
        bin_path = os.path.abspath(args.out + ".bin")
        try:
            subprocess.run(
                ["g++", "-std=c++20", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror", args.out, "-o", bin_path],
                check=True,
            )
            print("  [PASS] g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror clean!")
            verify_binary(bin_path, spkm_model)
            # Verify clang++ strict compile if available
            if subprocess.run(["which", "clang++"], capture_output=True).returncode == 0:
                subprocess.run(
                    ["clang++", "-std=c++20", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror", args.out, "-o", bin_path],
                    check=True,
                )
                print("  [PASS] clang++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror clean!")
            # Also verify plain exact tournament command `g++ -std=c++20 -O2` compiles cleanly!
            for std in (["-std=c++20"], []):  # without a flag g++ defaults to C++17
                subprocess.run(["g++", *std, "-O2", args.out, "-o", bin_path], check=True)
            print("[PASS] Tournament compiles `g++ -std=c++20 -O2` and `g++ -O2` succeeded cleanly!")
        finally:
            if os.path.exists(bin_path):
                os.remove(bin_path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
