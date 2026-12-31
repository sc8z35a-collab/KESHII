"""How well does what is hard follow what is seen? Points on the visible surfaces against the boxes one bumps into.
usage: solid_check.py <sector> [points]   -> the parts that are seen but let one through, and those that stop one in the empty air"""
import os, struct, sys
import numpy as np
A = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../assets')
d = open(f'{A}/{sys.argv[1]}.kwld', 'rb').read(); N = int(sys.argv[2]) if len(sys.argv) > 2 else 60000
_, ver, nV, nI, nC, nM, nS, nL, nP, nT, _, _ = struct.unpack_from('<4s11I', d); o = 48
V = np.ndarray((nV,), np.dtype([('p', '<f4', 3), ('r', 'V20')]), d, o)['p']; o += 32 * nV
I = np.frombuffer(d, '<u4', nI, o); o += 4 * nI
C = np.frombuffer(d, np.dtype([('lo', '<f4', 3), ('first', '<u4'), ('hi', '<f4', 3), ('count', '<u4'), ('cls', '<u4'), ('part', '<u4'), ('probe', '<u4'), ('reach', '<f4')]), nC, o); o += 48 * nC + 128 * nM
S = np.frombuffer(d, np.dtype([('c', '<f4', 3), ('r', '<f4', (3, 3)), ('h', '<f4', 3), ('k', '<u4')]), nS, o); o += 64 * nS + 80 * nL + 60 * nP
names = [d[o + 24 * i:o + 24 * i + 24].split(b'\0')[0].decode() for i in range(nT)]
part = np.zeros(nI // 3, int); cls = np.zeros(nI // 3, int)
for c in C: part[c['first'] // 3:(c['first'] + c['count']) // 3] = c['part']; cls[c['first'] // 3:(c['first'] + c['count']) // 3] = c['cls']
T = V[I].reshape(-1, 3, 3); area = np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1) / 2
keep = cls != 3; keep &= ~((sys.argv[1] == 'town') & ((np.abs(T[:, 0, [0, 2]] - [-45, -12]).max(1) > 62) | (T[:, 0, 1] > -1.6) | (T[:, 0, 1] < -3.62) | (T[:, 0, 2] < -62)));      # of the town: what one gets to
area = area * keep; rng = np.random.default_rng(1)
# every part gets its share, or the walls take all
tot = np.bincount(part, area, minlength=nT); w = area / np.sqrt(tot[part] + 1e-9)
t = rng.choice(len(T), N, p=w / w.sum()); u = rng.random((N, 2)); f = u.sum(1) > 1; u[f] = 1 - u[f]
P = T[t, 0] + (T[t, 1] - T[t, 0]) * u[:, :1] + (T[t, 2] - T[t, 0]) * u[:, 1:]; best = np.full(N, 9.0)
bound = np.abs(np.einsum('nij,ni->nj', S['r'], S['h']))if False else (np.abs(S['r']) * S['h'][:, :, None]).sum(1)
for c, r, h, b in zip(S['c'], S['r'], S['h'], bound):
    m = np.nonzero((np.abs(P - c) < b + .3).all(1))[0]
    if not len(m): continue
    q = np.abs((P[m] - c) @ r.T) - h; s = np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(1), 0); best[m] = np.minimum(best[m], s)
pt = part[t]; high = P[:, 1]
print(f'{sys.argv[1]}: {nS} boxes, {len(T)} triangles; within 1 cm of a hard surface {np.mean(np.abs(best) < .01) * 100:.0f} %, let one through (> 2 cm) {np.mean(best > .02) * 100:.0f} %, buried in a box (> 3 cm) {np.mean(best < -.03) * 100:.0f} %')
rows = []
for i in range(nT):
    m = pt == i
    if m.sum() > 12: rows.append((np.mean(best[m] > .02), np.mean(best[m] < -.03), tot[i], names[i], np.median(high[m])))
print('seen but not hard:'); [print(f'  {a * 100:3.0f} % of {n:24s} {ar:7.2f} m2, about {y:.2f} m') for a, b, ar, n, y in sorted(rows, key=lambda r: -r[0] * np.sqrt(r[2]))[:28] if a > .15]
print('hard where nothing is seen:'); [print(f'  {b * 100:3.0f} % of {n:24s} {ar:7.2f} m2') for a, b, ar, n, y in sorted(rows, key=lambda r: -r[1] * np.sqrt(r[2]))[:18] if b > .15]
if os.environ.get('WHERE'):
    v = float(os.environ['WHERE']); m = best > .02; k, n = np.unique(np.floor(P[m] / v).astype(int), axis=0, return_counts=True); dens = np.zeros(len(k))
    for j in np.argsort(-n)[:int(os.environ.get('TOP', 24))]: q = P[m][(np.floor(P[m] / v).astype(int) == k[j]).all(1)]; print('  %4d points  x %.2f..%.2f  y %.2f..%.2f  z %.2f..%.2f  far %.2f' % (n[j], *[x for a in zip(q.min(0), q.max(0)) for x in a], np.median(best[m][(np.floor(P[m] / v).astype(int) == k[j]).all(1)])))
if os.environ.get('FILL'):                                 # what is seen there and lets one through becomes hard: small boxes, tight round it -> assets/<sector>.hard
    v = float(os.environ['FILL']); keep &= cls != 1; cover = []
    K = np.nonzero(keep)[0]; n = np.minimum(np.ceil(np.sqrt(np.linalg.norm(np.cross(T[K, 1] - T[K, 0], T[K, 2] - T[K, 0]), axis=1)) / (v * .3)).astype(int), 60) + 1; cells = {}
    for k in np.unique(n):
        a = [(i / k, j / k) for i in range(k + 1) for j in range(k + 1 - i)]; q = T[K[n == k]]
        for i, j in a:
            p = q[:, 0] + (q[:, 1] - q[:, 0]) * i + (q[:, 2] - q[:, 0]) * j; cover.append(p)
    P = np.concatenate(cover); P = P[np.unique(np.round(P / (v * .1)).astype(int), axis=0, return_index=True)[1]]; best = np.full(len(P), 9.0); order = np.argsort(P[:, 0]); P = P[order]
    for c, r, h, b in zip(S['c'], S['r'], S['h'], bound):
        a, z = np.searchsorted(P[:, 0], [c[0] - b[0] - .05, c[0] + b[0] + .05]); m = a + np.nonzero((np.abs(P[a:z, 1:] - c[1:]) < b[1:] + .05).all(1))[0]
        if len(m): q = np.abs((P[m] - c) @ r.T) - h; best[m] = np.minimum(best[m], np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(1), 0))
    P = P[best > .02]; g = np.floor(P / v).astype(int); u, inv = np.unique(g, axis=0, return_inverse=True); inv = inv.ravel()
    lo = np.full((len(u), 3), 9e9); hi = -lo; np.minimum.at(lo, inv, P); np.maximum.at(hi, inv, P); boxes = {tuple(k): (a, b) for k, a, b in zip(u, lo, hi)}
    for ax in (0, 2, 1):                                   # neighbours that go on in a straight line are one
        out, e = {}, .035
        for k in sorted(boxes, key=lambda k: k[ax]):
            a, b = boxes[k]; o_ = [i for i in range(3) if i != ax]; hit = None
            for kk in out.get((k[o_[0]], k[o_[1]]), []):
                if abs(kk[1][ax] - a[ax]) < e + v * .12 and all(abs(kk[0][i] - a[i]) < e and abs(kk[1][i] - b[i]) < e for i in o_): hit = kk
            if hit: hit[0][:] = np.minimum(hit[0], a); hit[1][:] = np.maximum(hit[1], b)
            else: out.setdefault((k[o_[0]], k[o_[1]]), []).append([a.copy(), b.copy(), k])
        boxes = {(*q[2], i): (q[0], q[1]) for i, l in enumerate(out.values()) for q in l}; boxes = {k[:3]: x for k, x in boxes.items()}
    big = [(a, b) for a, b in boxes.values() if (b - a).max() > .10]
    with open(f'{A}/{sys.argv[1]}.hard', 'wb') as f:
        for a, b in big: f.write(struct.pack('<3f9f3fI', *((a + b) / 2), 1, 0, 0, 0, 1, 0, 0, 0, 1, *np.maximum((b - a) / 2, .012), 0))
    print(len(P), 'points,', len(u), 'cells,', len(big), 'boxes')
