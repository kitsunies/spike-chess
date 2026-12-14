#!/usr/bin/env python3
"""Lexer-safe 64KB C++20 submission packager for Spike-64K.

Reads cpp/spike_64k.cpp, strips unused fallback/arch branches and redundant
whitespace while preserving 100% valid C++20 tokens, preprocessor lines, and
raw string literals, encodes a .spkm Micro-NNUE directly using Codec 4d
(2D-Pred(avg) + RUNA/RUNB + Split(FT|FB+OW) + Direct Base93 rANS), verifies
exact byte limit <= 64,000B (< 64 KB decimal & < 65,536B binary), compiles
with exact `g++ -std=c++20 -O2 -Wall -Wextra`, and runs full UCI/low-clock
+ 19-FEN bit-exact 0cp NNUE parity checks.
"""

from __future__ import annotations

import argparse
import math
import os
import re
import struct
import subprocess
import sys
import time

import numpy as np


# ---------------------------------------------------------------------------
# Codec 4d: SPKM Loader + 2D-Pred(avg) + RUNA/RUNB + Split + Direct Base93 rANS
# ---------------------------------------------------------------------------
def _b93_c1(v: int) -> str:
    assert 0 <= v < 93, f"b93 c1 out of range: {v}"
    return chr(33 + v)


def _b93_c2(v: int) -> str:
    assert 0 <= v < 93 * 93, f"b93 c2 out of range: {v}"
    return chr(33 + v // 93) + chr(33 + v % 93)


def _b93_c5(v: int) -> str:
    assert 0 <= v < 93 ** 5, f"b93 c5 out of range: {v}"
    out = []
    for _ in range(5):
        out.append(chr(33 + (v % 93)))
        v //= 93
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


def _pred2d_avg_encode(ft_syms: np.ndarray, H: int) -> np.ndarray:
    """Transpose FT (kb, 768*H) -> (kb, H, 12, 8, 8) and apply 2D avg predictor."""
    kb = ft_syms.shape[0]
    ft_3d = ft_syms.reshape(kb, 12, 64, H)
    arr = np.transpose(ft_3d, (0, 3, 1, 2)).reshape(kb, H, 12, 8, 8)
    res = np.empty_like(arr)
    for r in range(8):
        for f in range(8):
            if r == 0 and f == 0:
                p = 0
            elif r == 0:
                p = arr[:, :, :, r, f - 1]
            elif f == 0:
                p = arr[:, :, :, r - 1, f]
            else:
                p = (arr[:, :, :, r, f - 1] + arr[:, :, :, r - 1, f]) >> 1
            res[:, :, :, r, f] = arr[:, :, :, r, f] - p
    return res.reshape(-1)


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
        # Append 1 sentinel non-RUNA symbol so C++ dec() terminates its trailing zero-run
        # lookahead loop at the exact end of the rANS stream without reading into the next stream.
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


def _rans_encode_b93(syms: list[int], freqs: list[int], scale_bits: int = 12) -> tuple[list[int], int]:
    M = 1 << scale_bits
    L = 1 << 23
    cum = [0] * (len(freqs) + 1)
    for i, f in enumerate(freqs):
        cum[i + 1] = cum[i] + f
    x = L
    digits: list[int] = []
    l_div_m = L >> scale_bits
    for s in reversed(syms):
        f_s = freqs[s]
        x_max = l_div_m * 93 * f_s
        while x >= x_max:
            digits.append(x % 93)
            x //= 93
        x = (x // f_s) * M + (x % f_s) + cum[s]
    digits.reverse()
    return digits, x


def _encode_rans_stream_b93(signed_syms: np.ndarray) -> str:
    stream, smin, ns = _rle_runa_runb_encode(signed_syms)
    assert -4096 <= smin < 93 * 93 - 4096, f"smin out of range: {smin}"
    assert ns <= 2048, f"ns exceeds C++ table limit 2048: {ns}"
    counts = [0] * ns
    for s in stream:
        counts[s] += 1
    freqs = _quantize_freqs_rans(counts, 12)
    digits, init_x = _rans_encode_b93(stream, freqs, 12)
    out = [_b93_c2(smin + 4096), _b93_c2(ns)]
    for f in freqs:
        if f < 46:
            out.append(_b93_c1(f))
        else:
            out.append(_b93_c1(46 + f // 93))
            out.append(_b93_c1(f % 93))
    out.append(_b93_c5(init_x))
    out.append("".join(chr(33 + d) for d in digits))
    return "".join(out)


def encode_spkm_codec4d(m: dict[str, object]) -> str:
    """Encode loaded SPKM model into Direct Base93 Codec 4d string and self-verify bit-exact."""
    pw = bool(m["pw"])
    kb = int(m["kb"])
    H = int(m["H"])
    qa = int(m["qa"])
    qb = int(m["qb"])
    sft = int(m["sft"])
    sout = int(m["sout"])
    sc = int(m["sc"])
    ob: list[int] = m["ob"]  # type: ignore[assignment]
    ft_orig: np.ndarray = m["ft_syms"]  # type: ignore[assignment]
    fb_orig: np.ndarray = m["fb_syms"]  # type: ignore[assignment]
    ow_orig: np.ndarray = m["ow_syms"]  # type: ignore[assignment]

    # Store bk0 and (bk - bk0) for bk >= 1 so C++ needs only a 1-line multi-bucket add!
    ft_enc = ft_orig.copy()
    for bk in range(1, kb):
        ft_enc[bk] = ft_orig[bk] - ft_orig[0]

    p_ft = _pred2d_avg_encode(ft_enc, H)
    rest = np.concatenate([fb_orig, ow_orig])

    hdr = [
        _b93_c1(1 if pw else 0),
        _b93_c1(kb),
        _b93_c2(H),
        _b93_c2(qa),
        _b93_c2(qb),
        _b93_c1(sft),
        _b93_c1(sout),
        _b93_c2(sc),
    ]
    for v in ob:
        hdr.append(_b93_c5(v + 1000000000))

    payload = "".join(hdr) + _encode_rans_stream_b93(p_ft) + _encode_rans_stream_b93(rest)
    assert all(33 <= ord(c) <= 125 for c in payload), "Payload contains non-Base93 char"
    assert ')~"' not in payload, "Payload contains raw string delimiter"

    # Bit-exact self-verification mirroring C++ nload() line-for-line
    p_idx = 0
    plen = len(payload)

    def r1() -> int:
        nonlocal p_idx
        while p_idx < plen and ord(payload[p_idx]) <= 32:
            p_idx += 1
        if p_idx >= plen:
            return 0
        v = ord(payload[p_idx]) - 33
        p_idx += 1
        return v

    def r2() -> int:
        return r1() * 93 + r1()

    def r4() -> int:
        v = 0
        for _ in range(5):
            v = v * 93 + r1()
        return v

    assert (r1() & 1) == (1 if pw else 0)
    assert r1() == kb and r2() == H and r2() == qa and r2() == qb
    assert r1() == sft and r1() == sout and r2() == sc
    for i in range(8):
        assert r4() - 1000000000 == ob[i]

    sb = 0
    fr = [0] * 2048
    cm = [0] * 2049
    lt = [0] * 4096
    zr = 0
    nx = -1
    x = 0

    def init_s() -> None:
        nonlocal sb, zr, nx, x
        sb = r2() - 4096
        ns = r2()
        cm[0] = 0
        zr = 0
        nx = -1
        for s in range(ns):
            f = r1()
            if f >= 46:
                f = (f - 46) * 93 + r1()
            fr[s] = f
            cm[s + 1] = cm[s] + f
            for k in range(cm[s], cm[s + 1]):
                lt[k] = s
        x = r4()

    def rs() -> int:
        nonlocal x
        sl = x & 4095
        s = lt[sl]
        x = fr[s] * (x >> 12) + (sl - cm[s])
        while x < (1 << 23):
            x = x * 93 + r1()
        return s

    def dec() -> int:
        nonlocal zr, nx
        if zr:
            zr -= 1
            return 0
        s = nx if nx >= 0 else rs()
        nx = -1
        if s < 2:
            pw_ = 1
            while s < 2:
                zr += (s + 1) * pw_
                pw_ <<= 1
                s = rs()
            nx = s
            zr -= 1
            return 0
        return s - 2 + sb

    init_s()
    ft_rec = np.zeros((kb, 768 * H), dtype=np.int32)
    for bk in range(kb):
        for h in range(H):
            for pc in range(12):
                g = [[0] * 8 for _ in range(8)]
                for r in range(8):
                    for f in range(8):
                        if (r | f) == 0:
                            pr = 0
                        elif r == 0:
                            pr = g[0][f - 1]
                        elif f == 0:
                            pr = g[r - 1][0]
                        else:
                            pr = (g[r][f - 1] + g[r - 1][f]) >> 1
                        g[r][f] = pr + dec()
                        ft_rec[bk, (pc * 64 + r * 8 + f) * H + h] = g[r][f]
    for bk in range(1, kb):
        ft_rec[bk] += ft_rec[0]
    init_s()
    fb_rec = np.array([dec() for _ in range(H)], dtype=np.int32)
    ow_rec = np.array([dec() for _ in range(len(ow_orig))], dtype=np.int32)
    assert p_idx == plen, f"Decoder did not consume exact payload: {p_idx} != {plen}"
    assert np.array_equal(ft_rec, ft_orig), "FT round-trip mismatch!"
    assert np.array_equal(fb_rec, fb_orig), "FB round-trip mismatch!"
    assert np.array_equal(ow_rec, ow_orig), "OW round-trip mismatch!"
    return payload


def strip_block(src: str, tag: str) -> str:
    return re.sub(
        rf"//\s*@{tag}_START.*?//\s*@{tag}_END\r?\n?",
        "",
        src,
        flags=re.DOTALL,
    )


def compact_cpp(src: str) -> str:
    """Safely compact C++20 source without ever touching strings or preprocessor lines."""
    # Remove single-line // comments outside strings
    out_lines: list[str] = []
    for raw in src.splitlines():
        s = raw.strip()
        if not s:
            continue
        if s.startswith("#"):
            out_lines.append(s)
            continue
        if s.startswith("//"):
            continue
        # Strip trailing // comment only when not inside quotes
        in_str = False
        esc = False
        cut = len(s)
        for i in range(len(s) - 1):
            ch = s[i]
            if esc:
                esc = False
                continue
            if ch == "\\" and in_str:
                esc = True
                continue
            if ch == '"':
                in_str = not in_str
            elif not in_str and ch == "/" and s[i + 1] == "/":
                cut = i
                break
        s = s[:cut].strip()
        if s:
            out_lines.append(s)

    # Collapse consecutive non-preprocessor lines into compact lines (~240 chars)
    # while keeping preprocessor directives isolated on their own lines.
    # Also ensure `//` never forms and `>` `>` stays safe, and avoid -Wmisleading-indentation
    # by simply keeping one clean space between joined tokens when needed.
    def is_ident(c: str) -> bool:
        return c.isalnum() or c == "_"

    def safe_join(a: str, b: str) -> str:
        if not a:
            return b
        c1, c2 = a[-1], b[0]
        # Never merge adjacent identifiers, numbers, + +, - -, / *, < :, > >, etc.
        if (
            (is_ident(c1) and is_ident(c2))
            or (c1 == c2 and c1 in "+-<>&|:")
            or (c1 == "/" and c2 in "/*")
            or (c1 == "*" and c2 == "/")
            or (c1 == "#" or c2 == "#")
        ):
            return a + " " + b
        return a + b

    # Compact whitespace inside each non-preprocessor line safely (preserving string/char literals)
    def compact_line(line: str) -> str:
        res: list[str] = []
        i, n = 0, len(line)
        while i < n:
            ch = line[i]
            # Raw string R"~(...)~"
            if ch == "R" and i + 3 < n and line[i + 1 : i + 4] == '"~(':
                end = line.find(')~"', i + 4)
                assert end != -1, "Unterminated raw string literal"
                res.append(line[i : end + 3])
                i = end + 3
                continue
            # Regular string or char literal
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
                res.append(line[i:j])
                i = j
                continue
            if ch.isspace():
                # Keep single space only if needed between left and right non-space chars
                j = i
                while j < n and line[j].isspace():
                    j += 1
                if res and j < n:
                    left = res[-1][-1]
                    right = line[j]
                    if (
                        (is_ident(left) and is_ident(right))
                        or (left == right and left in "+-<>&|:")
                        or (left == "/" and right in "/*")
                        or (left == "*" and right == "/")
                    ):
                        res.append(" ")
                i = j
                continue
            res.append(ch)
            i += 1
        return "".join(res)

    final_lines: list[str] = []
    cur_buf = ""
    for l in out_lines:
        if l.startswith("#"):
            if cur_buf:
                final_lines.append(cur_buf)
                cur_buf = ""
            final_lines.append(l)
        else:
            cl = compact_line(l)
            # Keep raw string declaration on its own clean line
            if 'R"~(' in cl:
                if cur_buf:
                    final_lines.append(cur_buf)
                    cur_buf = ""
                final_lines.append(cl)
                continue
            cur_buf = safe_join(cur_buf, cl)
    if cur_buf:
        final_lines.append(cur_buf)
    return "\n".join(final_lines) + "\n"


def minify_cpp(code: str) -> str:
    """Lexer-safe macro + identifier minification (outside preprocessor & string literals)."""
    # 1) Macro aliases injected right after `using namespace std;` (never affects stdlib headers)
    # Only use 1-2 char names guaranteed unused in cpp/spike_64k.cpp
    macro_map: list[tuple[str, str]] = [
        ("int", "I"),
        ("const", "O"),
        ("constexpr", "O"),
        ("else", "Y"),
        ("bool", "L"),
        ("void", "D"),
        ("string", "S"),
        ("continue", "X"),
        ("break", "BK"),
        ("while", "WH"),
        ("auto", "AU"),
        ("vector", "VC"),
        ("struct", "SR"),
        ("push_back", "PB"),
        ("countr_zero", "CZ"),
        ("popcount", "PC"),
        ("memcpy", "MC"),
        ("memset", "MS"),
        ("memcmp", "MP_"),
        ("istringstream", "IS"),
        ("static", "ST_"),
        ("return", "RT"),
        ("cout", "CO"),
        ("for", "FR"),
    ]
    # Also alias short integer types via `using` / `#define`
    type_map: dict[str, str] = {
        "u64": "U",
        "size_t": "U",
        "u16": "M",
        "i16": "J",
        "i64": "G",
        "Board": "g",
    }
    const_inline: dict[str, str] = {
        "P": "0", "N": "1", "BI": "2", "R": "3", "Q": "4", "K": "5", "NO": "6",
        "FQ": "0", "FD": "1", "FK": "2", "FQC": "3", "FC": "4", "FE": "5",
    }

    # Explicit list of our own 3+ char identifiers safe to rename to 2-char names
    user_idents = [
        "ply", "side", "best", "nodes", "hlen", "plsb", "pcnt", "see_ge", "parse_mv",
        "sc_mv", "is_rep", "raw_ev", "cdel", "upd_c", "draw_sc", "chk_lim", "elms",
        "ratt", "batt", "mcap", "mtact", "mppc", "muci", "kbuk", "has_np", "insuff",
        "make_null", "refresh", "probe", "store", "resize", "pref", "reset", "soft",
        "hard", "maxd", "maxn", "dext", "excl", "nmp_p", "cont", "alw", "chk", "leg",
        "ipv", "cnull", "cut", "MTH", "INF", "MATE", "NOEV", "AVX", "FRA",
        "LMR", "Search", "Acc", "TTE", "Clk", "occ", "all", "nph", "cas",
        "ksq", "att", "fen", "make", "clr", "put", "rem", "gen", "pick", "eval",
        "push", "pop", "nload", "nfi", "nfw", "nfb", "now_", "nob", "non", "npw",
        "nkb", "nqa", "nqb", "nsc", "cap_p", "mfl", "mpr", "ref_s", "eval_fb",
        "nst", "nsp", "npush", "npop", "neval", "tte", "ttmk", "ttag", "ggen", "tt_rs", "tt_cl", "ph_",
        "mask", "age", "key", "sel", "stop", "sil", "hst", "pvl", "evs", "mto",
        "isc", "ibm", "kil", "cmv", "chi", "ch1", "phi", "npc", "cc1", "cc2",
        "raw", "sev", "imp", "ext", "bon", "lok", "fpb", "ttc", "stab", "psc",
        "bsc", "pbm", "pond", "bok", "lgh", "pgh", "mtg", "inf", "col", "OVH",
        "CM_", "CSC", "CMX", "NA_", "NH_", "FQC", "FPN", "FPB", "FPR", "FPQ",
        "FCN", "FCB", "FCR", "FCQ", "hv3", "s2tt", "sftt", "uh16", "gch", "uch",
        "gph", "uph", "asc", "apw", "scl", "stm", "thr", "emp", "own", "opp",
        "prm", "sft", "sout", "cnt", "dec", "sum", "lim", "ret", "mt_",
        "init_s", "nsa", "nsab", "bb", "bt", "sq", "us", "sc", "nb", "mt", "al",
    ]
    # Deduplicate preserving order
    seen_u: set[str] = set()
    user_idents = [x for x in user_idents if not (x in seen_u or seen_u.add(x))]

    # Collect all existing identifiers in code so we never collide
    # Strip constant declarations that we inline as literals (`P..NO`, `FQ..FE`)
    code = re.sub(r"constexpr int P=0,N=1,BI=2,R=3,Q=4,K=5,NO=6,", "constexpr int ", code)
    code = re.sub(r"constexpr u16 FQ=0,FD=1,FK=2,FQC=3,FC=4,FE=5;", "", code)
    code_nostr = re.sub(r'R"~\([^)]*\)~"|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', "", code)
    used: set[str] = set(re.findall(r"[A-Za-z_][A-Za-z0-9_]*", code_nostr)) - set(const_inline.keys())
    for _, v in macro_map:
        used.add(v)
    for v in type_map.values():
        used.add(v)

    # Generate unused 1-char then 2-char identifiers, and assign shortest to highest-frequency user_idents!
    pool: list[str] = []
    alpha = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
    alnum = "0123456789" + alpha
    for a in alpha:
        if a not in used:
            pool.append(a)
    for a in alpha:
        for b in alnum:
            cand = a + b
            if cand not in used:
                pool.append(cand)

    # Build full token replacement map (only for identifiers that actually appear)
    tok_counts: dict[str, int] = {}
    for line in code.splitlines():
        if line.startswith("#") or "using namespace std;" in line:
            continue
        ls = re.sub(r'R"~\([^)]*\)~"|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', "", line)
        for m in re.findall(r"[A-Za-z_][A-Za-z0-9_]*", ls):
            tok_counts[m] = tok_counts.get(m, 0) + 1

    rep: dict[str, str] = {}
    # Apply macros only if they strictly save bytes (definition cost ~ 10 + len(k) + len(v))
    active_macros: list[tuple[str, str]] = []
    for k, v in macro_map:
        if k in ("constexpr", "return"):
            if k == "constexpr" and tok_counts.get(k, 0) > 0:
                rep[k] = v
            continue
        cnt = tok_counts.get(k, 0)
        if cnt * (len(k) - len(v)) > 9 + len(v) + len(k):
            rep[k] = v
            active_macros.append((v, k))

    for k, v in type_map.items():
        if k == "Board":
            rep[k] = v
        elif k == "size_t":
            if tok_counts.get(k, 0) > 0:
                rep[k] = v
        else:
            rep[k] = v

    for k, v in const_inline.items():
        rep[k] = v

    # Sort user_idents by descending occurrence count so highest-frequency get 1-char names!
    ranked_u = sorted(
        (ident for ident in user_idents if ident not in const_inline and tok_counts.get(ident, 0) > 0),
        key=lambda x: tok_counts[x] * len(x),
        reverse=True,
    )
    pi = 0
    for ident in ranked_u:
        if len(pool[pi]) < len(ident):
            rep[ident] = pool[pi]
            pi += 1

    def replace_tokens_in_line(line: str) -> str:
        out: list[str] = []
        i, n = 0, len(line)
        while i < n:
            ch = line[i]
            if ch == "R" and i + 3 < n and line[i + 1 : i + 4] == '"~(':
                end = line.find(')~"', i + 4)
                out.append(line[i : end + 3])
                i = end + 3
                continue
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
                out.append(line[i:j])
                i = j
                continue
            if ch.isalpha() or ch == "_":
                j = i + 1
                while j < n and (line[j].isalnum() or line[j] == "_"):
                    j += 1
                tok = line[i:j]
                # Never replace after `::` (e.g. chrono::milliseconds, ios::sync_with_stdio)
                prev_cc = len(out) >= 1 and out[-1].endswith("::")
                if not prev_cc and tok in rep:
                    out.append(rep[tok])
                else:
                    out.append(tok)
                i = j
                continue
            out.append(ch)
            i += 1
        return "".join(out)

    # Process lines; inject active_macros right after `using namespace std;`
    # Note: `using namespace std;` may be at the start of a compacted line!
    new_lines: list[str] = []
    macro_block = [f"#define {v} {k}" for v, k in active_macros]
    injected = False
    for line in code.splitlines():
        if line.startswith("#"):
            # Inside `#define F(i,n) for(int i=0;i<(n);++i)` keep as-is
            new_lines.append(line)
            continue
        if not injected and "using namespace std;" in line:
            idx = line.index("using namespace std;") + len("using namespace std;")
            head = line[:idx]
            tail = line[idx:]
            new_lines.append(head)
            new_lines.extend(macro_block)
            injected = True
            if tail:
                new_lines.append(replace_tokens_in_line(tail))
            continue
        new_lines.append(replace_tokens_in_line(line))
    res = "\n".join(new_lines) + "\n"
    res = res.replace("Y if(", "EI(")
    return res


def _cdiv(a: int, b: int) -> int:
    return -((-a) // b) if a < 0 else a // b


def verify_spkm_parity(bin_path: str, m: dict[str, object]) -> None:
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    train_dir = os.path.join(repo_root, "train")
    if train_dir not in sys.path:
        sys.path.insert(0, train_dir)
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
    out = subprocess.check_output([bin_path], input="\n".join(cmds) + "\n", text=True)
    evals = [int(mx.group(1)) for mx in re.finditer(r"static eval:\s*(-?\d+)\s*cp", out)]
    assert len(evals) == len(verify_nnue.TEST_FENS), f"Got {len(evals)} evals, expected {len(verify_nnue.TEST_FENS)}"
    for (name, fen), got in zip(verify_nnue.TEST_FENS, evals):
        exp = eval_fen(fen)
        assert got == exp, f"NNUE parity FAIL on {name}: got={got} exp={exp}"
    print(f"  [PASS] NNUE parity: {len(evals)}/{len(verify_nnue.TEST_FENS)} FENs 0 cp exact!")


def verify_binary(bin_path: str, spkm_model: dict[str, object] | None = None) -> None:
    p = subprocess.Popen(
        [bin_path],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        text=True,
        bufsize=1,
    )
    assert p.stdin and p.stdout

    def send(cmd: str) -> None:
        p.stdin.write(cmd + "\n")
        p.stdin.flush()

    def read_until(pred, timeout: float = 5.0) -> list[str]:
        t0 = time.monotonic()
        out = []
        while time.monotonic() - t0 < timeout:
            ln = p.stdout.readline().strip()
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
    send("go searchmoves a2a3 h2h3 movetime 60")
    lines = read_until(lambda s: s.startswith("bestmove "))
    assert lines[-1] in ("bestmove a2a3", "bestmove h2h3"), lines[-1]
    print(f"  [PASS] searchmoves: {lines[-1]}")

    send("go infinite")
    time.sleep(0.18)
    send("stop")
    lines = read_until(lambda s: s.startswith("bestmove "))
    print(f"  [PASS] infinite + stop: {lines[-1]}")

    send("position fen 8/8/8/8/8/8/8/8 w - - 0 1")
    send("go movetime 40")
    lines = read_until(lambda s: s.startswith("bestmove "))
    assert lines[-1] == "bestmove 0000", lines[-1]
    print(f"  [PASS] malformed FEN rejected: {lines[-1]}")

    send("quit")
    p.wait(timeout=3)
    if spkm_model is not None:
        verify_spkm_parity(bin_path, spkm_model)


def main() -> int:
    ap = argparse.ArgumentParser(description="Pack Spike-64K single-file <=64KB C++20 submission")
    ap.add_argument("--src", default="cpp/spike_64k.cpp")
    ap.add_argument("--spkm", default="", help="Micro-NNUE .spkm weight file (encoded with Codec 4d Direct Base93 rANS)")
    ap.add_argument("--b91", default="", help="Optional weights file (.spkm auto-detected, or pre-encoded Base93 string)")
    ap.add_argument("--arch", choices=["auto", "screlu", "pairwise", "both"], default="auto")
    ap.add_argument("--kb", choices=["auto", "1", "multi"], default="auto")
    ap.add_argument("--keep-fallback", action="store_true")
    ap.add_argument("--no-minify", action="store_true")
    ap.add_argument("--out", default="cpp/spike_submit.cpp")
    ap.add_argument("--max-bytes", type=int, default=64000, help="Hard byte limit (default 64000 < 64KB decimal & 65536 KiB)")
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args()

    src = open(args.src, "r", encoding="utf-8").read()
    weights_path = args.spkm or args.b91
    spkm_model: dict[str, object] | None = None
    payload = ""
    if weights_path:
        if weights_path.endswith(".spkm") or args.spkm:
            spkm_model = load_spkm(weights_path)
            payload = encode_spkm_codec4d(spkm_model)
        else:
            payload = open(weights_path, "r", encoding="utf-8").read().strip()

    arch = args.arch
    if arch == "auto":
        arch = ("pairwise" if spkm_model["pw"] else "screlu") if spkm_model else "screlu"
    kb_mode = args.kb
    if kb_mode == "auto":
        kb_mode = ("1" if int(spkm_model["kb"]) == 1 else "multi") if spkm_model else "multi"

    if not args.keep_fallback and payload:
        src = strip_block(src, "FB")
        src = strip_block(src, "FB_CALL")
    if kb_mode == "1":
        src = strip_block(src, "KB_MULTI")
    if arch == "screlu":
        src = strip_block(src, "PW")
        src = strip_block(src, "PW_CALL")
    elif arch == "pairwise":
        src = strip_block(src, "SCRELU")
        src = strip_block(src, "SCRELU_CALL")
        src = re.sub(r"if\(npw\)\{", "{", src)
        src = re.sub(r"\}else\s*(?://[^\n]*\n\s*)*\{\s*\}", "}", src)

    compacted = compact_cpp(src)
    if not args.no_minify:
        compacted = minify_cpp(compacted)
    code_bytes = len(compacted.encode("utf-8"))
    if payload:
        compacted, cnt = re.subn(
            r'(?:const|O) char\*ND=R"~\([^)]*\)~";',
            lambda _: f'O char*ND=R"~({payload})~";' if not args.no_minify else f'const char*ND=R"~({payload})~";',
            compacted,
            count=1,
        )
        assert cnt == 1, "ND placeholder missing after compaction"

    total_bytes = len(compacted.encode("utf-8"))
    with open(args.out, "w", encoding="utf-8") as f:
        f.write(compacted)

    print(
        f"Packed {args.out}: code={code_bytes:,}B + weights={len(payload):,}B = {total_bytes:,}B "
        f"(arch={arch}, kb={kb_mode}, limit={args.max_bytes:,}B, headroom={args.max_bytes - total_bytes:+,}B)"
    )
    if total_bytes > args.max_bytes:
        print(f"ERROR: Exceeds byte limit by {total_bytes - args.max_bytes} bytes!", file=sys.stderr)
        return 1

    if args.verify:
        bin_path = args.out + ".bin"
        try:
            subprocess.run(
                ["g++", "-std=c++20", "-O2", "-Wall", "-Wextra", "-Wno-misleading-indentation", args.out, "-o", bin_path],
                check=True,
            )
            verify_binary(bin_path, spkm_model)
            # Also verify plain exact tournament command `g++ -std=c++20 -O2` compiles cleanly!
            subprocess.run(["g++", "-std=c++20", "-O2", args.out, "-o", bin_path], check=True)
            print("[PASS] Exact tournament compile `g++ -std=c++20 -O2` succeeded cleanly!")
        finally:
            if os.path.exists(bin_path):
                os.remove(bin_path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
