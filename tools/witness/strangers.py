#!/usr/bin/env python3
"""Adds up what tests/test_strangers.cpp has written (one or more files): first reactions of somebody who meets a stranger, by situation, place and character."""
import sys
from collections import Counter, defaultdict
KIND = "worry speak watch help away scorn blows take".split() + ["none"]
CASE = ["both well", "it bleeds", "it cries", "it lies there", "it is hungry", "it is beaten", "it is scared", "it is armed"]
SITE = ["works", "pit", "home"]
M = []
for f in sys.argv[1:]:
    for l in open(f):
        if l.startswith("M "):
            v = l.split()[1:]
            M.append((int(v[0]), int(v[1]), int(v[2]), int(v[3]) if int(v[3]) >= 0 else 8, int(v[4]), int(v[5]), float(v[6]), int(v[7]), [float(x) for x in v[8:]]))
def table(title, key, names, first=True):
    print(title.ljust(16) + "".join(k.rjust(7) for k in KIND[:9 if first else 8]) + "      n")
    for i, n in enumerate(names):
        g = [m for m in M if key(m) == i]
        if not g: continue
        c = Counter(m[3] for m in g) if first else Counter(k for m in g for k in range(8) if m[7] >> k & 1)
        print("  " + n.ljust(14) + "".join(("%d%%" % round(100 * c[k] / len(g))).rjust(7) for k in range(9 if first else 8)) + str(len(g)).rjust(7))
table("first reaction", lambda m: m[2], CASE)
table("by place", lambda m: m[1], SITE)
table("at all in 45 s", lambda m: m[2], CASE, False)
table("all together", lambda m: 0, ["ALL"]); table("at all", lambda m: 0, ["ALL"], False)
print("character of those who do that first (empathy cruel temper coward curious social)")
for k in range(9):
    g = [m[8] for m in M if m[3] == k and m[8]]
    if g: print("  " + KIND[k].ljust(8) + " ".join("%.2f" % (sum(x[i] for x in g) / len(g)) for i in range(6)) + "  n %d" % len(g))
soul = defaultdict(Counter)
for m in M: soul[m[0]][m[3]] += 1
print("%d meetings: blows in %d%%, dead %d%%, like the other %d%%, dislike it %d%%" % (len(M), 100 * sum(m[4] for m in M) / len(M), 100 * sum(m[5] for m in M) / len(M), 100 * sum(m[6] > 0.08 for m in M) / len(M), 100 * sum(m[6] < -0.15 for m in M) / len(M)))
print("one and the same shows %.1f kinds of first reactions; its most frequent one makes up %d%%" % (sum(len(c) for c in soul.values()) / len(soul), 100 * sum(max(c.values()) / sum(c.values()) for c in soul.values()) / len(soul)))
