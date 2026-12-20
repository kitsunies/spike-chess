"""Run python3 -m unittest discover -s train -p test_pack_lichess.py."""
import struct
import tempfile
import unittest
from pathlib import Path

import chess
import pyarrow as pa
import pyarrow.parquet as pq

from pack_lichess import convert, pack


class LichessTest(unittest.TestCase):
    def test_uci_filters(self):
        self.assertIsNone(pack((chess.STARTING_FEN, 18, "e2e5")))
        self.assertIsNone(pack(("7k/8/8/8/8/8/7p/K6R w - -", 50, "h1h2")))
        self.assertIsNone(pack(("7k/8/8/8/8/8/8/K5R1 w - -", 50, "g1g8")))
        self.assertIsNone(pack(("7k/P7/8/8/8/8/8/K7 w - -", 50, "a7a8q")))

    def test_deepest_line_and_white_pov(self):
        board = chess.Board()
        board.push_uci("e2e4")
        black = board.fen()
        board.push_uci("c7c5")
        rows = [
            (chess.STARTING_FEN, 19, 30, "e2e4"),
            (black, 22, 50, "b8c6"),
            (black, 24, -91, "c7c5 g1f3"),
            (black, 24, -80, "e7e5"),
            (board.fen(), 24, None, "g1f3"),
            (board.fen(), 22, 80, "d2d4"),
        ]
        with tempfile.TemporaryDirectory() as d:
            source, out = Path(d) / "rows.parquet", Path(d) / "test.bin"
            pq.write_table(pa.table(dict(zip(("fen", "depth", "cp", "line"), zip(*rows)))),
                           source, row_group_size=2)
            self.assertEqual(convert(source, out, depth=20, limit=None, workers=1), 1)
            data = out.read_bytes()
        self.assertEqual(len(data), 16 + 72)
        self.assertEqual(struct.unpack_from("<4sHHQ", data), (b"SPKD", 1, 72, 1))
        self.assertEqual(struct.unpack_from("<6Bh", data, 80), (32, 1, 4, 60, 255, 0, -91))
        pieces = dict(zip(data[16:48], data[48:80]))
        self.assertEqual((pieces[4], pieces[60], pieces[28], pieces[50]), (5, 11, 0, 6))
