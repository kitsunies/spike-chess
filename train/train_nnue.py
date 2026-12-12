#!/usr/bin/env python3
"""
GPU trainer for Spike's Perspective Quantized NNUE: (768 -> 256)x2 -> 1 with SCReLU.

Expected training data format (plain text, one position per line):
    <FEN> | <eval_cp_white_pov> | <wdl_white_pov>
where wdl_white_pov is 1.0 (white win), 0.5 (draw), 0.0 (black win).

Usage on a rented CUDA GPU (e.g. RTX 4090 / A100):
    pip install torch numpy
    python3 train/train_nnue.py --data train/data/positions.txt --out spike.nnue --epochs 20
"""

import argparse
import struct
import numpy as np
import torch
import torch.nn as nn
from torch.utils.data import Dataset, DataLoader

INPUT_SIZE = 768
HIDDEN_SIZE = 256
QA = 255
QB = 64
SCALE = 400.0

PIECE_MAP = {
    "P": (0, 0), "N": (0, 1), "B": (0, 2), "R": (0, 3), "Q": (0, 4), "K": (0, 5),
    "p": (1, 0), "n": (1, 1), "b": (1, 2), "r": (1, 3), "q": (1, 4), "k": (1, 5),
}


def fen_to_features(fen: str):
    parts = fen.split()
    board_str, stm_str = parts[0], parts[1]
    stm = 0 if stm_str == "w" else 1
    w_feats, b_feats = [], []
    rank, file = 7, 0
    for ch in board_str:
        if ch == "/":
            rank -= 1
            file = 0
        elif ch.isdigit():
            file += int(ch)
        else:
            c, p = PIECE_MAP[ch]
            sq = rank * 8 + file
            # White perspective
            w_rel_c = 0 if c == 0 else 1
            w_feats.append(w_rel_c * 384 + p * 64 + sq)
            # Black perspective
            b_rel_c = 0 if c == 1 else 1
            b_feats.append(b_rel_c * 384 + p * 64 + (sq ^ 56))
            file += 1
    return stm, w_feats, b_feats


class ChessDataset(Dataset):
    def __init__(self, path: str, max_samples: int = 0):
        self.samples = []
        with open(path, "r") as f:
            for i, line in enumerate(f):
                if max_samples and i >= max_samples:
                    break
                parts = [p.strip() for p in line.split("|")]
                if len(parts) < 3:
                    continue
                stm, wf, bf = fen_to_features(parts[0])
                cp = float(parts[1])
                wdl = float(parts[2])
                if stm == 1:
                    cp = -cp
                    wdl = 1.0 - wdl
                self.samples.append((stm, wf, bf, cp, wdl))

    def __len__(self):
        return len(self.samples)

    def __getitem__(self, idx):
        stm, wf, bf, cp, wdl = self.samples[idx]
        us = np.zeros(INPUT_SIZE, dtype=np.float32)
        them = np.zeros(INPUT_SIZE, dtype=np.float32)
        if stm == 0:
            us[wf] = 1.0
            them[bf] = 1.0
        else:
            us[bf] = 1.0
            them[wf] = 1.0
        target = 0.5 * torch.sigmoid(torch.tensor(cp / SCALE)) + 0.5 * wdl
        return torch.from_numpy(us), torch.from_numpy(them), target.float()


class SpikeNNUE(nn.Module):
    def __init__(self):
        super().__init__()
        self.ft = nn.Linear(INPUT_SIZE, HIDDEN_SIZE)
        self.out = nn.Linear(HIDDEN_SIZE * 2, 1)

    def forward(self, us, them):
        us_h = torch.clamp(self.ft(us), 0.0, 1.0).pow(2)
        them_h = torch.clamp(self.ft(them), 0.0, 1.0).pow(2)
        h = torch.cat([us_h, them_h], dim=1)
        return torch.sigmoid(self.out(h).squeeze(-1))


def export_quantized(model: SpikeNNUE, out_path: str):
    ft_w = (model.ft.weight.detach().cpu().numpy().T * QA).round().clip(-32767, 32767).astype("<i2")
    ft_b = (model.ft.bias.detach().cpu().numpy() * QA).round().clip(-32767, 32767).astype("<i2")
    out_w = (model.out.weight.detach().cpu().numpy().reshape(2, HIDDEN_SIZE) * QB).round().clip(-32767, 32767).astype("<i2")
    out_b = int(round(float(model.out.bias.detach().cpu().item()) * QA * QB))
    out_b = max(-32767, min(32767, out_b))

    with open(out_path, "wb") as f:
        f.write(ft_w.tobytes())
        f.write(ft_b.tobytes())
        f.write(out_w.tobytes())
        f.write(struct.pack("<h", out_b))
    print(f"Exported quantized NNUE to {out_path}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", required=True)
    ap.add_argument("--out", default="spike.nnue")
    ap.add_argument("--epochs", type=int, default=20)
    ap.add_argument("--batch-size", type=int, default=4096)
    ap.add_argument("--lr", type=float, default=1e-3)
    ap.add_argument("--max-samples", type=int, default=0)
    args = ap.parse_args()

    device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    print(f"Training Spike NNUE on {device}...")

    ds = ChessDataset(args.data, args.max_samples)
    dl = DataLoader(ds, batch_size=args.batch_size, shuffle=True, num_workers=4, pin_memory=True)

    model = SpikeNNUE().to(device)
    opt = torch.optim.AdamW(model.parameters(), lr=args.lr, weight_decay=1e-4)
    sched = torch.optim.lr_scheduler.CosineAnnealingLR(opt, T_max=args.epochs)

    for epoch in range(1, args.epochs + 1):
        total_loss = 0.0
        for us, them, target in dl:
            us, them, target = us.to(device), them.to(device), target.to(device)
            pred = model(us, them)
            loss = ((pred - target) ** 2).mean()
            opt.zero_grad()
            loss.backward()
            opt.step()
            # Keep weights in quantizable range
            with torch.no_grad():
                model.ft.weight.clamp_(-1.98, 1.98)
                model.out.weight.clamp_(-1.98, 1.98)
            total_loss += loss.item()
        sched.step()
        print(f"Epoch {epoch:02d}/{args.epochs} | MSE loss: {total_loss / len(dl):.6f}")

    export_quantized(model, args.out)


if __name__ == "__main__":
    main()
