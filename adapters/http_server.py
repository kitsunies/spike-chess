#!/usr/bin/env python3
"""Zero-dependency HTTP JSON API wrapper for the Spike chess engine.

Endpoints:
  GET  /health   -> {"status": "ok", "engine": "Spike 0.1.0", "alive": true}
  POST /move     -> JSON {"fen": "...", "movetime_ms": 200} -> {"move": "e2e4"}
  POST /newgame  -> Reset engine transposition table and heuristics
"""

from __future__ import annotations

import argparse
from collections import OrderedDict
import json
import os
import signal
import sys
import threading
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from typing import Any, Optional

# Support both `python3 adapters/http_server.py` and `python3 -m adapters.http_server`.
_ADAPTERS_DIR = Path(__file__).resolve().parent
if str(_ADAPTERS_DIR) not in sys.path:
    sys.path.insert(0, str(_ADAPTERS_DIR))

from spike_uci import SpikeEngine, SpikeEngineError  # noqa: E402

_MAX_BODY_BYTES = 1_048_576  # 1 MiB safety cap


class SpikeHTTPServer(ThreadingHTTPServer):
    """ThreadingHTTPServer holding a primary SpikeEngine or multi-game engine pool."""

    allow_reuse_address = True
    daemon_threads = True

    def __init__(
        self,
        server_address: tuple[str, int],
        engine: SpikeEngine,
        *,
        engine_factory: Optional[Any] = None,
        max_games: int = 1,
        default_movetime_ms: int = 200,
        max_movetime_ms: int = 60_000,
        api_token: Optional[str] = None,
        quiet: bool = False,
    ) -> None:
        self.engine = engine
        self.engine_lock = threading.Lock()
        self.engine_factory = engine_factory
        self.max_games = max(1, int(max_games))
        self.pool_lock = threading.Lock()
        self.game_pool: "OrderedDict[str, tuple[SpikeEngine, threading.Lock]]" = OrderedDict()
        self.default_movetime_ms = int(default_movetime_ms)
        self.max_movetime_ms = max(100, min(60_000, int(max_movetime_ms)))
        self.api_token = api_token or None
        self.quiet = quiet
        super().__init__(server_address, SpikeRequestHandler)

    def acquire_engine(self, game_id: Optional[str]) -> tuple[SpikeEngine, threading.Lock]:
        if not game_id or self.max_games <= 1 or self.engine_factory is None:
            return self.engine, self.engine_lock
        with self.pool_lock:
            slot = self.game_pool.get(game_id)
            if slot is not None:
                self.game_pool.move_to_end(game_id)
                return slot
            # Evict oldest idle game engine if pool is at capacity.
            while len(self.game_pool) >= self.max_games:
                evict_key = None
                for k, (_eng, lk) in self.game_pool.items():
                    if not lk.locked():
                        evict_key = k
                        break
                if evict_key is None:
                    # All slots busy: fall back to oldest slot and wait on its lock.
                    oldest_key = next(iter(self.game_pool))
                    self.game_pool.move_to_end(oldest_key)
                    return self.game_pool[oldest_key]
                old_eng, _ = self.game_pool.pop(evict_key)
                old_eng.close()
            new_slot = (self.engine_factory(), threading.Lock())
            self.game_pool[game_id] = new_slot
            return new_slot

    def close_all_engines(self) -> None:
        with self.pool_lock:
            for eng, _ in self.game_pool.values():
                try:
                    eng.close()
                except Exception:
                    pass
            self.game_pool.clear()
        self.engine.close()


class SpikeRequestHandler(BaseHTTPRequestHandler):
    server: SpikeHTTPServer

    def log_message(self, format: str, *args: Any) -> None:
        if not self.server.quiet:
            super().log_message(format, *args)

    def _send_json(self, status: HTTPStatus, payload: dict[str, Any]) -> None:
        body = json.dumps(payload, separators=(",", ":")).encode("utf-8")
        self.send_response(int(status))
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type, Authorization, X-API-Key")
        self.end_headers()
        self.wfile.write(body)

    def _read_json_body(self) -> dict[str, Any]:
        length_header = self.headers.get("Content-Length")
        if length_header is None:
            return {}
        try:
            length = int(length_header)
        except ValueError as exc:
            raise ValueError("Invalid Content-Length header") from exc
        if length < 0 or length > _MAX_BODY_BYTES:
            raise ValueError(f"Request body too large (max {_MAX_BODY_BYTES} bytes)")
        if length == 0:
            return {}
        raw = self.rfile.read(length)
        try:
            data = json.loads(raw.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise ValueError(f"Invalid JSON payload: {exc}") from exc
        if not isinstance(data, dict):
            raise ValueError("JSON body must be an object")
        return data

    def do_OPTIONS(self) -> None:
        self.send_response(int(HTTPStatus.NO_CONTENT))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type, Authorization, X-API-Key")
        self.send_header("Content-Length", "0")
        self.end_headers()

    def do_GET(self) -> None:
        path = self.path.split("?", 1)[0]
        if path == "/health":
            engine = self.server.engine
            self._send_json(
                HTTPStatus.OK,
                {
                    "status": "ok",
                    "engine": engine.engine_id.get("name", "Spike"),
                    "alive": engine.is_alive(),
                    "restarts": engine.restart_count,
                },
            )
            return

        self._send_json(HTTPStatus.NOT_FOUND, {"error": f"Unknown endpoint: {path}"})

    def _check_auth(self) -> bool:
        expected = self.server.api_token
        if not expected:
            return True
        auth = self.headers.get("Authorization", "")
        if auth == f"Bearer {expected}":
            return True
        if self.headers.get("X-API-Key", "") == expected:
            return True
        self._send_json(HTTPStatus.UNAUTHORIZED, {"error": "Missing or invalid API token"})
        return False

    def do_POST(self) -> None:
        if not self._check_auth():
            return
        path = self.path.split("?", 1)[0]

        if path == "/newgame":
            try:
                payload = self._read_json_body()
                game_id = payload.get("game_id")
                if game_id is not None and not isinstance(game_id, str):
                    raise ValueError("'game_id' must be a string")
            except ValueError as exc:
                self._send_json(HTTPStatus.BAD_REQUEST, {"error": str(exc)})
                return
            try:
                eng, eng_lock = self.server.acquire_engine(game_id)
                with eng_lock:
                    eng.new_game()
            except SpikeEngineError as exc:
                self._send_json(HTTPStatus.INTERNAL_SERVER_ERROR, {"error": str(exc)})
                return
            self._send_json(HTTPStatus.OK, {"status": "ok"})
            return

        if path != "/move":
            self._send_json(HTTPStatus.NOT_FOUND, {"error": f"Unknown endpoint: {path}"})
            return

        try:
            payload = self._read_json_body()
            fen = payload.get("fen")
            if fen is not None and not isinstance(fen, str):
                raise ValueError("'fen' must be a string")
            game_id = payload.get("game_id")
            if game_id is not None and not isinstance(game_id, str):
                raise ValueError("'game_id' must be a string")

            moves = payload.get("moves")
            if moves is not None and (
                not isinstance(moves, list) or not all(isinstance(m, str) for m in moves)
            ):
                raise ValueError("'moves' must be a list of UCI move strings")

            def _opt_int(key: str, default: Optional[int] = None) -> Optional[int]:
                val = payload.get(key, default)
                if val is None:
                    return None
                if isinstance(val, bool) or not isinstance(val, (int, float)):
                    raise ValueError(f"'{key}' must be an integer")
                return int(val)

            movetime_ms = _opt_int("movetime_ms")
            wtime_ms = _opt_int("wtime_ms")
            btime_ms = _opt_int("btime_ms")
            winc_ms = _opt_int("winc_ms", 0) or 0
            binc_ms = _opt_int("binc_ms", 0) or 0
            depth = _opt_int("depth")
            movestogo = _opt_int("movestogo")
            nodes = _opt_int("nodes")
            contempt = _opt_int("contempt")
            own_book_req = payload.get("own_book")
            if own_book_req is not None and not isinstance(own_book_req, bool):
                raise ValueError("'own_book' must be a boolean")
            new_game = bool(payload.get("new_game", False))

            max_mt = self.server.max_movetime_ms
            if movetime_ms is not None:
                if movetime_ms < 1 or movetime_ms > max_mt:
                    raise ValueError(f"'movetime_ms' must be in 1..{max_mt}")
            if depth is not None:
                if depth < 1 or depth > 64:
                    raise ValueError("'depth' must be in 1..64")
            if nodes is not None:
                if nodes < 1 or nodes > 50_000_000:
                    raise ValueError("'nodes' must be in 1..50000000")
            if contempt is not None:
                if contempt < -100 or contempt > 100:
                    raise ValueError("'contempt' must be in -100..100")

            # Always enforce a movetime ceiling when depth/nodes are used so DoS depth=64 cannot stall.
            if (depth is not None or nodes is not None) and movetime_ms is None:
                movetime_ms = max_mt

            if (
                movetime_ms is None
                and wtime_ms is None
                and btime_ms is None
                and depth is None
                and nodes is None
            ):
                movetime_ms = min(self.server.default_movetime_ms, max_mt)

            # Derive per-request hard_timeout cleanly from budget.
            budget_s = (movetime_ms / 1000.0) if movetime_ms is not None else 15.0
            req_hard_timeout = max(2.0, min(self.server.engine.hard_timeout, budget_s + 2.0))
        except ValueError as exc:
            self._send_json(HTTPStatus.BAD_REQUEST, {"error": str(exc)})
            return

        try:
            eng, eng_lock = self.server.acquire_engine(game_id)
            with eng_lock:
                if new_game:
                    eng.new_game()
                if contempt is not None:
                    eng.set_option("Contempt", contempt)
                if own_book_req is not None:
                    eng.set_option("OwnBook", own_book_req)
                move = eng.best_move(
                    fen=fen,
                    moves=moves,
                    wtime_ms=wtime_ms,
                    btime_ms=btime_ms,
                    winc_ms=winc_ms,
                    binc_ms=binc_ms,
                    movetime_ms=movetime_ms,
                    depth=depth,
                    movestogo=movestogo,
                    nodes=nodes,
                    hard_timeout=req_hard_timeout,
                )
        except ValueError as exc:
            self._send_json(HTTPStatus.BAD_REQUEST, {"error": str(exc)})
            return
        except SpikeEngineError as exc:
            self._send_json(HTTPStatus.INTERNAL_SERVER_ERROR, {"error": str(exc)})
            return

        self._send_json(HTTPStatus.OK, {"move": move})


def create_server(
    host: str = "127.0.0.1",
    port: int = 8080,
    *,
    binary_path: Optional[str] = None,
    hash_mb: Optional[int] = None,
    threads: Optional[int] = None,
    move_overhead_ms: Optional[int] = None,
    eval_file: Optional[str] = None,
    book_file: Optional[str] = None,
    own_book: Optional[bool] = None,
    ponder: bool = False,
    max_games: int = 1,
    default_movetime_ms: int = 200,
    max_movetime_ms: int = 60_000,
    api_token: Optional[str] = None,
    hard_timeout: float = 30.0,
    quiet: bool = False,
) -> SpikeHTTPServer:
    """Create and configure a SpikeHTTPServer ready to serve requests."""
    options: dict[str, Any] = {}
    if hash_mb is not None:
        options["Hash"] = hash_mb
    if threads is not None:
        options["Threads"] = threads
    if move_overhead_ms is not None:
        options["Move Overhead"] = move_overhead_ms
    if eval_file:
        options["EvalFile"] = eval_file
    if book_file:
        options["BookFile"] = book_file
    if own_book is not None:
        options["OwnBook"] = own_book

    def _make_engine() -> SpikeEngine:
        return SpikeEngine(
            binary_path=binary_path,
            hard_timeout=hard_timeout,
            options=options,
            ponder=ponder,
        )

    engine = _make_engine()
    return SpikeHTTPServer(
        (host, port),
        engine,
        engine_factory=_make_engine,
        max_games=max_games,
        default_movetime_ms=default_movetime_ms,
        max_movetime_ms=max_movetime_ms,
        api_token=api_token,
        quiet=quiet,
    )


def main(argv: Optional[list[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="Spike Chess HTTP API server (stdlib only)")
    parser.add_argument("--host", default=os.environ.get("SPIKE_HOST", "127.0.0.1"))
    parser.add_argument("--port", type=int, default=int(os.environ.get("PORT", "8080")))
    parser.add_argument("--binary", default=None, help="Path to spike binary (default: auto/SPIKE_BIN)")
    parser.add_argument("--hash", dest="hash_mb", type=int, default=64, help="UCI Hash MB")
    parser.add_argument("--threads", type=int, default=1, help="UCI Threads")
    parser.add_argument("--move-overhead", type=int, default=25, help="UCI Move Overhead ms")
    parser.add_argument("--eval-file", default=None, help="Optional NNUE EvalFile path")
    parser.add_argument("--book-file", default=None, help="Optional external SPKB BookFile path")
    parser.add_argument("--token", default=os.environ.get("SPIKE_API_TOKEN"), help="Optional API token")
    parser.add_argument("--max-movetime", type=int, default=60_000, help="Hard cap on per-request movetime_ms")
    parser.add_argument(
        "--ponder",
        action="store_true",
        default=os.environ.get("SPIKE_PONDER", "").lower() in ("1", "true", "yes"),
        help="Warm TT in background on predicted opponent reply between requests",
    )
    parser.add_argument(
        "--max-games",
        type=int,
        default=int(os.environ.get("SPIKE_MAX_GAMES", "1")),
        help="Max concurrent isolated engine instances keyed by game_id (default: 1)",
    )
    book_grp = parser.add_mutually_exclusive_group()
    book_grp.add_argument("--own-book", action="store_true", help="Enable Spike built-in opening book")
    book_grp.add_argument("--no-own-book", action="store_true", help="Disable Spike built-in opening book")
    parser.add_argument(
        "--default-movetime",
        type=int,
        default=200,
        help="Default movetime_ms when request omits time/depth limits",
    )
    parser.add_argument(
        "--hard-timeout",
        type=float,
        default=30.0,
        help="Hard per-move subprocess timeout in seconds",
    )
    parser.add_argument("--quiet", action="store_true", help="Suppress per-request access logs")
    args = parser.parse_args(argv)

    server = create_server(
        host=args.host,
        port=args.port,
        binary_path=args.binary,
        hash_mb=args.hash_mb,
        threads=args.threads,
        move_overhead_ms=args.move_overhead,
        eval_file=args.eval_file,
        book_file=args.book_file,
        own_book=True if args.own_book else (False if args.no_own_book else None),
        ponder=args.ponder,
        max_games=args.max_games,
        default_movetime_ms=args.default_movetime,
        max_movetime_ms=args.max_movetime,
        api_token=args.token,
        hard_timeout=args.hard_timeout,
        quiet=args.quiet,
    )

    def _handle_sigterm(_signum: int, _frame: Any) -> None:
        threading.Thread(target=server.shutdown, daemon=True).start()

    signal.signal(signal.SIGTERM, _handle_sigterm)

    bound_host, bound_port = server.server_address[:2]
    print(
        f"Spike HTTP server listening on http://{bound_host}:{bound_port} "
        f"(binary={server.engine.binary_path}, engine={server.engine.engine_id.get('name', 'Spike')})",
        flush=True,
    )
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
        server.close_all_engines()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
