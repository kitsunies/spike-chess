"""Check a compiled Spike-64K candidate in a single reused UCI process.

    g++ -std=c++20 -O2 cpp/spike_submit.cpp -o "$TMPDIR/spike"
    python3 cpp/check_uci.py "$TMPDIR/spike"
"""

import argparse
from pathlib import Path
import re
import subprocess
from threading import Timer
import time


def check(binary: Path) -> None:
    if not __debug__:
        raise RuntimeError("Enable Python assertions to run this check")
    engine = subprocess.Popen([binary.resolve()], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE, text=True, bufsize=1)
    watchdog = Timer(30, engine.kill)
    watchdog.start()

    def send(command):
        print(command, file=engine.stdin, flush=True)

    def expect(reply):
        for line in engine.stdout:
            if line.strip() == reply:
                return
        raise RuntimeError(f"Engine exited before {reply}")

    def search(position, limits="depth 6"):
        send("ucinewgame\nposition " + position + "\nisready")
        expect("readyok")
        score = None
        start = time.monotonic()
        send("go " + limits)
        for line in engine.stdout:
            if line.startswith("bestmove "):
                elapsed = (time.monotonic() - start) * 1000
                move = line.split()[1]
                assert move != "0000" and score is not None, (position, line, score)
                return move, score, elapsed
            match = re.search(r"\bscore (cp|mate) (-?\d+)", line)
            if match:
                score = match[1], int(match[2])
        raise RuntimeError("Engine exited before bestmove")

    try:
        send("uci")
        expect("uciok")
        for fen, expected in [
            ("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1", 1),
            ("r5k1/8/8/8/8/8/5PPP/6K1 b - - 0 1", 1),
            ("1r6/8/8/8/8/7p/P4k1P/7K w - - 0 1", -1),
            ("7k/p4K1p/7P/8/8/8/8/1R6 b - - 0 1", -1),
        ]:
            _, score, _ = search("fen " + fen)
            assert score == ("mate", expected), (fen, score)

        for board, ahead in [
            ("rnb1kbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR", "w"),
            ("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNB1KBNR", "b"),
        ]:
            for side in ("w", "b"):
                _, (kind, value), _ = search(f"fen {board} {side} KQkq - 0 1")
                assert kind == "cp" and value * (1 if side == ahead else -1) > 0, (board, side, value)

        # Black is a queen up. Returning the knight to g8 would draw.
        pos = ("fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNB1KBNR w KQkq - 0 1 "
               "moves g1f3 g8f6 f3g1 f6g8 g1f3 g8f6 f3g1")
        move, (kind, value), _ = search(pos, "depth 6 searchmoves f6g8")
        assert move == "f6g8" and kind == "cp" and abs(value) <= 20, (move, kind, value)
        assert search(pos, "depth 8")[0] != "f6g8"
        print("Passed side-to-move scores and threefold repetition")

        # Cross the one-byte transposition table generation wrap.
        results = {search("startpos", "depth 4")[:2] for _ in range(260)}
        assert len(results) == 1, results
        print("Passed 260 consecutive game resets")

        moves = "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7".split()
        for ms in (500, 100, 50):
            times = []
            for n in range(len(moves) + 1):
                pos = "startpos" + (" moves " + " ".join(moves[:n]) if n else "")
                _, _, elapsed = search(pos, f"wtime {ms} btime {ms} winc 100 binc 100")
                assert elapsed < ms, (pos, elapsed, ms)
                times.append(elapsed)
            print(f"{ms} ms clock, slowest response {max(times):.1f} ms")
        send("quit")
        assert engine.wait(timeout=3) == 0
    finally:
        watchdog.cancel()
        if engine.poll() is None:
            engine.kill()
        engine.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    check(parser.parse_args().binary)
