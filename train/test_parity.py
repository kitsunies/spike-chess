#!/usr/bin/env python3
"""Exact check of a packed engine against the integer reference in fast_train.py.
    python test_parity.py ENGINE_BINARY net.npz positions.spkd [N]
Feeds N random positions to the engine's `eval` command and compares with int_eval(), feature code included."""
import subprocess
import sys

import numpy as np
import torch

from fast_train import int_eval


def fen(r):
    g = [""] * 64
    for s, p in zip(r[:32], r[32:64]):
        if p < 12:
            g[s] = "PNBRQKpnbrqk"[p]
    rows = []
    for y in range(7, -1, -1):
        row, n = "", 0
        for c in g[y * 8:y * 8 + 8]:
            if c:
                row, n = row + (str(n) if n else "") + c, 0
            else:
                n += 1
        rows.append(row + (str(n) if n else ""))
    return "/".join(rows) + (" b" if r[65] else " w") + " - - 0 1"


def main():
    engine, net, data = sys.argv[1:4]
    n = int(sys.argv[4]) if len(sys.argv) > 4 else 2000
    m = np.memmap(data, np.uint8, "r", offset=16).reshape(-1, 72)
    raw = np.array(m[np.random.default_rng(7).integers(0, len(m), n)])
    want = int_eval(dict(np.load(net)), torch.from_numpy(raw))
    cmds = "".join(f"position fen {fen(r)}\neval\n" for r in raw) + "quit\n"
    err = subprocess.run(engine.split(), input=cmds, capture_output=True, text=True).stderr
    got = np.array([int(x.split()[2]) for x in err.splitlines() if x.startswith("static eval:")])
    assert len(got) == n, f"{len(got)} evals for {n} positions"
    bad = np.nonzero(got != want)[0]
    assert not len(bad), f"{len(bad)}/{n} differ, first: {fen(raw[bad[0]])} engine {got[bad[0]]} reference {want[bad[0]]}"
    print(f"parity OK: {n} positions identical, eval range {got.min()}..{got.max()}")


if __name__ == "__main__":
    main()
