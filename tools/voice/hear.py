# Conversations of tests/test_talk.cpp to read along, pair by pair: python3 tools/voice/hear.py < output [from] [to]
import sys
a, b = (float(sys.argv[1]), float(sys.argv[2])) if len(sys.argv) > 2 else (0, 1e9)
pairs, n, own = {}, 0, 0
for l in sys.stdin:
    if not l.startswith('L ') or '\t' not in l: continue
    h, text = l.rstrip('\n').split('\t', 1); f = h.split()
    if a <= float(f[1]) < b: pairs.setdefault(tuple(sorted(f[2:4], key=int)), []).append((float(f[1]), f[2], text))
for k, v in sorted(pairs.items(), key=lambda x: x[1][0]):
    print(f'---- {k[0]} と {k[1]}'); last = -99
    for t, who, text in v:
        if t - last > 25 and last > 0: print('     …')
        print(f'  {t:6.1f} {who}「{text}」'); last = t
