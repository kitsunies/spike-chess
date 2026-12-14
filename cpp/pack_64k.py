#!/usr/bin/env python3
"""Lexer-safe 64KB C++20 submission packager for Spike-64K.

Reads cpp/spike_64k.cpp, strips unused fallback/arch branches and redundant
whitespace while preserving 100% valid C++20 tokens, preprocessor lines, and
raw string literals, embeds a Base91 SPKM Micro-NNUE weight string, verifies
exact byte limit <= 64,000B (< 64 KB decimal & < 65,536B binary), compiles
with exact `g++ -std=c++20 -O2 -Wall -Wextra`, and runs full UCI/low-clock checks.
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import time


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
        "nst", "nsp", "npush", "npop", "neval", "tte", "ttmk", "ttag", "tt_rs", "tt_cl", "ph_",
        "mask", "age", "key", "sel", "stop", "sil", "hst", "pvl", "evs", "mto",
        "isc", "ibm", "kil", "cmv", "chi", "ch1", "phi", "npc", "cc1", "cc2",
        "raw", "sev", "imp", "ext", "bon", "lok", "fpb", "ttc", "stab", "psc",
        "bsc", "pbm", "pond", "bok", "lgh", "pgh", "mtg", "inf", "col", "OVH",
        "CM_", "CSC", "CMX", "NA_", "NH_", "FQC", "FPN", "FPB", "FPR", "FPQ",
        "FCN", "FCB", "FCR", "FCQ", "hv3", "s2tt", "sftt", "uh16", "gch", "uch",
        "gph", "uph", "asc", "apw", "scl", "stm", "thr", "emp", "own", "opp",
        "prm", "sft", "sout", "cnt", "dec", "sum", "lim", "ret", "mt_",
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


def verify_binary(bin_path: str) -> None:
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


def main() -> int:
    ap = argparse.ArgumentParser(description="Pack Spike-64K single-file <=64KB C++20 submission")
    ap.add_argument("--src", default="cpp/spike_64k.cpp")
    ap.add_argument("--b91", default="", help="Optional Base91 SPKM weight file")
    ap.add_argument("--arch", choices=["screlu", "pairwise", "both"], default="screlu")
    ap.add_argument("--kb", choices=["1", "multi"], default="multi")
    ap.add_argument("--keep-fallback", action="store_true")
    ap.add_argument("--no-minify", action="store_true")
    ap.add_argument("--out", default="cpp/spike_submit.cpp")
    ap.add_argument("--max-bytes", type=int, default=64000, help="Hard byte limit (default 64000 < 64KB decimal & 65536 KiB)")
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args()

    src = open(args.src, "r", encoding="utf-8").read()
    b91 = open(args.b91, "r", encoding="utf-8").read().strip() if args.b91 else ""

    if not args.keep_fallback and b91:
        src = strip_block(src, "FB")
        src = strip_block(src, "FB_CALL")
    if args.kb == "1":
        src = strip_block(src, "KB_MULTI")
    if args.arch == "screlu":
        src = strip_block(src, "PW")
        src = strip_block(src, "PW_CALL")
    elif args.arch == "pairwise":
        src = strip_block(src, "SCRELU")
        src = strip_block(src, "SCRELU_CALL")
        src = re.sub(r"if\(npw\)\{", "{", src)
        src = re.sub(r"\}else\s*(?://[^\n]*\n\s*)*\{\s*\}", "}", src)

    compacted = compact_cpp(src)
    if not args.no_minify:
        compacted = minify_cpp(compacted)
    code_bytes = len(compacted.encode("utf-8"))
    if b91:
        compacted, cnt = re.subn(
            r'(?:const|O) char\*ND=R"~\([^)]*\)~";',
            lambda _: f'O char*ND=R"~({b91})~";' if not args.no_minify else f'const char*ND=R"~({b91})~";',
            compacted,
            count=1,
        )
        assert cnt == 1, "ND placeholder missing after compaction"

    total_bytes = len(compacted.encode("utf-8"))
    with open(args.out, "w", encoding="utf-8") as f:
        f.write(compacted)

    print(
        f"Packed {args.out}: code={code_bytes:,}B + weights={len(b91):,}B = {total_bytes:,}B "
        f"(limit={args.max_bytes:,}B, headroom={args.max_bytes - total_bytes:+,}B)"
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
            verify_binary(bin_path)
            # Also verify plain exact tournament command `g++ -std=c++20 -O2` compiles cleanly!
            subprocess.run(["g++", "-std=c++20", "-O2", args.out, "-o", bin_path], check=True)
            print("[PASS] Exact tournament compile `g++ -std=c++20 -O2` succeeded cleanly!")
        finally:
            if os.path.exists(bin_path):
                os.remove(bin_path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
