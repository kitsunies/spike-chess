"""Stockfish-style filtering and rebalancing for SPKD v1 files, plus a label report.

Mirrors official-stockfish/nnue-pytorch data_loader skips that SPKD can express:
  - wld filter: for records with a known result (outcome byte <= 2), skip with
    probability 1 - P(result | eval) under Stockfish's win-rate model, so
    positions whose result contradicts the eval are dropped.
  - decided filter: keep |cp| >= --decided-score with probability --decided-accept.
  - piece-count rebalance: keep probability follows the pc_y spline (Stockfish
    defaults) relative to the observed piece-count histogram.
  - early-ply skip: byte 69 holds the game ply when the packer knows it (spkd_convert);
    0 means unknown and is never skipped. Hard skip below --early-ply, then linear
    acceptance up to --soft-ply. The win-rate model uses that ply, else 64.

    python filter_spkd.py in.spkd out.spkd          # filter + report
    python filter_spkd.py in.spkd --report-only     # labels/distributions only
    spkd_convert x.binpack - | python filter_spkd.py - out.spkd --pc-hist-from sample.spkd
"""
import argparse
from pathlib import Path

import numpy as np

from mix_spkd import HEADER, records

CHUNK = 4_000_000
PC_Y = (-0.2, 0.45, 1.0, 0.95, 0.75)  # nnue-pytorch config.py defaults


def pc_spline(y=PC_Y):
    """Desired relative frequency for piece counts 0..32 (Hermite spline, as in Stockfish)."""
    def slope(i):
        return y[1] - y[0] if i == 0 else y[4] - y[3] if i == 4 else (y[i + 1] - y[i - 1]) / 2
    out = np.empty(33)
    for x in range(33):
        i = min(x // 8, 3)
        t = (x - i * 8) / 8
        h = (2 * t**3 - 3 * t**2 + 1, t**3 - 2 * t**2 + t, -2 * t**3 + 3 * t**2, t**3 - t**2)
        out[x] = max(0.0, h[0] * y[i] + h[1] * slope(i) + h[2] * y[i + 1] + h[3] * slope(i + 1))
    return out


def result_prob(cp_white, outcome, ply=64):
    """Stockfish win_rate_model: probability of the recorded White-POV outcome given White-POV cp."""
    m = np.minimum(240, ply) / 64
    a = ((-3.68389304 * m + 30.07065921) * m - 60.52878723) * m + 149.53378557
    b = (((-2.0181857 * m + 15.85685038) * m - 29.83452023) * m + 47.59078827) * 1.5
    x = np.clip(cp_white, -2000, 2000)
    w = 1 / (1 + np.exp((a - x) / b))
    l = 1 / (1 + np.exp((a + x) / b))
    return np.select([outcome == 2, outcome == 0], [w, l], 1 - w - l)


def cp_of(r):
    return r[:, 70:72].copy().view("<i2")[:, 0].astype(np.float64)


def report(name, recs):
    n = len(recs)
    out = np.bincount(recs[:, 68], minlength=256)
    known = out[:3].sum()
    pcs = np.bincount(recs[:, 64], minlength=33)[:33]
    print(f"[{name}] {n:,} records")
    print(f"  outcome: B-win {out[0]:,}  draw {out[1]:,}  W-win {out[2]:,}  unknown(255) {out[255]:,}  other {n - known - out[255]:,}")
    if known and out[1] == known:
        print("  WARNING: every known outcome is a draw (old eval-only placeholder?)")
    if known:
        k = recs[recs[:, 68] <= 2]
        p = result_prob(cp_of(k), k[:, 68])
        print(f"  eval/result agreement: mean P(result|eval) {p.mean():.3f}, P<0.1 {np.mean(p < 0.1):.1%}")
    ply = recs[:, 69]
    if ply.any():
        print(f"  ply known {np.mean(ply > 0):.1%}, ply<18 {np.mean((ply > 0) & (ply < 18)):.1%}, median {np.median(ply[ply > 0]):.0f}")
    print(f"  |cp|>=1000: {np.mean(np.abs(cp_of(recs)) >= 1000):.1%}")
    print("  pieces:", " ".join(f"{i}:{c / n:.1%}" for i, c in enumerate(pcs) if c))


def keep_mask(recs, pc_keep, rng, decided_score, decided_accept, wld, early=0, soft=0):
    keep = rng.random(len(recs)) < pc_keep[np.minimum(recs[:, 64], 32)]
    ply = recs[:, 69].astype(np.float64)
    if early > 0 or soft > 0:
        accept = np.clip((ply - early) / max(soft - early, 1), 0, 1)  # hard skip below early
        keep &= (ply == 0) | (rng.random(len(recs)) < accept)
    cp = cp_of(recs)
    if decided_score > 0:
        keep &= (np.abs(cp) < decided_score) | (rng.random(len(recs)) < decided_accept)
    if wld:
        known = recs[:, 68] <= 2
        p = result_prob(cp, recs[:, 68], np.where(ply > 0, ply, 64))
        keep &= ~known | (rng.random(len(recs)) < p)
    return keep


def chunks(src):
    if src is not None:
        for i in range(0, len(src), CHUNK):
            yield np.asarray(src[i:i + CHUNK])
        return
    import sys
    while buf := sys.stdin.buffer.read(CHUNK * 72):
        while len(buf) % 72:  # pipe reads can stop mid-record
            more = sys.stdin.buffer.read(72 - len(buf) % 72)
            if not more:
                raise ValueError("truncated record on stdin")
            buf += more
        yield np.frombuffer(buf, np.uint8).reshape(-1, 72)


def main():
    cli = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    cli.add_argument("input", help="SPKD file, or - for headerless records on stdin")
    cli.add_argument("output", type=Path, nargs="?")
    cli.add_argument("--report-only", action="store_true")
    cli.add_argument("--decided-score", type=int, default=1000)
    cli.add_argument("--decided-accept", type=float, default=0.3)
    cli.add_argument("--early-ply", type=int, default=18, help="hard skip below this ply (Stockfish: 18)")
    cli.add_argument("--soft-ply", type=int, default=32, help="linear acceptance up to this ply (Stockfish: 32)")
    cli.add_argument("--no-wld", action="store_true", help="disable the eval/result consistency skip")
    cli.add_argument("--no-pc-balance", action="store_true")
    cli.add_argument("--pc-hist-from", type=Path, help="SPKD sample for the piece-count histogram (needed for -)")
    cli.add_argument("--seed", type=int, default=20261220)
    a = cli.parse_args()
    stream = a.input == "-"
    if stream:
        if a.report_only or not a.pc_hist_from:
            cli.error("stdin input needs an output path and --pc-hist-from")
        src = None
        hist_src = records(a.pc_hist_from)
    else:
        src = hist_src = records(Path(a.input))
        report(Path(a.input).name, src)
        if a.report_only:
            return
    if a.output is None or (not stream and a.output.resolve() == Path(a.input).resolve()):
        cli.error("give a separate output path")
    hist = np.bincount(hist_src[:, 64], minlength=33)[:33].astype(np.float64)
    if a.no_pc_balance:
        pc_keep = np.ones(33)
    else:
        want = pc_spline()
        ratio = np.divide(want / want.sum(), hist / hist.sum(), out=np.zeros(33), where=hist > 0)
        # Normalise on bins holding >= 1% of the data so a rare bin cannot starve the rest.
        pc_keep = np.minimum(1.0, ratio / ratio[hist >= 0.01 * hist.sum()].max())
    rng = np.random.default_rng(a.seed)
    kept = 0
    with a.output.open("xb") as f:
        f.write(HEADER.pack(b"SPKD", 1, 72, 0))
        for chunk in chunks(src):
            sel = chunk[keep_mask(chunk, pc_keep, rng, a.decided_score, a.decided_accept, not a.no_wld,
                                         a.early_ply, a.soft_ply)]
            sel.tofile(f)
            kept += len(sel)
        f.seek(0)
        f.write(HEADER.pack(b"SPKD", 1, 72, kept))
    report(a.output.name, records(a.output))


if __name__ == "__main__":
    main()
