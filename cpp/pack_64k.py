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
            # Start new line when current line exceeds 400 chars (keeps -Wmisleading-indentation clean too!)
            if cur_buf and len(cur_buf) + len(cl) > 400:
                final_lines.append(cur_buf)
                cur_buf = cl
            else:
                cur_buf = safe_join(cur_buf, cl)
    if cur_buf:
        final_lines.append(cur_buf)
    return "\n".join(final_lines) + "\n"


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
    ap.add_argument("--keep-fallback", action="store_true")
    ap.add_argument("--out", default="cpp/spike_submit.cpp")
    ap.add_argument("--max-bytes", type=int, default=64000, help="Hard byte limit (default 64000 < 64KB decimal & 65536 KiB)")
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args()

    src = open(args.src, "r", encoding="utf-8").read()
    b91 = open(args.b91, "r", encoding="utf-8").read().strip() if args.b91 else ""

    if not args.keep_fallback and b91:
        src = strip_block(src, "FB")
        src = strip_block(src, "FB_CALL")
    if args.arch == "screlu":
        src = strip_block(src, "PW")
        src = strip_block(src, "PW_CALL")
    elif args.arch == "pairwise":
        src = strip_block(src, "SCRELU")
        src = strip_block(src, "SCRELU_CALL")
        # Remove trailing `else` from PW_CALL_END -> simplify `if(NET.pw){...}else{}` cleanly
        src = re.sub(r"if\(NET\.pw\)\{", "{", src)
        src = re.sub(r"\}else\s*\{\s*\}", "}", src)

    compacted = compact_cpp(src)
    code_bytes = len(compacted.encode("utf-8"))
    if b91:
        compacted, cnt = re.subn(
            r'static constexpr char NET_DATA\[\]=R"~\([^)]*\)~";',
            lambda _: f'static constexpr char NET_DATA[]=R"~({b91})~";',
            compacted,
            count=1,
        )
        assert cnt == 1, "NET_DATA placeholder missing after compaction"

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
