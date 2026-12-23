#!/usr/bin/env python3
"""Trains the net of cpp/spike_64k.cpp on the GPU, ten times faster than train_micro_nnue.py.

Records are read in random blocks, shuffled and decoded on the GPU. Architecture:
  a = clamp(W^T x + b, 0, 1)^2 for both perspectives, d = 144 attack, mobility, king and pawn counts (see counts)
  h = clamp(a.L1 + d.D1 + c1, 0, 1), z = clamp((h, h^2).L2 + c2, 0, 1)
  logit = a.Wo[ob] + d.Do[ob] + h.V[ob] + h^2.V2[ob] + z.V3[ob] + bo[ob]

The size of the packed net is part of the objective: --kb steers it to a target. During the last part of the run the weights
are frozen one by one on their integer grids (see Snap).

    python fast_train.py --data f0.spkd f1.spkd "uho.spkd*2" --samples 2.6e10 --rate 8e-6 --kb 22 --out net.pt --npz net.npz
"""
import argparse
import json
import math
import os
import queue
import threading
import time

import numpy as np
import torch
import torch.nn as nn

REC = 72
F1 = 0x0101010101010101
M64 = (1 << 64) - 1


def s64(x):
    x &= M64
    return x - (1 << 64) if x >> 63 else x


# ---------------------------------------------------------------- bitboards on the GPU (int64, two's complement)
def shr(x, n):
    return (x >> n) & s64(M64 >> n)


def shl(x, n):
    return x << n


NOT_A, NOT_H = s64(~F1), s64(~(F1 << 7))
STEPS = {  # direction: (shift, mask applied after the shift)
    "n": (8, -1), "s": (-8, -1), "e": (1, NOT_A), "w": (-1, NOT_H),
    "ne": (9, NOT_A), "nw": (7, NOT_H), "se": (-7, NOT_A), "sw": (-9, NOT_H)}


def step(x, d):
    n, m = STEPS[d]
    return (shl(x, n) if n > 0 else shr(x, -n)) & m


def rays(x, empty, dirs):
    out = torch.zeros_like(x)
    for d in dirs:
        g = step(x, d)
        a = g
        for _ in range(6):
            g = step(g & empty, d)
            a = a | g
        out |= a
    return out


def knights(x):
    a, b = step(x, "e") | step(x, "w"), step(step(x, "e"), "e") | step(step(x, "w"), "w")
    return shl(a, 16) | shr(a, 16) | shl(b, 8) | shr(b, 8)


def kings(x):
    a = x | step(x, "e") | step(x, "w")
    return (a | shl(a, 8) | shr(a, 8)) & ~x


def pop(x):
    x = x - ((x >> 1) & 0x5555555555555555)
    x = (x & 0x3333333333333333) + ((x >> 2) & 0x3333333333333333)
    x = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0F
    return ((x * F1) >> 56) & 127


def boards(raw):
    """[B, 12] bitboards from the point of view of the side to move: us P..K then them P..K, ranks flipped for Black."""
    sq, pc, side = raw[:, :32].long(), raw[:, 32:64].long(), raw[:, 65:66].long()
    ok = pc < 12
    p = torch.where(ok, pc, 12)
    p = torch.where(ok & (side == 1), (p + 6) % 12, p)
    bit = torch.ones_like(sq) << (sq ^ (side * 56))
    return torch.zeros(len(raw), 13, dtype=torch.int64, device=raw.device).scatter_add_(1, p, bit)[:, :12]


def fill(x, d):
    for _ in range(6):
        x = x | step(x, d)
    return x | step(x, d)


ND = 72


def counts(raw):
    """[B, 2 * ND] small counts the net cannot derive itself, side to move first. dfeat() in the engine computes the same."""
    bb = boards(raw)
    occ = bb.sum(1)
    empty = ~occ
    DI, OR = ("ne", "nw", "se", "sw"), ("n", "s", "e", "w")
    att = []
    for c, up in ((0, "n"), (6, "s")):
        P, N, B, R, Q, K = (bb[:, c + i] for i in range(6))
        att.append((step(P, up + "e") | step(P, up + "w"), knights(N), rays(B, empty, DI), rays(R, empty, OR), rays(Q, empty, DI) | rays(Q, empty, OR), kings(K)))
    AL = [a[0] | a[1] | a[2] | a[3] | a[4] | a[5] for a in att]
    out = []
    for c, up, dn in ((0, "n", "s"), (1, "s", "n")):
        A, X, own, op = att[c], att[1 - c], bb[:, c * 6:c * 6 + 6], bb[:, 6 - c * 6:12 - c * 6]
        P, B, R, K, eP, eK = own[:, 0], own[:, 2], own[:, 3], own[:, 5], op[:, 0], op[:, 5]
        nk, room = ~AL[1 - c], ~(own.sum(1) | X[0])
        rk = [s64(0xFF << (8 * (r if c == 0 else 7 - r))) for r in range(8)]
        # mobility: squares no pawn guards, for rook and queen also those no cheaper piece guards
        o = [pop(A[t] & room) for t in range(1, 5)]
        o += [pop(A[3] & room & ~(X[1] | X[2])), pop(A[4] & room & ~(X[1] | X[2] | X[3]))]
        o += [pop(A[a] & op[:, v]) for a in range(4) for v in range(1, 5) if a != v]  # who attacks what
        o += [pop(AL[c] & nk & op[:, v]) for v in range(3)]                           # undefended
        # pressure on the king: its ring, the ring twice attacked, safe checks
        two, seen = torch.zeros_like(occ), torch.zeros_like(occ)
        for x in A:
            two, seen = two | seen & x, seen | x
        ring, kb, kr = kings(eK), rays(eK, empty, DI), rays(eK, empty, OR)
        o += [pop(A[4] & ring), pop(two & ~X[0] & ring), pop(A[1] & knights(eK) & nk), pop(A[3] & kr & nk), pop(A[4] & (kb | kr) & nk)]
        # pawns
        passed = P & ~fill(step(eP, dn) | step(eP, dn + "e") | step(eP, dn + "w"), dn)
        front, files, ef = step(passed, up), fill(fill(P, "n"), "s"), fill(fill(eP, "n"), "s")
        o += [pop(passed & rk[r]) for r in (3, 4, 5)] + [pop(front & occ)]
        o += [pop(P & ~(step(files, "e") | step(files, "w"))), pop(P & fill(step(P, up), up)), pop(P & A[0]), pop(P & step(P, "e"))]
        o += [pop(R & ~files & ~ef), pop(R & ~files & ef), (pop(B) >= 2).long()]
        push = step(P, up) & empty & ~X[0]
        o += [pop((step(push, up + "e") | step(push, up + "w")) & (op[:, 1] | op[:, 2] | op[:, 3] | op[:, 4])), pop(step(P, up) & occ)]
        for z in (K, eK):  # king distance, at most 5, to the squares in front of our passed pawns
            s = torch.zeros_like(occ)
            for _ in range(5):
                s += pop(front & ~z)
                z = z | kings(z)
            o.append(s)
        lt = s64(0x55AA55AA55AA55AA)
        o.append(torch.where(pop(B & lt) > 0, pop(P & lt), 0) + torch.where(pop(B & ~lt) > 0, pop(P & ~lt), 0))  # pawns on our bishops' colour
        o += [pop(own[:, v]) for v in range(5)]
        # king shelter and pressure, weak squares, outposts, more on passed pawns, pins
        ALo = AL[1 - c]
        twoo, seeno = torch.zeros_like(occ), torch.zeros_like(occ)
        for x in X:
            twoo, seeno = twoo | seeno & x, seeno | x
        row = K | step(K, "e") | step(K, "w")
        z1 = step(row, up)
        z2 = z1 | step(z1, up)
        z4 = z2 | step(step(z2, up), up)
        kf = fill(fill(row, "n"), "s")
        r1 = s64(0xFF)
        opn = op[:, 1] | op[:, 2] | op[:, 3] | op[:, 4]
        espan = fill(step(eP, dn + "e") | step(eP, dn + "w"), dn)
        ospan = fill(step(P, up + "e") | step(P, up + "w"), up)
        mid = s64(sum(0xFF << (8 * (r if c == 0 else 7 - r)) for r in (3, 4, 5)))
        ctr = s64(sum(0x3C << (8 * (r if c == 0 else 7 - r)) for r in (1, 2, 3)))
        lt_ = s64(0x55AA55AA55AA55AA)
        b1 = (kb | kr) & op.sum(1)
        em2 = empty | b1
        kb2, kr2 = rays(eK, em2, DI) & ~kb, rays(eK, em2, OR) & ~kr
        minor = own[:, 1] | B
        o += [pop(P & z2), pop(eP & z4), pop(kf & ~files & r1), pop(kf & ~ef & r1),
              pop(A[1] & ring), pop(A[2] & ring), pop(A[3] & ring), pop(A[2] & kb & nk),
              pop(AL[c] & ring & ~(X[0] | X[1] | X[2] | X[3])), pop(A[5] & ~own.sum(1) & nk), pop(A[5] & op.sum(1) & nk), pop(AL[c] & opn & ~X[0]),
              pop(minor & A[0] & mid & ~espan), pop(ctr & ~X[0] & ~P), pop(step(P, up) & X[0] & ~ospan), pop(passed & A[0]),
              pop(passed & ~fill(step(occ, dn), dn)), pop(front & ALo), pop(R & fill(step(passed, dn), dn)), pop((B | own[:, 4]) & kb2) + pop((R | own[:, 4]) & kr2),
              pop(B & lt_), pop(B & ~lt_), pop(minor & step(P, dn)), pop(AL[c] & ALo & ~X[0] & ~twoo)]
        out += o
    return torch.stack(out, 1)


# ---------------------------------------------------------------- data
class Loader:
    """Random blocks from memory-mapped SPKD files, handed over as shuffled GPU tensors."""

    def __init__(self, files, dev, chunk, val, seed):
        mult = [float(f.split("*")[1]) if "*" in f else 1.0 for f in files]
        files = [f.split("*")[0] for f in files]
        self.maps = [np.memmap(f, np.uint8, "r", offset=16)[: (os.path.getsize(f) - 16) // REC * REC].reshape(-1, REC) for f in files]
        self.n = sum(len(m) for m in self.maps)
        self.dev, self.chunk, self.blk = dev, chunk, 1 << 16
        self.val_hi = [int(len(m) * val) // self.blk * self.blk if len(m) * val > 2 * self.blk else 0 for m in self.maps]  # the head of each file is validation
        self.w = np.array([(len(m) - v) * k for m, v, k in zip(self.maps, self.val_hi, mult)], float)
        self.w /= self.w.sum()
        self.q, self.free, self.files = queue.Queue(), queue.Queue(), files
        for _ in range(4):  # fixed pool, recycled through done(): fresh pinned buffers pile up in host memory
            self.free.put(torch.empty((chunk, REC), dtype=torch.uint8, pin_memory=dev.type == "cuda"))
        for i in range(3):
            threading.Thread(target=self.feed, args=(np.random.default_rng(seed * 1000 + i),), daemon=True).start()

    def val(self, n):
        k = max(1, n // len(self.maps))
        out = []
        for m, hi in zip(self.maps, self.val_hi):
            if hi <= self.blk:  # too small for a validation part
                continue
            k_ = min(k, hi - self.blk)
            out.append(np.array(m[np.linspace(0, hi - self.blk - 1, k_).astype(np.int64)]))  # one block of guard before training data
        return torch.from_numpy(np.concatenate(out)).to(self.dev)

    def feed(self, rng):
        fh = [open(f, "rb", buffering=0) for f in self.files]  # explicit reads: page faults on a memmap are far slower
        while True:
            buf = self.free.get()
            mv = memoryview(buf.numpy()).cast("B")
            for i in range(0, self.chunk, self.blk):
                f = rng.choice(len(fh), p=self.w)
                fh[f].seek(16 + REC * int(rng.integers(self.val_hi[f], len(self.maps[f]) - self.blk)))
                fh[f].readinto(mv[i * REC:(i + self.blk) * REC])
            self.q.put(buf)

    def next(self):
        buf = self.q.get()
        raw = buf.to(self.dev)  # blocking copy, so the buffer can be reused at once
        self.free.put(buf)
        return raw


def decode(raw, wdl):
    side, sq, pc = raw[:, 65:66].long(), raw[:, :32].long(), raw[:, 32:64].long()
    wk, bk = raw[:, 66:67].long(), raw[:, 67:68].long()
    ok = pc < 12
    col, typ = (pc >= 6).long(), pc % 6
    idx = []
    for persp in (side, 1 - side):
        k = torch.where(persp == 0, wk, bk)
        x = (persp * 56) ^ torch.where((k & 7) >= 4, 7, 0)
        idx.append(torch.where(ok, (col != persp) * 384 + typ * 64 + (sq ^ x), 768))
    ob = ((raw[:, 64].long() - 2).clamp(min=0) >> 2).clamp(max=7)
    cp = raw[:, 70].int() | (raw[:, 71].int() << 8)
    cp = torch.where(cp >= 32768, cp - 65536, cp).float()
    r = raw[:, 68].float()
    known = r <= 2
    s = side[:, 0] == 0
    t = torch.sigmoid(torch.where(s, cp, -cp) / 400)
    res = torch.where(s, r, 2 - r) * 0.5
    t = torch.where(known, (1 - wdl) * t + wdl * res, t)
    return idx[0], idx[1], ob, t


# ---------------------------------------------------------------- model
def ste(x, q, lim):
    return x + ((x * q).round().clamp(-lim, lim) / q - x).detach()


BIG = torch.bfloat16 if torch.cuda.is_available() and torch.cuda.is_bf16_supported(including_emulation=False) else torch.float32


class MM(torch.autograd.Function):
    """x @ W with the weight gradient computed in bf16: far faster, and its rounding is nothing next to batch noise."""

    @staticmethod
    def forward(ctx, x, W, low):
        ctx.save_for_backward(x, W)
        return (x.to(BIG) @ W.to(BIG)).float() if low else x @ W

    @staticmethod
    def backward(ctx, g):
        x, W = ctx.saved_tensors
        gx = g @ W.T if ctx.needs_input_grad[0] else None
        return gx, (x.to(BIG).T @ g.to(BIG)).float() if ctx.needs_input_grad[1] else None, None


mm = MM.apply


class Net(nn.Module):
    def __init__(s, H, M, L):
        super().__init__()
        s.H, s.M, D = H, M, 2 * ND
        s.ft = nn.Parameter(torch.randn(768, H) * 0.08)
        s.fb = nn.Parameter(torch.zeros(H))
        s.ow = nn.Parameter(torch.randn(8, 2 * H) * 0.05)
        s.ob = nn.Parameter(torch.zeros(8))
        s.do = nn.Parameter(torch.zeros(8, D))
        s.l1 = nn.Parameter(torch.randn(2 * H, M) * 0.05)
        s.d1 = nn.Parameter(torch.randn(D, M) * 0.02)
        s.lb = nn.Parameter(torch.full((M,), 0.25))
        s.l2 = nn.Parameter(torch.randn(2 * M, L) * 0.1)
        s.b2 = nn.Parameter(torch.full((L,), 0.25))
        s.v, s.v2, s.v3 = (nn.Parameter(torch.zeros(8, n)) for n in (M, M, L))

    def forward(s, u, t, ob, d, qat):
        q = ste if qat else lambda x, *_: x
        W = q(s.ft, 32, 512)
        W = torch.cat((W, W.new_zeros(1, s.H)))  # row 768 is "no piece"

        def acc(i):  # weights are multiples of 1/32, so the bf16 sums stay exact up to 8.0 and everything above 1.0 is clamped
            return (mm(torch.zeros(len(i), 769, device=i.device, dtype=BIG).scatter_(1, i, 1.0), W, True) + q(s.fb, 32, 512)).clamp(0, 1)
        a, d = torch.cat((acc(u), acc(t)), 1) ** 2, d / 8
        h = (mm(q(a, 128, 128), q(s.l1, 32, 127), False) + mm(d, q(s.d1, 32, 127), False) + q(s.lb, 512, 32767)).clamp(0, 1)  # 8-bit activations
        h = torch.cat((h, h * h), 1)
        z = (mm(h, q(s.l2, 64, 255), False) + q(s.b2, 512, 32767)).clamp(0, 1)
        # all 8 buckets, one is gathered at the end: indexing ow[ob] has a slow backward
        y = sum(mm(x, q(w, 64, 255).T, False) for x, w in ((a, s.ow), (d, s.do), (h, torch.cat((s.v, s.v2), 1)), (z, s.v3))) + s.ob
        return y.gather(1, ob[:, None])[:, 0]

    def rate(s):
        """Packed size in KB, up to a constant. tools/pack_64k.py codes a feature weight as its distance from what its neighbours
        predict and adapts to the local scale, so a value x costs about 2 log2(1 + |x|) bits, a hidden-layer weight 1.6 of those."""
        W, bits = s.ft.view(12, 8, 8, -1), lambda x: torch.log2(1 + 32 * x.abs()).sum()
        r = 2 * (bits(W[:, 1:, 1:] - (W[:, 1:, :-1] + W[:, :-1, 1:]) / 2) + bits(W[:, 0, 1:] - W[:, 0, :-1]) + bits(W[:, 1:, 0] - W[:, :-1, 0]))
        return (r + 1.6 * (bits(s.l1) + bits(s.d1) + bits(s.l2))) / 6966

    @torch.no_grad()
    def clip(s):
        for x in (s.ow, s.v, s.v2, s.v3, s.l2):
            x.clamp_(-255 / 64, 255 / 64)
        s.l1.clamp_(-127 / 32, 127 / 32)
        g = s.l1.view(-1, 16, 2, s.M)  # the engine adds up inputs 2n and 2n + 1 of every 32 in 16 bits: each sign may reach 255/32
        g *= (7.5 / torch.maximum(g.clamp(min=0).sum((0, 2), True), -g.clamp(max=0).sum((0, 2), True)).clamp(min=1e-6)).clamp(max=1)


class Snap:
    """Moves the weights onto their integer grids a few at a time, always those that happen to be closest to a grid point.
    The others keep training with exact gradients and absorb the error, which beats fake-quantizing everything at once."""
    GRID = {"ft": (32, 512), "fb": (32, 512), "l1": (32, 127), "d1": (32, 127), "ow": (64, 255), "do": (64, 255), "v": (64, 255),
            "v2": (64, 255), "v3": (64, 255), "l2": (64, 255), "b2": (512, 32767)}

    def __init__(s, net):
        s.w = [(p, *s.GRID[n]) for n, p in net.named_parameters() if n in s.GRID]
        s.fixed = [torch.zeros_like(p, dtype=torch.bool) for p, *_ in s.w]
        s.val = [torch.zeros_like(p) for p, *_ in s.w]
        s.k = 0

    @torch.no_grad()
    def advance(s, t):
        s.k += 1
        if t < 1 and s.k % 16:
            return
        for (p, q, lim), fx, v in zip(s.w, s.fixed, s.val):
            need = int(round((1 - (1 - t) ** 1.5) * p.numel())) - int(fx.sum())
            if need > 0:
                g = (p * q).round().clamp(-lim, lim) / q
                far = torch.where(fx, 9e9, (p - g).abs()).flatten()
                i = far.topk(need, largest=False).indices
                v.view(-1)[i] = g.view(-1)[i]
                fx.view(-1)[i] = True
        s.hold()

    @torch.no_grad()
    def hold(s):
        for (p, *_), fx, v in zip(s.w, s.fixed, s.val):
            p.copy_(torch.where(fx, v, p))


@torch.no_grad()
def quantize(net):
    """Integer weights exactly as the engine uses them. Units: ft/fb/l1/d1 1/32, lb 1/512, ow/do/v 1/64, ob 1/8192."""
    r = lambda x, q, lim: (x.detach().cpu().double() * q).round().clamp(-lim, lim).numpy().astype(np.int32)
    ft = r(net.ft, 32, 512).reshape(2, 6, 64, -1)
    sq = np.arange(64)
    ft[:, 0, (sq < 8) | (sq >= 56)] = 0  # pawns never stand there
    ft[0, 5, sq % 8 >= 4] = 0            # own king is mirrored to files a-d
    return {"l2": r(net.l2, 64, 255), "b2": r(net.b2, 512, 32767),
            "v2": r(net.v2, 64, 255), "v3": r(net.v3, 64, 255), "ft": ft.reshape(768, -1), "fb": r(net.fb, 32, 512), "ow": r(net.ow, 64, 255), "do": r(net.do, 64, 255), "v": r(net.v, 64, 255),
            "ob": r(net.ob, 8192, 1 << 20), "l1": r(net.l1, 32, 127).T, "d1": r(net.d1, 32, 127).T, "lb": r(net.lb, 512, 32767)}


def int_eval(q, raw):
    """Same integer arithmetic as neval() in cpp/spike_64k.cpp. raw: uint8 [B, 72] on the CPU."""
    u, t, ob, _ = decode(raw, 0.0)
    ob = ob.numpy()
    W = np.concatenate([q["ft"], np.zeros((1, q["ft"].shape[1]), np.int32)])
    a = np.concatenate([np.clip(W[i.numpy()].sum(1) + q["fb"], 0, 32) for i in (u, t)], 1).astype(np.int64) ** 2
    d = counts(raw).numpy().astype(np.int64)
    h = np.clip(((a + 4 >> 3) @ q["l1"].T + d @ q["d1"].T * 16 + q["lb"] * 8) >> 2, 0, 1024)
    h2 = h * h >> 10
    z = np.clip((np.concatenate([h, h2], 1) @ q["l2"] + q["b2"] * 128) >> 6, 0, 1024)
    s = (a * q["ow"][ob]).sum(1) + (d * q["do"][ob]).sum(1) * 128 + (h * q["v"][ob]).sum(1) + (h2 * q["v2"][ob]).sum(1) + (z * q["v3"][ob]).sum(1)
    r = (np.where(s < 0, s + 7, s) // 8 + q["ob"][ob]) * 400
    return np.where(r < 0, r + 8191, r) >> 13


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", nargs="+", required=True)
    ap.add_argument("--hidden", type=int, default=192, help="feature units per side")
    ap.add_argument("--mlp", type=int, default=16, help="units of the first hidden layer, a multiple of 16")
    ap.add_argument("--l2", type=int, default=32, help="units of the second hidden layer, a multiple of 8")
    ap.add_argument("--samples", type=float, default=1e9)
    ap.add_argument("--batch", type=int, default=65536)
    ap.add_argument("--reuse", type=int, default=4, help="how often each loaded position is drawn on average")
    ap.add_argument("--pool", type=int, default=5, help="chunks kept decoded on the GPU")
    ap.add_argument("--lr", type=float, default=4e-3)
    ap.add_argument("--lr-end", type=float, default=2e-5)
    ap.add_argument("--qat", type=float, default=0.55, help="fraction of training after which weights start being frozen on their integer grid")
    ap.add_argument("--freeze", type=float, default=0.95, help="fraction by which every weight sits on its integer grid")
    ap.add_argument("--wdl", type=float, default=0.15)
    ap.add_argument("--rate", type=float, default=0.0, help="price of one KB of packed net (see net.rate) in units of the loss")
    ap.add_argument("--kb", type=float, default=0.0, help="adjust that price until net.rate() is this large")
    ap.add_argument("--steer", type=float, default=3e-5)
    ap.add_argument("--steer-to", type=float, default=0.85)
    ap.add_argument("--log", type=float, default=0.1)
    ap.add_argument("--init", help="checkpoint to start from")
    ap.add_argument("--chunk", type=int, default=1 << 22)
    ap.add_argument("--val", type=float, default=0.01)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--out")
    ap.add_argument("--npz", help="write integer weights for tools/pack_64k.py --npz")
    a = ap.parse_args()
    torch.manual_seed(a.seed)
    dev = torch.device("cuda" if torch.cuda.is_available() else "cpu")
    ld = Loader(a.data, dev, a.chunk, a.val, a.seed)
    net = Net(a.hidden, a.mlp, a.l2).to(dev)
    if a.init:
        net.load_state_dict(torch.load(a.init, map_location="cpu", weights_only=True)["model"])
    vr = ld.val(1 << 20)
    def compact(part):
        u, t, o, y = decode(part, a.wdl)
        return u.short(), t.short(), o.byte(), y, counts(part).byte()
    vt = [compact(v) for v in vr.split(1 << 17)]

    def val(qat):
        with torch.no_grad():
            return sum(((torch.sigmoid(net(u.long(), t.long(), o.long(), d.float(), qat)) - y).abs() ** 2.5).sum().item() for u, t, o, y, d in vt) / len(vr)
    print(f"[data] {ld.n:,} records | val {len(vr):,} | params {sum(p.numel() for p in net.parameters()):,} | {vars(a)}", flush=True)
    opt = torch.optim.Adam(net.parameters(), lr=a.lr, fused=dev.type == "cuda")
    total, seen, t0, nxt = int(a.samples), 0, time.time(), 0.0
    lam = torch.tensor(a.rate, device=dev)
    tl, tn, best, snap = torch.zeros((), device=dev), 0, (1.0, None), Snap(net)
    # Replay pool of decoded positions on the GPU: each one is drawn --reuse times on average while --pool chunks go by.
    # Allocated once in compact types: anything looser spills out of a 16 GB card and runs four times slower.
    size, k, full = a.pool * a.chunk, 0, False
    pool = [torch.empty((size, *q.shape[1:]), dtype=q.dtype, device=dev) for q in vt[0]]
    while seen < total:
        while True:
            for part in ld.next().split(1 << 19):
                for q, x in zip(pool, compact(part)):
                    q[k:k + len(x)] = x
                k += len(part)
            if k == size:
                k, full = 0, True
            if full:
                break
        for _ in range(a.reuse * a.chunk // a.batch):
            s = torch.randint(size, (a.batch,), device=dev)
            u, t, o, y, d = (q[s] for q in pool)
            p = min(1.0, seen / total)
            lr = a.lr * min(1.0, (seen + 1) / (0.01 * total)) if p < 0.01 else a.lr_end + (a.lr - a.lr_end) * 0.5 * (1 + math.cos(math.pi * p))
            for g in opt.param_groups:
                g["lr"] = lr
            if p >= a.qat:
                snap.advance(min(1.0, (p - a.qat) / (a.freeze - a.qat)))
            q = net(u.long(), t.long(), o.long(), d.float(), False)
            loss = ((torch.sigmoid(q) - y).abs() ** 2.5).mean()
            obj = loss
            if a.rate and p < a.freeze:
                kb = net.rate()
                obj = loss + lam * kb
                if a.kb and 0.01 < p < a.steer_to:  # steer the penalty until the net has the wanted size
                    lam = lam * torch.exp(a.steer * (kb.detach() - a.kb))
            opt.zero_grad(set_to_none=True)
            obj.backward()
            opt.step()
            snap.hold()
            net.clip()
            seen += a.batch
            tl += loss.detach()
            tn += 1
        if seen >= a.freeze * total:  # only the biases still move: keep the best state
            v = val(1)
            if v < best[0]:
                best = v, {n: x.detach().clone() for n, x in net.state_dict().items()}
        if seen >= total and best[1]:
            net.load_state_dict(best[1])
        if seen / total >= nxt or seen >= total:
            nxt += a.log
            if a.out and os.path.exists(a.out + ".kb"):  # the size target can be corrected during a long run
                a.kb = float(open(a.out + ".kb").read())
            print(f"{seen/1e6:8.0f}M lr {lr:.2e} train {tl.item()/tn:.6f} val {val(0):.6f} rounded {val(1):.6f} kb {net.rate().item():.2f} lam {lam.item():.2e}  {seen/(time.time()-t0)/1e6:.2f}M/s", flush=True)
            tl.zero_()
            tn = 0
            if a.out:
                torch.save({"model": {k: v.cpu() for k, v in net.state_dict().items()}, "args": vars(a)}, a.out + ".tmp")
                os.replace(a.out + ".tmp", a.out)
    if a.npz:
        np.savez(a.npz, **quantize(net))
    print(json.dumps({"qat": val(1), "float": val(0), "args": vars(a)}), flush=True)


if __name__ == "__main__":
    main()
