"""Convert a Base94 cpp/spike_submit.cpp to Base125 in place, keeping all other code.

    PYTHONPATH=tools python3 tools/apply_base125.py cpp/spike_submit.cpp nets/shipped.spkm

Re-encodes the net with pack_64k (Base125: bytes 1..126 minus CR, one physical line)
and patches the minified nload decoder. Verify with identical `go depth 16` node counts.
"""
import string
import sys

import pack_64k

path, spkm = sys.argv[1], sys.argv[2]
s = open(path, encoding="utf-8").read()
a = s.index('ND=R"')
b = s.index(')~";', a) + 4
payload = pack_64k.encode_spkm_codec4f(pack_64k.load_spkm(spkm), wrap_col=100000)
d = next(d for d in "~#@$%^&*+=:;?!|" + string.ascii_letters + string.digits if f'){d}"' not in payload)
SWAPS = [("G(*E)>32", "G(*E)>0&&G(*E)!=13"), ("G(*E)-33", "G(*E)<13?G(*E)-1:G(*E)-2"),
         ("m*94+k()", "m*125+k()"), ("r*94+k()", "r*125+k()"), ("v*94+k()", "v*125+k()"),
         ("i[c]*94", "i[c]*125"), ("x*94", "x*125"), ("d==93", "d==124"),
         ("(d-49)*94+k()+49", "(d-64)*125+k()+64"), ("d>=49", "d>=64")]


def fix(x):
    for old, new in SWAPS:
        x = x.replace(old, new)
    return x


code = fix(s[:a]) + "ND" + fix(s[b:])
assert "*94" not in code and ">32" not in code, "decoder not fully patched (already Base125?)"
out = fix(s[:a]) + f'ND=R"{d}(' + payload + f'){d}";' + fix(s[b:])
open(path, "w", encoding="utf-8", newline="").write(out)
print(f"{path}: {len(out.encode())} bytes, payload {len(payload)}")
