"""Select quiet positions from Lichess/chess-position-evaluations parquet.

Install chess and pyarrow. Rows for each FEN must be contiguous, as in the
original export. Lichess cp is White-relative. These records have no game outcomes, so the
outcome byte is set to 255 (unknown). Trainers must exclude unknown outcomes
from WDL blending. `--wdl 0` remains a safe compatibility setting.
"""
import argparse
from itertools import groupby, islice
from multiprocessing import get_context
from pathlib import Path
import struct
from tempfile import NamedTemporaryFile

import chess


def best_lines(path, min_depth):
    import pyarrow.parquet as pq

    def rows():
        columns = ["fen", "depth", "cp", "line"]
        for batch in pq.ParquetFile(path).iter_batches(columns=columns):
            yield from zip(*(col.to_pylist() for col in batch.columns))

    for fen, group in groupby(rows(), key=lambda x: x[0]):
        # max keeps the first PV on a depth tie. Never substitute a lower
        # ranked line if the best PV led to mate or a capture.
        _, depth, cp, line = max(group, key=lambda x: x[1] or 0)
        if depth and depth >= min_depth and cp is not None and abs(cp) <= 900 and line:
            yield fen, cp, line.split(" ", 1)[0]


def pack(row):
    fen, cp, uci = row
    try:
        board = chess.Board(fen)
        if not board.is_valid() or board.is_check():
            return None
        move = board.parse_uci(uci)
    except ValueError:
        return None
    if not move or move.promotion or board.is_capture(move) or board.gives_check(move):
        return None
    # SPKD v1 uses a1=0 and P..K=0..5, p..k=6..11. Piece order is immaterial.
    record = bytearray(72)
    record[32:64] = b"\xff" * 32
    for i, square in enumerate(chess.scan_forward(board.occupied)):
        record[i] = square
        record[32 + i] = board.piece_type_at(square) - 1 + 6 * int(not board.color_at(square))
    struct.pack_into("<6Bh", record, 64, board.occupied.bit_count(),
                     int(not board.turn), board.king(chess.WHITE),
                     board.king(chess.BLACK), 255, 0, cp)
    return bytes(record)


def convert(source, out, depth, limit, workers):
    if source.resolve() == out.resolve():
        raise ValueError("Use a separate SPKD output file")
    count = 0
    f = NamedTemporaryFile(dir=out.parent, delete=False)
    tmp = Path(f.name)
    try:
        with f, get_context("spawn").Pool(workers) as pool:
            f.write(bytes(16))
            records = pool.imap(pack, best_lines(source, depth), chunksize=512)
            for record in islice(filter(None, records), limit):
                f.write(record)
                count += 1
                if count % 250000 == 0:
                    print(count, "positions", flush=True)
            if not count:
                raise ValueError("No quiet positions found")
            f.seek(0)
            f.write(struct.pack("<4sHHQ", b"SPKD", 1, 72, count))
        tmp.replace(out)
    finally:
        tmp.unlink(missing_ok=True)
    return count


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--depth", type=int, default=20)
    cli.add_argument("--limit", type=int)
    cli.add_argument("--workers", type=int, default=2)
    print("Packed", convert(**vars(cli.parse_args())))
