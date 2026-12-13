#!/usr/bin/env python3
"""Zero-dependency UCI subprocess adapter for the Spike chess engine.

Designed for Day-1 tournament adaptability across any integration format:
- Persistent `SpikeEngine` class with automatic crash/hang recovery
- Duck-typed compatibility with `python-chess` (`Board` / `Move`) without importing it
- One-line functional and callback helpers (`best_move_from_fen`, `python_chess_callback`)
"""

from __future__ import annotations

import atexit
import os
import queue
import re
import shutil
import subprocess
import sys
import threading
import time
from pathlib import Path
from typing import Any, Callable, Iterable, Optional, Union

__all__ = [
    "SpikeEngine",
    "SpikeEngineError",
    "SpikeTimeoutError",
    "best_move_from_fen",
    "find_spike_binary",
    "is_valid_uci_move",
    "python_chess_callback",
]

_UCI_MOVE_RE = re.compile(r"^[a-h][1-8][a-h][1-8][qrbn]?$")
_DEFAULT_MOVETIME_MS = 200


class SpikeEngineError(RuntimeError):
    """Raised when the Spike UCI subprocess fails unrecoverably."""


class SpikeTimeoutError(SpikeEngineError):
    """Raised when the Spike UCI subprocess exceeds its hard timeout."""


def is_valid_uci_move(move: str) -> bool:
    """Return True if `move` is a syntactically valid UCI move (e.g., e2e4, e7e8q)."""
    return bool(move and _UCI_MOVE_RE.match(move))


def _discover_candidate_binaries(
    binary_path: Optional[Union[str, os.PathLike[str]]] = None,
) -> list[Path]:
    searched: list[str] = []

    def _check(candidate: Union[str, os.PathLike[str]]) -> Optional[Path]:
        p = Path(candidate).expanduser().resolve()
        searched.append(str(p))
        if p.is_file() and os.access(p, os.X_OK):
            return p
        return None

    if binary_path is not None:
        found = _check(binary_path)
        if found is not None:
            return [found]
        raise FileNotFoundError(f"Spike binary not found or not executable: {binary_path}")

    env_bin = os.environ.get("SPIKE_BIN")
    if env_bin:
        found = _check(env_bin)
        if found is not None:
            return [found]
        raise FileNotFoundError(f"SPIKE_BIN points to missing or non-executable file: {env_bin}")

    repo_root = Path(__file__).resolve().parent.parent
    raw_candidates: list[Path] = [
        repo_root / "target" / "release" / "spike",
        repo_root / "dist" / "spike-native",
        repo_root / "dist" / "spike-avx2",
        repo_root / "dist" / "spike-avx2-nopext",
        repo_root / "dist" / "spike-generic",
        repo_root / "dist" / "spike-classical",
        Path.cwd() / "target" / "release" / "spike",
    ]
    which_bin = shutil.which("spike")
    if which_bin:
        raw_candidates.append(Path(which_bin))

    found_list: list[Path] = []
    seen: set[Path] = set()
    for cand in raw_candidates:
        found = _check(cand)
        if found is not None and found not in seen:
            seen.add(found)
            found_list.append(found)

    if found_list:
        return found_list

    raise FileNotFoundError(
        "Could not locate Spike binary. Set SPIKE_BIN or build with `cargo build --release`. "
        f"Searched: {', '.join(searched)}"
    )


def find_spike_binary(binary_path: Optional[Union[str, os.PathLike[str]]] = None) -> Path:
    """Locate the compiled `spike` binary."""
    return _discover_candidate_binaries(binary_path=binary_path)[0]


def _format_uci_option(value: Any) -> str:
    if isinstance(value, bool):
        return "true" if value else "false"
    return str(value)


def _board_to_fen(obj: Any) -> str:
    try:
        return str(obj.fen(en_passant="fen"))
    except TypeError:
        return str(obj.fen())


def _normalize_fen(fen: Any) -> Optional[str]:
    if fen is None:
        return None
    if not isinstance(fen, str) and hasattr(fen, "fen") and callable(fen.fen):
        fen = _board_to_fen(fen)
    fen_str = str(fen).strip()
    if not fen_str or fen_str.lower() == "startpos":
        return None
    return fen_str


def _normalize_moves(moves: Optional[Iterable[Any]]) -> list[str]:
    if not moves:
        return []
    out: list[str] = []
    for mv in moves:
        if not isinstance(mv, str) and hasattr(mv, "uci") and callable(mv.uci):
            s = str(mv.uci()).strip()
        else:
            s = str(mv).strip()
        if s:
            out.append(s)
    return out


class SpikeEngine:
    """Persistent UCI subprocess wrapper around the compiled Spike binary.

    Features:
    - Thread-safe via an internal re-entrant lock
    - Automatic option replay across restarts
    - Automatic crash and hang recovery with bounded fallback search
    - Context manager support (`with SpikeEngine() as engine: ...`)
    """

    def __init__(
        self,
        binary_path: Optional[Union[str, os.PathLike[str]]] = None,
        *,
        hard_timeout: float = 30.0,
        startup_timeout: float = 10.0,
        options: Optional[dict[str, Any]] = None,
        ponder: bool = False,
    ) -> None:
        if hard_timeout <= 0:
            raise ValueError("hard_timeout must be > 0")
        if startup_timeout <= 0:
            raise ValueError("startup_timeout must be > 0")

        self._candidate_binaries: list[Path] = _discover_candidate_binaries(binary_path=binary_path)
        self.binary_path: Path = self._candidate_binaries[0]
        self.hard_timeout: float = float(hard_timeout)
        self.startup_timeout: float = float(startup_timeout)
        self.ponder: bool = bool(ponder)

        self._lock = threading.RLock()
        self._proc: Optional[subprocess.Popen[str]] = None
        self._line_queue: queue.Queue[Optional[str]] = queue.Queue()
        self._reader_thread: Optional[threading.Thread] = None
        self._closed: bool = False
        self._pondering: bool = False

        self._options: dict[str, Any] = dict(options) if options else {}
        self.engine_id: dict[str, str] = {}
        self.last_info: list[str] = []
        self.last_ponder: Optional[str] = None
        self.restart_count: int = 0

        with self._lock:
            self._start_locked()

    # ------------------------------------------------------------------
    # Context manager & lifecycle
    # ------------------------------------------------------------------

    def __enter__(self) -> "SpikeEngine":
        return self

    def __exit__(self, exc_type: Any, exc: Any, tb: Any) -> None:
        self.close()

    def __del__(self) -> None:
        try:
            self.close()
        except Exception:
            pass

    @property
    def pid(self) -> Optional[int]:
        with self._lock:
            if self._proc is not None and self._proc.poll() is None:
                return self._proc.pid
            return None

    def is_alive(self) -> bool:
        with self._lock:
            return not self._closed and self._proc is not None and self._proc.poll() is None

    def close(self) -> None:
        """Gracefully shut down the underlying Spike subprocess."""
        with self._lock:
            self._pondering = False
            self._closed = True
            self._kill_locked(graceful=True)

    def _stop_ponder_locked(self) -> None:
        """Stop an active background ponder search (completes in <1 ms via async UCI)."""
        if not self._pondering:
            return
        self._pondering = False
        if self._proc is None or self._proc.poll() is not None:
            return
        try:
            self._send_locked("stop")
            self._read_until_locked(lambda ln: ln.startswith("bestmove "), timeout=0.5)
        except SpikeEngineError:
            self._restart_locked()

    def _start_ponder_locked(self, pos_cmd: str, best_move: str, ponder_move: str) -> None:
        """Start background TT warm-up search on the predicted opponent reply."""
        if not self.ponder or best_move == "0000" or not ponder_move:
            return
        if " moves " in pos_cmd:
            ponder_pos = f"{pos_cmd} {best_move} {ponder_move}"
        else:
            ponder_pos = f"{pos_cmd} moves {best_move} {ponder_move}"
        try:
            self._drain_queue_locked()
            self._send_locked(ponder_pos)
            self._send_locked("go infinite")
            self._pondering = True
        except SpikeEngineError:
            self._pondering = False

    # ------------------------------------------------------------------
    # Internal subprocess management
    # ------------------------------------------------------------------

    @staticmethod
    def _reader_worker(stdout: Any, q: "queue.Queue[Optional[str]]") -> None:
        try:
            for line in stdout:
                q.put(line.rstrip("\r\n"))
        except Exception:
            pass
        finally:
            q.put(None)

    def _kill_locked(self, *, graceful: bool) -> None:
        self._pondering = False
        proc = self._proc
        self._proc = None
        if proc is None:
            return

        if graceful and proc.poll() is None and proc.stdin is not None:
            try:
                proc.stdin.write("quit\n")
                proc.stdin.flush()
                proc.wait(timeout=1.0)
            except Exception:
                pass

        if proc.poll() is None:
            try:
                proc.terminate()
                proc.wait(timeout=1.0)
            except Exception:
                try:
                    proc.kill()
                    proc.wait(timeout=2.0)
                except Exception:
                    pass

        for stream in (proc.stdin, proc.stdout, proc.stderr):
            if stream is not None:
                try:
                    stream.close()
                except Exception:
                    pass

    def _start_single_binary_locked(self, bin_path: Path) -> None:
        self._kill_locked(graceful=False)
        self._closed = False
        self._line_queue = queue.Queue()
        self.binary_path = bin_path

        try:
            proc = subprocess.Popen(
                [str(bin_path)],
                stdin=subprocess.PIPE,
                stdout=subprocess.PIPE,
                stderr=subprocess.DEVNULL,
                text=True,
                encoding="utf-8",
                errors="replace",
                bufsize=1,
            )
        except OSError as exc:
            raise SpikeEngineError(f"Failed to launch Spike binary {bin_path}: {exc}") from exc

        self._proc = proc
        self._reader_thread = threading.Thread(
            target=self._reader_worker,
            args=(proc.stdout, self._line_queue),
            name="spike-uci-reader",
            daemon=True,
        )
        self._reader_thread.start()

        # UCI handshake
        self._send_locked("uci")
        lines = self._read_until_locked(lambda ln: ln == "uciok", timeout=self.startup_timeout)
        self.engine_id.clear()
        for ln in lines:
            if ln.startswith("id name "):
                self.engine_id["name"] = ln[len("id name ") :].strip()
            elif ln.startswith("id author "):
                self.engine_id["author"] = ln[len("id author ") :].strip()

        # Replay persisted UCI options
        for name, value in self._options.items():
            self._send_locked(f"setoption name {name} value {_format_uci_option(value)}")

        self._send_locked("isready")
        self._read_until_locked(lambda ln: ln == "readyok", timeout=self.startup_timeout)

    def _start_locked(self) -> None:
        last_err: Optional[Exception] = None
        for idx, cand in enumerate(self._candidate_binaries):
            try:
                self._start_single_binary_locked(cand)
                if idx > 0:
                    self._candidate_binaries = [cand] + [
                        c for c in self._candidate_binaries if c != cand
                    ]
                return
            except SpikeEngineError as exc:
                last_err = exc
                self._kill_locked(graceful=False)
        assert last_err is not None
        raise last_err

    def _restart_locked(self) -> None:
        self.restart_count += 1
        self._start_locked()

    def _ensure_running_locked(self) -> None:
        if self._closed:
            raise SpikeEngineError("SpikeEngine has been closed")
        if self._proc is None or self._proc.poll() is not None:
            self._restart_locked()

    def _drain_queue_locked(self) -> None:
        while True:
            try:
                self._line_queue.get_nowait()
            except queue.Empty:
                break

    def _send_locked(self, command: str) -> None:
        if self._proc is None or self._proc.stdin is None or self._proc.poll() is not None:
            raise SpikeEngineError("Spike subprocess is not running")
        try:
            self._proc.stdin.write(command + "\n")
            self._proc.stdin.flush()
        except (BrokenPipeError, OSError) as exc:
            raise SpikeEngineError(f"Failed writing to Spike stdin: {exc}") from exc

    def _read_until_locked(
        self,
        predicate: Callable[[str], bool],
        *,
        timeout: float,
    ) -> list[str]:
        deadline = time.monotonic() + timeout
        collected: list[str] = []
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise SpikeTimeoutError(f"Timed out after {timeout:.2f}s waiting for Spike response")
            try:
                line = self._line_queue.get(timeout=remaining)
            except queue.Empty as exc:
                raise SpikeTimeoutError(
                    f"Timed out after {timeout:.2f}s waiting for Spike response"
                ) from exc

            if line is None:
                rc = self._proc.poll() if self._proc is not None else None
                raise SpikeEngineError(f"Spike subprocess exited unexpectedly (exit code: {rc})")

            collected.append(line)
            if predicate(line):
                return collected

    # ------------------------------------------------------------------
    # Public UCI API
    # ------------------------------------------------------------------

    def set_option(self, name: str, value: Any) -> None:
        """Set a UCI option (persisted and replayed automatically across restarts)."""
        with self._lock:
            self._options[name] = value
            self._ensure_running_locked()
            self._stop_ponder_locked()
            cmd = f"setoption name {name} value {_format_uci_option(value)}"
            try:
                self._drain_queue_locked()
                self._send_locked(cmd)
                self._send_locked("isready")
                self._read_until_locked(lambda ln: ln == "readyok", timeout=self.startup_timeout)
            except SpikeEngineError:
                # Restart replays all self._options including this new one.
                self._restart_locked()

    def new_game(self) -> None:
        """Reset engine state (transposition table and search heuristics) for a new game."""
        with self._lock:
            self._ensure_running_locked()
            self._stop_ponder_locked()
            try:
                self._drain_queue_locked()
                self._send_locked("ucinewgame")
                self._send_locked("isready")
                self._read_until_locked(lambda ln: ln == "readyok", timeout=self.startup_timeout)
            except SpikeEngineError:
                # A freshly restarted subprocess already has a clean TT and heuristics.
                self._restart_locked()

    def _build_position_cmd(self, fen: Any, moves: Optional[Iterable[Any]]) -> str:
        # Preserve full move_stack history for python-chess Board objects (fixes B1 & B2).
        if (
            fen is not None
            and moves is None
            and not isinstance(fen, str)
            and hasattr(fen, "move_stack")
            and hasattr(fen, "root")
            and callable(fen.root)
        ):
            stack = list(getattr(fen, "move_stack", []))
            if stack:
                root_board = fen.root()
                root_fen = _normalize_fen(root_board)
                norm_moves = _normalize_moves(stack)
                base = f"position fen {root_fen}" if root_fen is not None else "position startpos"
                if norm_moves:
                    return f"{base} moves {' '.join(norm_moves)}"
                return base

        norm_fen = _normalize_fen(fen)
        norm_moves = _normalize_moves(moves)
        base = f"position fen {norm_fen}" if norm_fen is not None else "position startpos"
        if norm_moves:
            return f"{base} moves {' '.join(norm_moves)}"
        return base

    def _build_go_cmd(
        self,
        *,
        wtime_ms: Optional[int],
        btime_ms: Optional[int],
        winc_ms: int,
        binc_ms: int,
        movetime_ms: Optional[int],
        depth: Optional[int],
        movestogo: Optional[int],
        nodes: Optional[int],
    ) -> str:
        parts = ["go"]
        if depth is not None:
            parts.extend(["depth", str(max(1, int(depth)))])
        if nodes is not None:
            parts.extend(["nodes", str(max(1, int(nodes)))])
        if movetime_ms is not None:
            parts.extend(["movetime", str(max(1, int(movetime_ms)))])
        elif wtime_ms is not None or btime_ms is not None:
            if wtime_ms is not None:
                parts.extend(["wtime", str(max(1, int(wtime_ms)))])
            if btime_ms is not None:
                parts.extend(["btime", str(max(1, int(btime_ms)))])
            if winc_ms:
                parts.extend(["winc", str(max(0, int(winc_ms)))])
            if binc_ms:
                parts.extend(["binc", str(max(0, int(binc_ms)))])
            if movestogo is not None:
                parts.extend(["movestogo", str(max(1, int(movestogo)))])

        if len(parts) == 1:
            parts.extend(["movetime", str(_DEFAULT_MOVETIME_MS)])
        return " ".join(parts)

    def _run_search_locked(self, pos_cmd: str, go_cmd: str, timeout: float) -> str:
        self._stop_ponder_locked()
        self._drain_queue_locked()
        self._send_locked(pos_cmd)
        self._send_locked(go_cmd)

        lines = self._read_until_locked(lambda ln: ln.startswith("bestmove "), timeout=timeout)
        self.last_info = [ln for ln in lines if ln.startswith("info ")]
        best_line = lines[-1]
        tokens = best_line.split()
        if len(tokens) < 2:
            raise SpikeEngineError(f"Malformed bestmove line from Spike: {best_line!r}")

        self.last_ponder = tokens[3] if len(tokens) >= 4 and tokens[2] == "ponder" else None
        if tokens[1] == "0000":
            err_lines = [ln for ln in self.last_info if ln.startswith("info string error")]
            if err_lines:
                raise ValueError(err_lines[-1])
        elif self.ponder and self.last_ponder:
            self._start_ponder_locked(pos_cmd, tokens[1], self.last_ponder)
        return tokens[1]

    def best_move(
        self,
        fen: Optional[Any] = None,
        moves: Optional[Iterable[Any]] = None,
        wtime_ms: Optional[int] = None,
        btime_ms: Optional[int] = None,
        winc_ms: int = 0,
        binc_ms: int = 0,
        movetime_ms: Optional[int] = None,
        depth: Optional[int] = None,
        *,
        movestogo: Optional[int] = None,
        nodes: Optional[int] = None,
        hard_timeout: Optional[float] = None,
    ) -> str:
        """Compute and return the best UCI move string for the given position.

        Automatically restarts and recovers if the subprocess crashes or hangs
        past `hard_timeout`.
        """
        pos_cmd = self._build_position_cmd(fen, moves)
        go_cmd = self._build_go_cmd(
            wtime_ms=wtime_ms,
            btime_ms=btime_ms,
            winc_ms=winc_ms,
            binc_ms=binc_ms,
            movetime_ms=movetime_ms,
            depth=depth,
            movestogo=movestogo,
            nodes=nodes,
        )
        timeout = self.hard_timeout if hard_timeout is None else float(hard_timeout)
        if timeout <= 0:
            raise ValueError("hard_timeout must be > 0")

        with self._lock:
            self._ensure_running_locked()
            try:
                return self._run_search_locked(pos_cmd, go_cmd, timeout)
            except SpikeTimeoutError:
                # Try gentle stop first in case the engine responds immediately.
                try:
                    self._send_locked("stop")
                    lines = self._read_until_locked(
                        lambda ln: ln.startswith("bestmove "),
                        timeout=0.25,
                    )
                    self.last_info = [ln for ln in lines if ln.startswith("info ")]
                    tokens = lines[-1].split()
                    if len(tokens) >= 2:
                        self.last_ponder = (
                            tokens[3] if len(tokens) >= 4 and tokens[2] == "ponder" else None
                        )
                        return tokens[1]
                except SpikeEngineError:
                    pass

                # Subprocess hung: kill, restart cleanly, and run a fast bounded fallback search.
                self._restart_locked()
                fallback_ms = max(20, min(200, int(timeout * 250)))
                fallback_timeout = max(timeout, 2.0)
                return self._run_search_locked(
                    pos_cmd,
                    f"go movetime {fallback_ms}",
                    fallback_timeout,
                )
            except SpikeEngineError:
                # Subprocess crashed/exited: restart cleanly and retry once with original limits.
                self._restart_locked()
                return self._run_search_locked(pos_cmd, go_cmd, timeout)


# ----------------------------------------------------------------------
# Zero-boilerplate Day-1 tournament helpers
# ----------------------------------------------------------------------

_SINGLETON_LOCK = threading.Lock()
_SINGLETON_ENGINE: Optional[SpikeEngine] = None


def _get_singleton_engine(binary_path: Optional[Union[str, os.PathLike[str]]] = None) -> SpikeEngine:
    global _SINGLETON_ENGINE
    with _SINGLETON_LOCK:
        if _SINGLETON_ENGINE is None or not _SINGLETON_ENGINE.is_alive():
            _SINGLETON_ENGINE = SpikeEngine(binary_path=binary_path)
            atexit.register(_close_singleton_engine)
        return _SINGLETON_ENGINE


def _close_singleton_engine() -> None:
    global _SINGLETON_ENGINE
    with _SINGLETON_LOCK:
        if _SINGLETON_ENGINE is not None:
            _SINGLETON_ENGINE.close()
            _SINGLETON_ENGINE = None


def best_move_from_fen(
    fen: Optional[Any] = None,
    *,
    movetime_ms: Optional[int] = _DEFAULT_MOVETIME_MS,
    binary_path: Optional[Union[str, os.PathLike[str]]] = None,
    **kwargs: Any,
) -> str:
    """One-line function adapter backed by a persistent Spike subprocess."""
    engine = _get_singleton_engine(binary_path=binary_path)
    return engine.best_move(fen=fen, movetime_ms=movetime_ms, **kwargs)


def python_chess_callback(
    engine: Optional[SpikeEngine] = None,
    *,
    binary_path: Optional[Union[str, os.PathLike[str]]] = None,
    movetime_ms: Optional[int] = _DEFAULT_MOVETIME_MS,
    **default_go_kwargs: Any,
) -> Callable[[Any], Any]:
    """Return a `callback(board)` compatible with `python-chess` (or raw FEN strings).

    If `board` exposes `parse_uci(uci_str)` (like `chess.Board`), returns the parsed
    `chess.Move` object; otherwise returns the UCI move string directly.
    """
    eng = engine if engine is not None else _get_singleton_engine(binary_path=binary_path)

    def _callback(board: Any) -> Any:
        uci_str = eng.best_move(fen=board, movetime_ms=movetime_ms, **default_go_kwargs)
        if hasattr(board, "parse_uci") and callable(board.parse_uci):
            return board.parse_uci(uci_str)
        return uci_str

    return _callback


# ----------------------------------------------------------------------
# Self-test
# ----------------------------------------------------------------------

def _self_test() -> int:
    print("Spike UCI adapter self-test")
    with SpikeEngine() as engine:
        print(f"  Binary: {engine.binary_path}")
        print(f"  Engine: {engine.engine_id.get('name', 'unknown')} (pid={engine.pid})")

        engine.set_option("Hash", 32)
        engine.new_game()

        moves: list[str] = []
        for ply in range(1, 6):
            side = "White" if ply % 2 == 1 else "Black"
            t0 = time.monotonic()
            mv = engine.best_move(moves=moves, movetime_ms=50)
            elapsed_ms = (time.monotonic() - t0) * 1000.0
            if not is_valid_uci_move(mv):
                print(f"  FAIL: ply {ply} returned invalid UCI move: {mv!r}", file=sys.stderr)
                return 1
            moves.append(mv)
            print(f"  Ply {ply} ({side}): {mv} ({elapsed_ms:.1f} ms)")

        # Verify automatic crash recovery by killing the subprocess mid-session.
        old_pid = engine.pid
        assert old_pid is not None
        engine._kill_locked(graceful=False)
        recovered_mv = engine.best_move(
            fen="r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3",
            movetime_ms=50,
        )
        if not is_valid_uci_move(recovered_mv):
            print(f"  FAIL: post-crash move invalid: {recovered_mv!r}", file=sys.stderr)
            return 1
        print(
            f"  Crash recovery OK: old_pid={old_pid} -> new_pid={engine.pid}, "
            f"restarts={engine.restart_count}, move={recovered_mv}"
        )

    print("PASS: All 5 startpos moves + crash recovery verified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(_self_test())
