"""Check a compiled Spike-64K candidate in a single reused UCI process.

    g++ -std=c++20 -O2 cpp/spike_submit.cpp -o "$TMPDIR/spike"
    python3 tools/check_uci.py "$TMPDIR/spike"
"""

import argparse
from pathlib import Path
import re
import subprocess
from threading import Timer
import time


UCI_OUT_RE = re.compile(r"^(id |option |uciok$|readyok$|info |bestmove )")


def _assert_uci_stdout(line: str) -> None:
    s = line.strip()
    if s:
        assert UCI_OUT_RE.match(s), f"Non-UCI stdout line: {line!r}"
        assert not s.endswith(" pv"), f"Malformed trailing pv on stdout: {line!r}"


def check(binary: Path, check_hash: bool = False, check_draws: bool = False) -> None:
    if not __debug__:
        raise RuntimeError("Enable Python assertions to run this check")
    engine = subprocess.Popen([binary.resolve()], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, bufsize=1)
    watchdog = Timer(45, engine.kill)
    watchdog.start()

    def send(command):
        print(command, file=engine.stdin, flush=True)

    def expect(reply):
        for line in engine.stdout:
            _assert_uci_stdout(line)
            if line.strip() == reply:
                return
        raise RuntimeError(f"Engine exited before {reply}")

    def search(position, limits="depth 6", allow_no_score=False):
        send("ucinewgame\nposition " + position + "\nisready")
        expect("readyok")
        score = None
        start = time.monotonic()
        send("go " + limits if limits else "go")
        for line in engine.stdout:
            _assert_uci_stdout(line)
            if line.startswith("bestmove "):
                elapsed = (time.monotonic() - start) * 1000
                move = line.split()[1]
                assert move != "0000" and (allow_no_score or score is not None), (position, line, score)
                return move, score, elapsed
            match = re.search(r"\bscore (cp|mate) (-?\d+)", line)
            if match:
                score = match[1], int(match[2])
        raise RuntimeError("Engine exited before bestmove")

    try:
        send("uci")
        expect("uciok")
        if check_hash:
            status = Path(f"/proc/{engine.pid}/status").read_text()
            rss_pre = int(re.search(r"^VmRSS:\s+(\d+)", status, re.M)[1]) * 1024
            assert rss_pre < 32 * 1048576, f"TT allocated eagerly before isready/go: VmRSS={rss_pre}"
        # Unknown commands, Threads option, eval (must go to stderr only), CRLF
        send("setoption name Threads value 1\nfoobar_unknown_cmd\neval")
        engine.stdin.write("isready\r\n")
        engine.stdin.flush()
        expect("readyok")
        # Bare go, depth 0, nodes 1, movetime 0, empty searchmoves, 4-field FEN
        mv, _, dt_bare = search("startpos", "")
        assert dt_bare < 1000, f"bare go too slow: {dt_bare:.1f}ms"
        search("startpos", "depth 0", allow_no_score=True)
        search("startpos", "nodes 1", allow_no_score=True)
        search("startpos", "movetime 0", allow_no_score=True)
        search("startpos", "searchmoves depth 4")
        search("fen rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3", "depth 4")
        # Checkmate and stalemate must emit bestmove 0000
        for terminal_fen in (
            "rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3",
            "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1",
        ):
            send(f"position fen {terminal_fen}\ngo movetime 20")
            for line in engine.stdout:
                _assert_uci_stdout(line)
                if line.startswith("bestmove "):
                    assert line.strip() == "bestmove 0000", (terminal_fen, line)
                    break
        print("Passed strict UCI stdout, lazy startup, and edge-case protocol checks")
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

        if check_draws:
            for halfmoves in (0, 99):
                pos = f"fen 7k/5K2/8/6N1/5N2/8/8/8 w - - {halfmoves} 1"
                move, score, _ = search(pos)
                assert (move, score) == ("f4g6", ("mate", 1)), (move, score)
            # The rook check has an escape. The clock makes it a draw.
            move, (kind, score), _ = search("fen 7k/8/8/8/8/8/8/R5K1 w - - 99 1",
                                             "depth 6 searchmoves a1a8")
            assert move == "a1a8" and kind == "cp" and abs(score) <= 1, (move, kind, score)
            print("Passed two-knight mate and fifty-move checks")

        # Cross the one-byte transposition table generation wrap.
        results = {search("startpos", "depth 4")[:2] for _ in range(260)}
        assert len(results) == 1, results
        print("Passed 260 consecutive game resets")

        if check_hash:
            # Linux tournament host. Check actual allocation and peak usage,
            # including transitions that could otherwise allocate two tables.
            for requested in (3, 512, 700, 896, 1000, 512):
                send(f"setoption name Hash value {requested}\nisready")
                expect("readyok")
                search("startpos", "depth 6")
                status = Path(f"/proc/{engine.pid}/status").read_text()
                stats = {name: int(value) for name, value in
                         re.findall(r"^(VmRSS|VmHWM|Threads):\s+(\d+)", status, re.M)}
                rss = stats["VmRSS"] * 1024
                target = min(requested, 896) * 1048576
                assert target <= rss < target + 32 * 1048576, (requested, stats)
                assert stats["VmHWM"] * 1024 < 1_000_000_000, stats
                assert stats["Threads"] == 1, stats
            print("Passed hash sizing and resize checks through 896 MiB")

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
        stderr_out = engine.stderr.read()
        assert "static eval:" in stderr_out, f"Expected eval output on stderr, got: {stderr_out!r}"
    finally:
        watchdog.cancel()
        if engine.poll() is None:
            engine.kill()
        engine.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--check-hash", action="store_true", help="Check Linux RSS for the 896 MiB capable engine")
    parser.add_argument("--check-draws", action="store_true", help="Test mate and draw precedence at 100 plies")
    check(**vars(parser.parse_args()))
