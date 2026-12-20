import tempfile
import unittest
from pathlib import Path

import numpy as np

import filter_spkd as fs
from mix_spkd import HEADER, records


def recs(n, outcome, cp, pieces=24):
    r = np.zeros((n, 72), np.uint8)
    r[:, 64] = pieces
    r[:, 68] = outcome
    r[:, 70:72] = np.full(n, cp, "<i2").view(np.uint8).reshape(n, 2)
    return r


class FilterTest(unittest.TestCase):
    def test_spline_hits_knots(self):
        s = fs.pc_spline()
        np.testing.assert_allclose(s[[8, 16, 24, 32]], fs.PC_Y[1:])
        self.assertEqual(s[0], 0.0)  # y0 is negative, clamped

    def test_result_prob_is_a_distribution(self):
        cp = np.array([-800.0, 0.0, 800.0])
        total = sum(fs.result_prob(cp, np.full(3, o)) for o in (0, 1, 2))
        np.testing.assert_allclose(total, 1.0)
        self.assertGreater(fs.result_prob(np.array([800.0]), np.array([2]))[0], 0.9)

    def test_wld_drops_contradictions_and_keeps_unknown(self):
        rng = np.random.default_rng(0)
        keep = np.ones(33)
        contra = fs.keep_mask(recs(2000, 0, 800), keep, rng, 0, 1, True)   # W +8 but Black won
        agree = fs.keep_mask(recs(2000, 2, 800), keep, rng, 0, 1, True)
        unknown = fs.keep_mask(recs(2000, 255, 800), keep, rng, 0, 1, True)
        self.assertLess(contra.mean(), 0.05)
        self.assertGreater(agree.mean(), 0.9)
        self.assertTrue(unknown.all())

    def test_early_ply_skip_ignores_unknown(self):
        r = recs(3000, 255, 0)
        r[:1000, 69] = 10   # hard skip
        r[1000:2000, 69] = 0  # unknown: keep
        r[2000:, 69] = 40   # past soft window: keep
        keep = fs.keep_mask(r, np.ones(33), np.random.default_rng(2), 0, 1, False, 18, 32)
        self.assertFalse(keep[:1000].any())
        self.assertTrue(keep[1000:].all())

    def test_hard_ply_skip_without_soft_window(self):
        r = recs(100, 255, 0)
        r[:, 69] = 30
        self.assertFalse(fs.keep_mask(r, np.ones(33), np.random.default_rng(3), 0, 1, False, 40, 32).any())

    def test_decided_skip(self):
        keep = fs.keep_mask(recs(4000, 255, 1500), np.ones(33), np.random.default_rng(1), 1000, 0.3, False)
        self.assertAlmostEqual(keep.mean(), 0.3, delta=0.05)

    def test_file_roundtrip_header_count(self):
        data = np.concatenate([recs(500, 255, 50, 30), recs(500, 1, -50, 12)])
        with tempfile.TemporaryDirectory() as d:
            src, dst = Path(d, "in.spkd"), Path(d, "out.spkd")
            with src.open("wb") as f:
                f.write(HEADER.pack(b"SPKD", 1, 72, len(data)))
                data.tofile(f)
            import sys
            sys.argv = ["filter_spkd.py", str(src), str(dst)]
            fs.main()
            out = records(dst)
            self.assertTrue(0 < len(out) < len(data))


class DecodeMaskTest(unittest.TestCase):
    def test_unknown_outcome_trains_on_eval_only(self):
        try:
            import torch
            import train_spk2_gpu as tr
        except ImportError:
            self.skipTest("torch not installed")
        r = np.concatenate([recs(1, 255, 200), recs(1, 1, 200)])
        r[:, 0:32] = 0
        r[:, 32:64] = 255
        r[:, 66], r[:, 67] = 4, 60
        kb = mir = torch.zeros(64, dtype=torch.int64)
        *_, tgt = tr.decode_spkd_batch(torch.from_numpy(r), kb, mir, 0, 0.5)
        eval_only = torch.sigmoid(torch.tensor(200 / tr.SCALE)).item()
        self.assertAlmostEqual(tgt[0].item(), eval_only, places=5)
        self.assertAlmostEqual(tgt[1].item(), 0.5 * eval_only + 0.25, places=5)


if __name__ == "__main__":
    unittest.main()
