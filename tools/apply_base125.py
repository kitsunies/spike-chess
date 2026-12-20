"""Put a net into cpp/spike_submit.cpp as a Base125 payload, keeping all other code.

    PYTHONPATH=tools python3 tools/apply_base125.py cpp/spike_submit.cpp nets/shipped.spkm

Works on Base94 (patches the minified nload decoder) or already-Base125 files.
The net's hidden size and FT step are patched into the minified code from the .spkm
(supports kb=1 SCReLU nets; the shipped file is H=96, step 4).
Verify with identical `go depth 16` node counts when the net is unchanged.
"""
import re
import string
import sys

import pack_64k

DECODER = [("G(*E)>32", "G(*E)>0&&G(*E)!=13"), ("G(*E)-33", "G(*E)<13?G(*E)-1:G(*E)-2"),
           ("m*94+k()", "m*125+k()"), ("r*94+k()", "r*125+k()"), ("v*94+k()", "v*125+k()"),
           ("i[c]*94", "i[c]*125"), ("x*94", "x*125"), ("d==93", "d==124"),
           ("(d-49)*94+k()+49", "(d-64)*125+k()+64"), ("d>=49", "d>=64")]


def shape(code, h, sft):
    """Rewrite hidden size and FT step in minified code (current values read from the arrays)."""
    old_h = int(re.search(r"cE\[(\d+)\]", code).group(1))
    assert old_h == h or old_h == 96, "reshape only from an H=96 file: other sizes collide with board constants"
    old_s = int(re.search(r"\)\*\d+\+t\]=j\[f\]\[d\]\*(\d+);", code).group(1))
    for o, n in ((f"]*{old_s};}}", f"]*{sft};}}"), (f"r=F(0)*{old_s};", f"r=F(0)*{sft};")):
        assert code.count(o) == 1, f"expected one {o!r}"
        code = code.replace(o, n)
    # Every bare H, 2H, 16H, 768H literal is a net size, except the history scale bW*96.
    sizes = {str(k * old_h): str(k * h) for k in (1, 2, 16, 768)}
    code = code.replace(f"bW*{old_h}", "bW*@@")
    code = re.sub(r"(?<![\w.])\d+(?![\w.])", lambda m: sizes.get(m.group(), m.group()), code)
    return code.replace("bW*@@", f"bW*{old_h}")


def parse_ob(spec, code, net_ob):
    if spec == "net":
        return list(net_ob)
    if spec == "keep":
        m = re.search(r"\b[A-Za-z_]\w*\[8\]=\{(-?\d+(?:,-?\d+){7})\}", code)
        assert m, "target code has no 8-entry output-bias array"
        return [int(v) for v in m.group(1).split(",")]
    vals = [int(v) for v in spec.split(",")]
    assert len(vals) == 8, "--ob needs 8 comma-separated integers"
    return vals

def main(path, spkm, ob_spec="net"):

    s = open(path, encoding="utf-8").read()
    m = re.search(r'ND=R"(.)\(', s)
    a, b = m.start(), s.index(f'){m.group(1)}";', m.end()) + 4
    net = pack_64k.load_spkm(spkm)
    assert net["kb"] == 1 and not net["pw"], "only kb=1 SCReLU nets fit the minified code"
    ob = parse_ob(ob_spec, s, net["ob"])
    print(f"USING OUTPUT BIAS ob={ob} ({ob_spec})")
    fixed = {k: net[k] for k in ("qa", "qb", "sc", "sout")}
    assert fixed == {"qa": 128, "qb": 64, "sc": 400, "sout": 1}, f"minified code assumes these: {fixed}"
    # Zero unreachable features (pawns on ranks 1/8, mirrored own king on files e-h);
    # older trainer exports left them nonzero and the codec skips them.
    ft = net["ft_syms"].reshape(768, net["H"]).copy()
    dead = [c * 384 + sq for c in (0, 1) for sq in range(64) if sq < 8 or sq >= 56]
    dead += [320 + sq for sq in range(64) if sq % 8 >= 4]
    ft[dead] = 0
    net["ft_syms"] = ft.reshape(1, -1)
    payload = pack_64k.encode_spkm_codec4f(net, wrap_col=100000)
    d = next(d for d in "~#%^&*+=:;?!|" + string.ascii_letters + string.digits if f'){d}"' not in payload)

    def fix(x):
        for old, new in DECODER:
            x = x.replace(old, new)
        return x

    pre, post = fix(s[:a]), fix(s[b:])
    assert "*94" not in pre + post and ">32" not in pre + post, "decoder not fully patched"
    code = shape(pre + "\0" + post, net["H"], net["sft"])
    # Biases go in after shape(): its literal remap would otherwise rewrite a bias equal to 96/192/1536/73728.
    code, n = re.subn(r"(\b[A-Za-z_]\w*\[8\]=\{)-?\d+(?:,-?\d+){7}(\})", lambda m: m.group(1) + ",".join(map(str, ob)) + m.group(2), code, count=1)
    assert n == 1, "output-bias array not found"
    pre, post = code.split("\0")
    out = pre + f'ND=R"{d}(' + payload + f'){d}";' + post
    open(path, "w", encoding="utf-8", newline="").write(out)
    print(f"{path}: {len(out.encode())} bytes, payload {len(payload)}, H={net['H']} step={net['sft']}")


if __name__ == "__main__":
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("path"); ap.add_argument("spkm"); ap.add_argument("--ob", default="net", choices=None)
    args = ap.parse_args()
    main(args.path, args.spkm, args.ob)
