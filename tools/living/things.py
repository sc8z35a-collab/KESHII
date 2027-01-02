"""Goes over assets/living.kwld once it has been packed (pack.py), without Blender and without the folders it was made in:
  - clothes can be dyed (Figure.paint), so that the same twelve people are never seen twice;
  - everybody gets two plainer bodies for farther off, X_far and X_dot (REQUIREMENTS 666, 706);
  - things that move by themselves: the seat of a swing with its chains, a ball, a carrier bag, a pail, a warning triangle, a bollard light."""
import os, struct, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); F = os.path.join(HERE, '..', '..', 'assets', 'living.kwld')
CLOTHES = (0, 7, 10, 14, 17, 21, 23, 26, 29, 31, 34, 36)
PEOPLE = 'salary office granny grandpa pupil student runner worker neighbour mother boy girl self'.split()
d = open(F, 'rb').read(); tag, ver, nV, nI, nC, nM, nB, _ = struct.unpack_from('<4s7I', d); o = 32
V = np.frombuffer(d, np.uint32, nV * 8, o).reshape(-1, 8).copy(); o += nV * 32; I = np.frombuffer(d, np.uint32, nI, o).copy(); o += nI * 4
C = [tuple(x) for x in np.frombuffer(d, np.uint32, nC * 4, o).reshape(-1, 4).tolist()]; o += nC * 16; M = bytearray(d[o:o + 128 * nM]); o += 128 * nM; B = []
for i in range(nB): n = d[o:o + 24].split(b'\0')[0].decode(); k, = struct.unpack_from('<I', d, o + 24); B.append((n, d[o + 28:o + 28 + 28 * k])); o += 28 + 28 * k
if any(n.endswith('_dot') for n, _ in B): sys.exit('has been done already')
for m in CLOTHES: fl, = struct.unpack_from('<i', M, 128 * m + 92); struct.pack_into('<i', M, 128 * m + 92, fl | 64)
MAT = [struct.unpack_from('<4f4f4f4f4f4i4f4f', M, 128 * i) for i in range(nM)]
def mat(tint, metal=None):
    """the one of the car's that looks most like it"""
    return min(range(38, nM), key=lambda i: sum(abs(a - b) for a, b in zip(MAT[i][:3], tint)) + (10 if MAT[i][20] >= 0 or MAT[i][23] & 7 else 0) + (abs(MAT[i][17] - metal) if metal is not None else 0))
PAINT = next(i for i in range(nM) if MAT[i][23] & 64 and i not in CLOTHES); CHROME = mat((.5, .52, .55), 1); BLACK = mat((.030, .030, .032), 0)
Vs, Is = [V], [I]; nv, ni = len(V), len(I)
def put(v, t, cls, model):
    global nv, ni
    Vs.append(v); Is.append((t.ravel() + nv).astype(np.uint32)); C.append((ni, t.size, cls, model)); nv += len(v); ni += t.size
def charts(t, n):
    """which points hang together"""
    r = np.arange(n)
    while True:
        m = r[t].min(1); q = r.copy(); [np.minimum.at(q, t[:, k], m) for k in range(3)]; q = q[q]
        if (q == r).all(): return r
        r = q
for name in PEOPLE:
    me = [n for n, _ in B].index(name); mine = [c for c in C if c[3] == me]
    for tail, cell, least in (('_far', .021, 1500), ('_dot', .052, 3000)):
        B.append((name + tail, B[me][1])); before = after = 0
        for first, count, cls, _ in mine:
            if count // 3 < least and V[I[first], 7] in (3, 4, 5): continue                     # eyes, brows, lashes
            ix = I[first:first + count]; u, t = np.unique(ix, return_inverse=True); t = t.reshape(-1, 3); v = V[u]; P = v[:, :3].copy().view(np.float32).astype(np.float64); g = cell * (1.25 if cls else 1)
            key = np.concatenate([charts(t, len(u))[:, None], np.round(P / g).astype(np.int64)], 1); _, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.ravel(); n = inv.max() + 1
            mid = np.stack([np.bincount(inv, P[:, k], n) for k in range(3)], 1) / np.bincount(inv, minlength=n)[:, None]; away = ((P - mid[inv]) ** 2).sum(1); order = np.lexsort((away, inv)); rep = order[np.unique(inv[order], return_index=True)[1]]
            q = inv[t]; q = q[(q[:, 0] != q[:, 1]) & (q[:, 1] != q[:, 2]) & (q[:, 0] != q[:, 2])]; s = np.sort(q, 1); q = q[np.unique(s, axis=0, return_index=True)[1]]
            if len(q): put(v[rep], q, cls, len(B) - 1)
            before += len(t); after += len(q)
        print(name + tail, before, '->', after)
def oct16(n):
    n = n / (np.abs(n).sum(-1, keepdims=True) + 1e-12); x, y = n[..., 0], n[..., 1]; z = n[..., 2]; sx, sy = np.where(x >= 0, 1, -1), np.where(y >= 0, 1, -1); x, y = np.where(z < 0, (1 - np.abs(y)) * sx, x), np.where(z < 0, (1 - np.abs(x)) * sy, y)
    q = lambda a: np.round(np.clip(a, -1, 1) * 32767).astype(np.int64) & 0xffff; return (q(x) | q(y) << 16).astype(np.uint32)
class Thing:
    def __init__(s, name): s.name, s.P = name, {}
    def grid(s, P, N, m, closed=False):
        """rows by columns of points and normals"""
        a, b = P.shape[:2]; i = np.arange(a * b).reshape(a, b); q = np.stack([i[:-1, :-1], i[1:, :-1], i[1:, 1:], i[:-1, :-1], i[1:, 1:], i[:-1, 1:]], -1).reshape(-1, 3); p = P.reshape(-1, 3); n = N.reshape(-1, 3)
        f = np.cross(p[q[:, 1]] - p[q[:, 0]], p[q[:, 2]] - p[q[:, 0]]); bad = (f * n[q].mean(1)).sum(1) < 0; q[bad] = q[bad][:, ::-1]; q = q[np.linalg.norm(f, axis=1) > 1e-12]; s.P.setdefault(m, []).append((p, n, q))
    def tube(s, pts, r, m, k=10):
        pts = np.asarray(pts, float); t = np.gradient(pts, axis=0); t /= np.linalg.norm(t, axis=1, keepdims=True); u = np.cross(t, [0.3, .2, 1.0]); u /= np.linalg.norm(u, axis=1, keepdims=True); w = np.cross(t, u); a = np.linspace(0, 2 * np.pi, k + 1)
        n = u[:, None] * np.cos(a)[None, :, None] + w[:, None] * np.sin(a)[None, :, None]; s.grid(pts[:, None] + n * r, n, m)
    def turn(s, prof, m, k=32, at=(0, 0, 0)):
        """(radius, height) turned about the upright"""
        p = np.asarray(prof, float); a = np.linspace(0, 2 * np.pi, k + 1); d = np.gradient(p, axis=0); n = np.stack([d[:, 1], -d[:, 0]], 1); n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-9
        P = np.stack([p[:, :1] * np.cos(a), np.repeat(p[:, 1:], k + 1, 1), p[:, :1] * np.sin(a)], -1) + np.array(at); N = np.stack([n[:, :1] * np.cos(a), np.repeat(n[:, 1:], k + 1, 1), n[:, :1] * np.sin(a)], -1); s.grid(P, N, m)
    def box(s, c, h, m, bevel=.0):
        c, h = np.array(c, float), np.array(h, float) / 2
        for ax in range(3):
            for sg in (-1, 1): a, b = (ax + 1) % 3, (ax + 2) % 3; P = np.zeros((2, 2, 3)); P[..., ax] = sg * h[ax]; P[..., a] = np.array([[-h[a]] * 2, [h[a]] * 2]); P[..., b] = np.array([[-h[b], h[b]]] * 2); N = np.zeros((2, 2, 3)); N[..., ax] = sg; s.grid(P + c, N, m)
    def done(s):
        B.append((s.name, struct.pack('<i3f3f', -1, 0, 0, 0, 0, 1, 0)))
        for m, L in s.P.items():
            at = 0; p, n, q = [], [], []
            for a, b, c in L: p.append(a); n.append(b); q.append(c + at); at += len(a)
            p, n, q = np.concatenate(p), np.concatenate(n), np.concatenate(q); v = np.zeros((len(p), 8), np.uint32); v[:, :3] = p.astype(np.float32).view(np.uint32).reshape(-1, 3); v[:, 3] = oct16(n); v[:, 4:6] = (p[:, [0, 2]] * 2).astype(np.float32).view(np.uint32).reshape(-1, 2); v[:, 6] = 127 << 18; v[:, 7] = m; put(v, q, 0, len(B) - 1)
        print(s.name, sum(len(c) for L in s.P.values() for *_, c in L), 'triangles')
# the seat hangs from the origin, which is the bar; 1.93 m of chain
t = Thing('swing'); L = 1.93
for x in (-.24, .24):
    for i in range(44):
        y = -.05 - i * .0425; a = np.linspace(0, 2 * np.pi, 11); ring = np.stack([np.cos(a) * .011, np.sin(a) * .026 + y, np.zeros(11)], 1); ring = ring if i % 2 else ring[:, [2, 1, 0]]; t.tube(ring + [x, 0, 0], .0036, CHROME, 5)
    t.tube([(x, .0, 0), (x, -.06, 0)], .012, CHROME, 8)
a = np.linspace(-1, 1, 15); seat = np.stack([a * .26, -L - .035 * (1 - a ** 2), 0 * a], 1); T = .012
for sg in (1, -1): P = np.stack([seat + [0, sg * T, z] for z in (-.085, -.08, 0, .08, .085)]); N = np.zeros_like(P); N[..., 1] = sg; N[[0, -1], :, 2] = [[-.8], [.8]]; t.grid(P, N / np.linalg.norm(N, axis=2, keepdims=True), BLACK)
for z in (-.085, .085): P = np.stack([seat + [0, y, z] for y in (-T, T)]); N = np.zeros_like(P); N[..., 2] = np.sign(z); t.grid(P, N, BLACK)
t.done()
t = Thing('ball'); R = .11; a = np.linspace(-np.pi / 2, np.pi / 2, 25); t.turn([(R * np.cos(x), R * np.sin(x)) for x in a], PAINT, 36); t.done()
t = Thing('bag')                              # a carrier bag full of shopping, hanging from the hand, which is the origin
for k in range(2): a = np.linspace(0, np.pi, 11); t.tube(np.stack([np.cos(a) * .055, np.sin(a) * .09 - .09, np.full(11, (k - .5) * .05)], 1), .006, PAINT, 6)
pr = [(.001, -.44), (.10, -.44), (.145, -.40), (.15, -.30), (.13, -.18), (.095, -.12), (.07, -.08)]; a = np.linspace(0, 2 * np.pi, 41); P = np.stack([np.stack([r * np.sign(np.cos(a)) * np.abs(np.cos(a)) ** .6 * (1 + .05 * np.sin(5 * a + y * 40)), np.full(41, y), r * .62 * np.sign(np.sin(a)) * np.abs(np.sin(a)) ** .6 * (1 + .06 * np.sin(7 * a + y * 25))], 1) for r, y in pr]); N = P * [1, 0, 1]; N /= np.linalg.norm(N, axis=2, keepdims=True) + 1e-9; N[0] = [0, -1, 0]; t.grid(P, N, PAINT); t.done()
t = Thing('pail'); t.turn([(.0, .002), (.065, .002), (.07, .01), (.085, .15), (.092, .155), (.088, .15), (.07, .02), (.0, .02)], PAINT, 24); a = np.linspace(0, np.pi, 13); t.tube(np.stack([np.cos(a) * .086, .15 + np.sin(a) * .09, 0 * a], 1), .004, BLACK, 6); t.done()
t = Thing('triangle'); c = [(-.22, .06), (.22, .06), (0, .44)]; RED = mat((.62, .035, .028))
for (x0, y0), (x1, y1) in zip(c, c[1:] + c[:1]): t.tube([(x0, y0, 0), ((x0 + x1) / 2, (y0 + y1) / 2, 0), (x1, y1, 0)], .026, PAINT, 8)
t.box((0, .03, 0), (.34, .03, .16), BLACK); t.done()
V, I = np.concatenate(Vs), np.concatenate(Is)
out = struct.pack('<4s7I', tag, ver, len(V), len(I), len(C), nM, len(B), 0) + V.tobytes() + I.tobytes() + b''.join(struct.pack('<4I', *c) for c in C) + bytes(M) + b''.join(struct.pack('<24sI', n.encode(), len(b) // 28) + b for n, b in B)
open(F, 'wb').write(out); print(nM, 'materials', PAINT, CHROME, BLACK, round(len(out) / 1e6, 1), 'MB')
