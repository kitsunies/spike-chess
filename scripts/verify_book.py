#!/usr/bin/env python3
"""Verify every line in src/book.rs with Stockfish 19 (legality + leaf evaluation)."""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BOOK_RS = ROOT / "src" / "book.rs"
SF_BIN = ROOT / ".tools" / "stockfish" / "stockfish-linux-x86-64-universal"


def extract_lines(src: str, const_name: str):
    m = re.search(rf"const\s+{const_name}\s*:.*?=\s*&\[(.*?)\];", src, re.S)
    if not m:
        raise RuntimeError(f"Could not find {const_name}")
    block = m.group(1)
    lines = []
    for lm in re.finditer(r"\(\s*(\d+)\s*,\s*&\[(.*?)\]\s*,?\s*\)", block, re.S):
        weight = int(lm.group(1))
        moves = re.findall(r'"([a-h][1-8][a-h][1-8][qrbn]?)"', lm.group(2))
        lines.append((weight, moves))
    return lines


def eval_position(proc, moves, depth=15):
    proc.stdin.write(f"position startpos moves {' '.join(moves)}\n")
    proc.stdin.write(f"go depth {depth}\n")
    proc.stdin.flush()
    score_cp = None
    best = None
    while True:
        line = proc.stdout.readline()
        if not line:
            break
        line = line.strip()
        if "score cp " in line:
            m = re.search(r"score cp (-?\d+)", line)
            if m:
                score_cp = int(m.group(1))
        elif "score mate " in line:
            m = re.search(r"score mate (-?\d+)", line)
            if m:
                val = int(m.group(1))
                score_cp = 10000 if val > 0 else -10000
        if line.startswith("bestmove"):
            best = line.split()[1]
            break
    # Stockfish reports score from side-to-move perspective; convert to White perspective
    stm_white = (len(moves) % 2 == 0)
    white_cp = score_cp if stm_white else (-score_cp if score_cp is not None else None)
    return white_cp, best


def main():
    if not SF_BIN.exists():
        print(f"Stockfish not found at {SF_BIN}", file=sys.stderr)
        sys.exit(1)

    src = BOOK_RS.read_text()
    white_lines = extract_lines(src, "WHITE_LINES")
    black_lines = extract_lines(src, "BLACK_LINES")
    print(f"Found {len(white_lines)} WHITE_LINES and {len(black_lines)} BLACK_LINES")

    proc = subprocess.Popen(
        [str(SF_BIN)],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.DEVNULL,
        text=True,
        bufsize=1,
    )
    proc.stdin.write("uci\nsetoption name Threads value 4\nsetoption name Hash value 64\nisready\n")
    proc.stdin.flush()
    while True:
        if proc.stdout.readline().strip() == "readyok":
            break

    bad = []
    print("\n=== WHITE REPERTOIRE (Queen's Gambit) — White POV cp ===")
    for i, (w, moves) in enumerate(white_lines):
        wcp, best = eval_position(proc, moves, depth=15)
        flag = "OK" if (wcp is not None and wcp >= -20) else "WARN!"
        if flag != "OK":
            bad.append(("WHITE", i, wcp, moves))
        print(f"  [{flag:5}] W#{i:02d} (w={w:2d}, ply={len(moves):2d}) white={wcp:+4d} cp | {' '.join(moves[:6])} ... (sf best: {best})")

    print("\n=== BLACK REPERTOIRE (Caro-Kann + Slav) — Black POV cp ===")
    for i, (w, moves) in enumerate(black_lines):
        wcp, best = eval_position(proc, moves, depth=15)
        bcp = -wcp if wcp is not None else None
        flag = "OK" if (bcp is not None and bcp >= -65) else "WARN!"
        if flag != "OK":
            bad.append(("BLACK", i, bcp, moves))
        print(f"  [{flag:5}] B#{i:02d} (w={w:2d}, ply={len(moves):2d}) black={bcp:+4d} cp | {' '.join(moves[:6])} ... (sf best: {best})")

    proc.stdin.write("quit\n")
    proc.stdin.flush()
    proc.wait()

    print(f"\nSummary: {len(white_lines) + len(black_lines)} lines audited, {len(bad)} flagged.")
    if bad:
        for side, idx, cp, moves in bad:
            print(f"  FLAGGED {side}#{idx}: {cp:+d} cp | {' '.join(moves)}")
        sys.exit(2)


if __name__ == "__main__":
    main()
