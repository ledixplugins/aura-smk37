#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Compare two builds function by function (felucca.dis of each): the same function with the same instructions
# (code addresses ignored, since new code moves everything). Lists the functions that differ and the ones that exist in one build only.
#   fn_diff.py old.dis new.dis [name-regex-of-interest]
import re, sys

def load(path):
    """felucca.dis: 'name:' then '  addr:    bytes    text' lines. The bytes and the absolute addresses are dropped
    (new code moves everything); a branch or call keeps its target as <symbol+offset>."""
    fns, cur = {}, None
    for l in open(path, errors="replace").read().splitlines():
        m = re.match(r"^([A-Za-z_.$][\w.$]*):\s*$", l)
        if m:
            cur = m.group(1); fns[cur] = []; continue
        m = re.match(r"^\s*[0-9a-f]+:\s+((?:[0-9a-f]{2} )+)\s*(.*)$", l)
        if m and cur:
            t = m.group(2)
            t = re.sub(r"(?:-?\d+|0x[0-9a-f]+) <([^ >:]+) : [0-9a-f]+ >", r"<\1>", t)   # N <sym+off : addr >
            t = re.sub(r"<([^ >:]+) : [0-9a-f]+ >", r"<\1>", t)
            fns[cur].append(re.sub(r"\s+", " ", t).strip())
    return fns

a, b = load(sys.argv[1]), load(sys.argv[2])
interest = re.compile(sys.argv[3]) if len(sys.argv) > 3 else None
same = [n for n in a if n in b and a[n] == b[n]]
diff = [n for n in a if n in b and a[n] != b[n]]
only_a = [n for n in a if n not in b]; only_b = [n for n in b if n not in a]
print(f"functions: old {len(a)}, new {len(b)}; identical {len(same)}, different {len(diff)}, only in old {len(only_a)}, only in new {len(only_b)}")
print("DIFFERENT:", " ".join(sorted(diff)))
print("ONLY OLD:", " ".join(sorted(only_a)))
print("ONLY NEW:", " ".join(sorted(only_b)))
if interest:
    bad = [n for n in diff + only_a if interest.search(n)]
    print("OF INTEREST THAT DIFFER:", bad)

# The same comparison with what only moved taken out: a constant written as _data_load + offset (the image grew, so _data_load is
# elsewhere: the shift is the commonest one), the address of a table, the number of a jump table, a call's distance, a filling nop.
from collections import Counter
KON = re.compile(r"<_data_load\+(0x[0-9A-Fa-f]+|\d+)>")
votes = Counter()
for n in diff:
    if len(a[n]) == len(b[n]):
        for p, q in zip(a[n], b[n]):
            votes.update((int(u, 0) - int(v, 0)) & 0xFFFFFFFF for u, v in zip(KON.findall(p), KON.findall(q)))
shift = votes.most_common(1)[0][0] if votes else 0

def bare(lines, sh):
    out = []
    for t in lines:
        t = KON.sub(lambda m: "<K%x>" % ((int(m.group(1), 0) + sh) & 0xFFFFFFFF), t)
        t = re.sub(r"\.(GJTI[A-Z])\d+_", r".\1_", t)
        t = re.sub(r"\bcall -?\d+", "call", t)
        t = re.sub(r"(?<![\w.+-])(\d{8})(?!\d)", lambda m: "<ADDR>" if 0x2000000 <= int(m.group(1)) < 0x2100000 else m.group(1), t)
        out.append(t)
    while out and out[-1] == "nop":
        out.pop()
    return out

code = [n for n in diff if any(re.match(r"(sp |r\d+ |\{|\[|if|goto|call|rts|b\[|h\[)", t) for t in a[n][:6])]
real = [n for n in code if bare(a[n], 0) != bare(b[n], shift)]
print(f"MOVED ONLY: {len(code) - len(real)} functions; tables and texts, not compared here: {len(diff) - len(code)}")
print("CHANGED:", " ".join(sorted(real)))
if interest:
    bad = [n for n in real if interest.search(n)] + [n for n in only_a if interest.search(n) and not n.startswith(".GJTI")]
    import difflib
    for n in bad:                                  # what changed in each, line by line
        if n in b:
            print("\n".join(["", n + ":"] + [l for l in difflib.unified_diff(bare(a[n], 0), bare(b[n], shift), "old", "new", lineterm="", n=1)][:60]))
    print("SOUND FUNCTIONS CHANGED:", bad if bad else "none")
    sys.exit(1 if bad else 0)
