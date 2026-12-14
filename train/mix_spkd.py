"""Mix a quiet Lichess pack with equal-sized blocks from Spike self-play.

For M12 use the 3M quiet pack, full298m.bin, --val-split 0.05 and --wdl 0.
The trainer holds out a suffix, so put equal numbers of both sources there.
"""
import argparse
from pathlib import Path
import struct

import numpy as np


HEADER = struct.Struct("<4sHHQ")
BLOCK = 10_000


def records(path):
    with path.open("rb") as f:
        magic, version, width, count = HEADER.unpack(f.read(HEADER.size))
    if (magic, version, width) != (b"SPKD", 1, 72) or path.stat().st_size != HEADER.size + count * width:
        raise ValueError(f"Expected a raw SPKD v1 file: {path}")
    return np.memmap(path, dtype=np.uint8, mode="r", offset=HEADER.size, shape=(count, width))


def mix(quiet, replay, output, seed, val_split):
    if output.resolve() in (quiet.resolve(), replay.resolve()):
        raise ValueError("Output must be separate from both inputs")
    external = records(quiet)
    own = records(replay)
    n = len(external)
    held = int(val_split * n)
    if n % BLOCK or len(own) < n or not 500 <= held < n:
        raise ValueError("Choose a multiple of 10,000 within the replay corpus and a valid split")
    rng = np.random.default_rng(seed)
    chunks = sorted(rng.choice(len(own) // BLOCK, n // BLOCK, replace=False))
    with output.open("xb") as f:
        f.write(HEADER.pack(b"SPKD", 1, 72, n * 2))
        for start, end in ((0, n - held), (n - held, n)):
            for offset in range(start // BLOCK, (end + BLOCK - 1) // BLOCK):
                base = int(chunks[offset]) * BLOCK
                lo = max(0, start - offset * BLOCK)
                hi = min(BLOCK, end - offset * BLOCK)
                own[base + lo:base + hi].tofile(f)
            external[start:end].tofile(f)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("quiet", type=Path)
    cli.add_argument("replay", type=Path)
    cli.add_argument("output", type=Path)
    cli.add_argument("--seed", type=int, default=20261214)
    cli.add_argument("--val-split", type=float, default=0.05)
    mix(**vars(cli.parse_args()))
