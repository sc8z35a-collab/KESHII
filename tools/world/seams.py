"""seams.py <place> [say]: faces of two materials in one plane, over each other: they flicker. The larger one stays, the others come out by STEP each.
Writes assets/<place>.lift: records of a vertex number and how far it moves (uint32, 3 floats), which render/world.cpp adds when it loads the place."""
import array, collections, os, struct, sys
STEP = 0.0015
name = sys.argv[1]; A = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'assets')
b = open(f'{A}/{name}.kwld', 'rb').read()
nV, nI, nC = struct.unpack('<3I', b[8:20]); V = 48; I = V + nV * 32; C = I + nI * 4
idx = array.array('I'); idx.frombytes(b[I:I + 4 * nI])
P = lambda i: struct.unpack_from('<3f', b, V + i * 32)
mat = lambda i: struct.unpack_from('<I', b, V + i * 32 + 28)[0]
cell = collections.defaultdict(list)
for c in range(nC):
    f = struct.unpack_from('<3fI3fIIIIf', b, C + c * 48)
    if f[8] in (2, 3): continue                                     # glass, and marks, which lie on something by their nature
    for t in range(f[3], f[3] + f[7], 3):
        p = [P(idx[t + k]) for k in range(3)]
        e, g = [[p[j][k] - p[0][k] for k in range(3)] for j in (1, 2)]
        n = (e[1] * g[2] - e[2] * g[1], e[2] * g[0] - e[0] * g[2], e[0] * g[1] - e[1] * g[0]); L = sum(x * x for x in n) ** .5
        if L < 1e-7: continue
        ax = max(range(3), key=lambda k: abs(n[k]))
        if abs(n[ax]) / L < .9999: continue
        cell[(f[9], ax, n[ax] > 0, round(sum(q[ax] for q in p) / 3 * 1500))].append((t, mat(idx[t]), p, L / 2))
def inside(q, p, a, d):
    s = [(p[(k + 1) % 3][a] - p[k][a]) * (q[1] - p[k][d]) - (p[(k + 1) % 3][d] - p[k][d]) * (q[0] - p[k][a]) for k in range(3)]
    return all(x > 1e-5 for x in s) or all(x < -1e-5 for x in s)
W = ((.33, .33, .34), (.6, .2, .2), (.2, .6, .2), (.2, .2, .6))
move, faces, area = {}, 0, 0
for k, l in cell.items():
    ms = {m for _, m, _, _ in l}
    if len(ms) < 2: continue
    big = [x for x in l if x[3] > 2e-4]
    if len(big) > 6000: big = sorted(big, key=lambda x: -x[3])[:6000]
    a, d = [i for i in range(3) if i != k[1]]
    hit = collections.defaultdict(float)
    for i, (t, m, p, ar) in enumerate(big):
        x0, x1, y0, y1 = min(q[a] for q in p), max(q[a] for q in p), min(q[d] for q in p), max(q[d] for q in p)
        for t2, m2, p2, ar2 in big[i + 1:]:
            if m == m2 or max(q[a] for q in p2) <= x0 or min(q[a] for q in p2) >= x1 or max(q[d] for q in p2) <= y0 or min(q[d] for q in p2) >= y1: continue
            mid = lambda q, w: [sum(q[j][x] * w[j] for j in range(3)) for x in (a, d)]
            if any(inside(mid(p, w), p2, a, d) or inside(mid(p2, w), p, a, d) for w in W): hit[m] += ar; hit[m2] += ar2; area += min(ar, ar2); faces += 1
    if not hit: continue
    whole = collections.defaultdict(float)
    for _, m, _, ar in l: whole[m] += ar
    order = sorted(hit, key=lambda m: -whole[m])
    for t, m, _, _ in l:
        r = order.index(m) if m in order else 0
        if r:
            for j in range(3): move[idx[t + j]] = move.get(idx[t + j]) or [0, 0, 0]; move[idx[t + j]][k[1]] = STEP * r * (1 if k[2] else -1)
print(f'{name}: {faces} pairs of faces, {area:.2f} m2, {len(move)} corners moved')
if 'say' not in sys.argv: open(f'{A}/{name}.lift', 'wb').write(b''.join(struct.pack('<I3f', i, *v) for i, v in sorted(move.items())))
