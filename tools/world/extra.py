# Finer things added to a finished sector without baking its light again: they take their light from the probe of the room they are in.
# Metres, z up, as in the builders. add(sector, J) -> corners, normals, uv (m), material, probe, part, size of every triangle.
import numpy as np, math
class Bag:
    def __init__(s, J, probe):
        s.J, s.probe = J, J['probe_names'].index(probe) if probe in J['probe_names'] else 0
        s.at = {m['name']: i for i, m in enumerate(J['mats'])}; s.P, s.N, s.U, s.M, s.S = [], [], [], [], []
    def tri(s, p, n, u, mat, size):
        s.P.append(p), s.N.append(n), s.U.append(u), s.M.append(np.full(len(p), s.at[mat])), s.S.append(np.full(len(p), size))
    # a surface over a grid of points (r, c, 3), its normals worked out from the grid; uv in metres along both ways
    def grid(s, G, mat, size=.5, flip=False, flat=False, uv=None):
        G = np.asarray(G, float); r, c = G.shape[:2]
        du, dv = np.gradient(G, axis=1), np.gradient(G, axis=0); N = np.cross(du, dv); N /= np.linalg.norm(N, axis=2, keepdims=True) + 1e-12
        if flip: N = -N
        if uv is None:
            a = np.concatenate([np.zeros((r, 1)), np.cumsum(np.linalg.norm(np.diff(G, axis=1), axis=2), 1)], 1); b = np.concatenate([np.zeros((1, c)), np.cumsum(np.linalg.norm(np.diff(G, axis=0), axis=2), 0)], 0)
            a = np.repeat(a[np.argmax(a[:, -1])][None], r, 0); uv = np.stack([a, b], 2)
        I = np.arange(r * c).reshape(r, c); q = np.stack([I[:-1, :-1], I[:-1, 1:], I[1:, 1:], I[1:, :-1]], -1).reshape(-1, 4)
        t = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); t = t[:, ::-1] if flip else t
        P = G.reshape(-1, 3)[t]; keep = np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1) > 1e-12; n = N.reshape(-1, 3)[t]
        if flat: n = np.repeat(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])[:, None], 3, 1); n = n / (np.linalg.norm(n, axis=2, keepdims=True) + 1e-12)
        s.tri(P[keep], n[keep], uv.reshape(-1, 2)[t][keep], mat, size)
    def box(s, c, h, mat, bevel=.004, size=None):
        """a block with rounded edges"""
        c, h = np.array(c, float), np.array(h, float); b = min(bevel, h.min() * .45); size = size or 2 * h.max()
        for ax in range(3):
            i, j = (ax + 1) % 3, (ax + 2) % 3
            for sg in (-1, 1):
                a = np.array([-h[i], -h[i] + b * .3, -h[i] + b, h[i] - b, h[i] - b * .3, h[i]]); d = np.array([-h[j], -h[j] + b * .3, -h[j] + b, h[j] - b, h[j] - b * .3, h[j]])
                A, D = np.meshgrid(a, d); G = np.zeros((6, 6, 3)); G[..., i], G[..., j], G[..., ax] = A, D, sg * h[ax]
                core = np.clip(G, -(h - b), h - b); n = G - core; n /= np.linalg.norm(n, axis=2, keepdims=True) + 1e-12; Q = c + core + n * b
                uv = np.stack([A, D], 2) if ax != 0 else np.stack([D, A], 2)
                I = np.arange(36).reshape(6, 6); q = np.stack([I[:-1, :-1], I[:-1, 1:], I[1:, 1:], I[1:, :-1]], -1).reshape(-1, 4); t = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
                if sg < 0: t = t[:, ::-1]
                s.tri(Q.reshape(-1, 3)[t], n.reshape(-1, 3)[t], uv.reshape(-1, 2)[t], mat, size)
    def sweep(s, path, r, mat, seg=20, size=.5, caps=True):
        """a tube along points; r: one radius or one for each"""
        X = np.asarray(path, float); r = np.broadcast_to(np.asarray(r, float), (len(X),)); T = np.gradient(X, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True) + 1e-12
        up = np.array([0, 0, 1.0]) if abs(T[0, 2]) < .9 else np.array([1.0, 0, 0]); A = np.cross(T[0], up); A /= np.linalg.norm(A); ring = []
        for k in range(len(X)):
            A = A - T[k] * (A @ T[k]); A /= np.linalg.norm(A) + 1e-12; B = np.cross(T[k], A); a = np.linspace(0, 2 * np.pi, seg + 1)
            ring.append(X[k] + r[k] * (np.cos(a)[:, None] * A + np.sin(a)[:, None] * B))
        G = np.array(ring); s.grid(G, mat, size, flip=True)
        if caps:
            for k, f in ((0, False), (-1, True)): s.grid(np.stack([np.repeat(X[k][None], seg + 1, 0), G[k]]), mat, size, flip=not f, flat=True)
    def turn(s, at, prof, mat, seg=32, size=.3, axis=2, flip=False):
        """a body of revolution: (radius, height) from below"""
        p = np.array(prof, float); a = np.linspace(0, 2 * np.pi, seg + 1); G = np.zeros((len(p), seg + 1, 3)); i, j = (axis + 1) % 3, (axis + 2) % 3
        G[..., i], G[..., j], G[..., axis] = p[:, :1] * np.cos(a), p[:, :1] * np.sin(a), p[:, 1:2]; s.grid(G + np.array(at, float), mat, size, flip=flip)
    def done(s):
        P = np.concatenate(s.P); n = len(P)
        return dict(p=P, n=np.concatenate(s.N), uv=np.concatenate(s.U), m=np.concatenate(s.M), probe=np.full(n, s.probe), part=np.zeros(n, int), size=np.concatenate(s.S))
def round_(pts, r=.05, n=7):
    """a bent pipe through corners"""
    X = [np.array(p, float) for p in pts]; out = [X[0]]
    for a, b, c in zip(X, X[1:], X[2:]):
        u, v = (a - b) / np.linalg.norm(a - b), (c - b) / np.linalg.norm(c - b)
        for t in np.linspace(0, 1, n): out.append((1 - t) ** 2 * (b + u * r) + 2 * t * (1 - t) * b + t * t * (b + v * r))
    return np.array(out + [X[-1]])
def line(a, b, n=2): return np.linspace(np.array(a, float), np.array(b, float), n)

def pit(J):
    from plant_sizes import BX0, BX1, BY0, BY1, CEIL, PIT
    b = Bag(J, 'pit'); x, y = PIT[0], PIT[1]
    # ---- steel beams under the slab, with their stiffeners and the plates they rest on
    for bx in (BX0 + 1.25, BX0 + 3.05, BX1 - 1.35):
        for z, w, h in ((CEIL - .006, .07, .006), (CEIL - .194, .07, .006), (CEIL - .10, .004, .092)): b.box((bx, (BY0 + BY1) / 2, z), (w, (BY1 - BY0) / 2 - .002, h), 'pl_beam', .002, 4)
        for by in np.arange(BY0 + .55, BY1 - .3, .85):
            for sg in (-1, 1): b.box((bx + sg * .036, by, CEIL - .10), (.032, .004, .088), 'pl_beam', .0015, .2)
        for by, sg in ((BY0 + .02, 1), (BY1 - .02, -1)):
            b.box((bx, by, CEIL - .21), (.10, .018, .012), 'pl_iron', .002, .2); b.box((bx, by - sg * .004, CEIL - .12), (.11, .010, .12), 'pl_iron', .002, .25)
            for u in (-.085, .085):
                for z in (-.05, -.18): b.turn((bx + u, by + sg * .006, CEIL + z), [(0, sg * .012), (.010, sg * .011), (.0115, sg * .004), (.0115, 0)], 'pl_galv', 6, .03, 1, flip=sg > 0)
    # ---- a cast drain along the back, in lengths with collars, hung from straps
    dy = BY1 - .34; dz = CEIL - .31; b.sweep(line((BX0 + .01, dy, dz + .02), (BX1 - .01, dy, dz - .03), 24), .058, 'pl_pipeb', 28, 4)
    for k, px in enumerate(np.arange(BX0 + .7, BX1 - .2, 1.18)):
        f = (px - BX0) / (BX1 - BX0); z = dz + .02 - .05 * f; b.sweep(line((px - .045, dy, z), (px + .045, dy, z), 5), [.066, .072, .072, .072, .064], 'pl_pipeb', 28, .2)
        hx = px + .5
        if hx < BX1 - .1: b.sweep(line((hx - .012, dy, z - .003), (hx + .012, dy, z - .003)), .0605, 'pl_galv', 28, .1); b.sweep(line((hx, dy, z + .058), (hx, dy, CEIL)), .004, 'pl_galv', 8, .1)
    # ---- the red pipe of the sprinklers
    ry = BY0 + 1.25; rz = CEIL - .235; b.sweep(line((BX0 + .01, ry, rz), (BX1 - .01, ry, rz), 16), .0215, 'pl_piper', 20, 4)
    for px in (BX0 + 1.9, BX0 + 4.4, BX1 - 2.0):
        b.sweep(line((px - .03, ry, rz), (px + .03, ry, rz)), .029, 'pl_piper', 18, .1); b.sweep(line((px, ry, rz - .01), (px, ry, rz - .055)), .0125, 'pl_galv', 14, .08)
        b.turn((px, ry, rz - .095), [(0, 0), (.019, .0005), (.0195, .002), (.004, .003), (.004, .016), (.0075, .018), (.0075, .036), (.011, .037), (.011, .046)], 'ow_brass_t', 20, .05)
        for sg in (-1, 1): b.sweep(round_([(px + sg * .006, ry, rz - .055), (px + sg * .014, ry, rz - .068), (px + sg * .012, ry, rz - .090), (px, ry, rz - .0935)], .006, 5), .0018, 'ow_brass_t', 8, .04)
    # ---- a duct of folded sheet with its ribs, flanges and grille
    ux = (BX0 + .02, BX0 + 2.9); uy = BY0 + .42; b.box(((ux[0] + ux[1]) / 2, uy, CEIL - .345), ((ux[1] - ux[0]) / 2, .20, .125), 'pl_galv', .006, 3)
    for px in np.arange(ux[0] + .3, ux[1], .62):
        b.box((px, uy, CEIL - .345), (.014, .216, .141), 'pl_galv', .002, .4)
        for cx in (-.19, .19): b.turn((px, uy + cx, CEIL - .4895), [(0, 0), (.007, .001), (.008, .006)], 'pl_galv', 6, .03, flip=False)
    for k in range(9): b.box((ux[1] + .004, uy, CEIL - .44 + k * .024), (.012, .175, .0022), 'pl_dark', .0008, .3)
    # ---- the lamp: a guarded bulb under an enamelled shade, its pipe and box on the ceiling
    lx, ly, lz = x + 1.4, y - .4, CEIL - .25
    b.turn((lx, ly, CEIL - .035), [(0, 0), (.040, 0), (.045, .004), (.045, .034)], 'pl_iron', 28, .1); b.sweep(line((lx, ly, CEIL - .03), (lx, ly, lz + .115)), .0075, 'pl_galv', 14, .2)
    b.sweep(round_([(lx, ly + .04, CEIL - .016), (lx, BY1 - .02, CEIL - .016), (lx, BY1 - .02, CEIL - 1.2)], .06), .0095, 'pl_galv', 14, 2)
    for k in range(4): b.box((lx, ly + .35 + k * .5, CEIL - .013), (.024, .010, .013), 'pl_galv', .002, .05)
    b.turn((lx, ly, lz), [(.0205, .046), (.022, .048), (.022, .078), (.026, .080), (.026, .105), (.018, .118), (.0075, .122)], 'pl_black', 28, .1)      # the socket
    sh = [(.027, .098), (.045, .094), (.075, .080), (.105, .056), (.128, .026), (.134, .018), (.136, .015)]
    b.turn((lx, ly, lz), sh, 'green_paint', 48, .3, flip=True); b.turn((lx, ly, lz - .0022), sh, 'pl_white', 48, .3); b.sweep([(lx + .136 * math.cos(a), ly + .136 * math.sin(a), lz + .0145) for a in np.linspace(0, 2 * math.pi, 49)], .0024, 'pl_iron', 8, .3, False)
    b.turn((lx, ly, lz), [(0, -.056), (.010, -.0548), (.019, -.0505), (.0262, -.043), (.0298, -.032), (.0300, -.020), (.0278, -.006), (.0230, .010), (.0175, .026), (.0150, .038), (.0148, .047)], 'pl_bulb', 32, .1)
    for k in range(6):
        a = k * math.pi / 3; c, q = math.cos(a), math.sin(a); b.sweep(round_([(lx + .030 * c, ly + .030 * q, lz + .082), (lx + .052 * c, ly + .052 * q, lz + .050), (lx + .052 * c, ly + .052 * q, lz - .045), (lx + .012 * c, ly + .012 * q, lz - .083), (lx, ly, lz - .0845)], .018, 6), .0017, 'pl_galv', 8, .15)
    for z, r in ((-.045, .0520), (.006, .0520), (.046, .0515)): b.sweep([(lx + r * math.cos(a), ly + r * math.sin(a), lz + z) for a in np.linspace(0, 2 * math.pi, 37)], .0017, 'pl_galv', 8, .15, False)
    return b.done(), [('pl_bulb', (lx, ly, lz), .09)]
def town(J):
    """the drive over the pavement to the works: slabs of concrete that go down to the road, with joints, a grating and a rounded kerb at each side"""
    b = Bag(J, 'town'); G = -3.845; x0, x1, y0, y1 = -85.0, -75.0, 16.99, 18.72; H = lambda y: G + np.interp(y, [y0, y0 + .10, y0 + .55, y1 - .30, y1], [.004, .018, .058, .066, .063])
    r = np.random.default_rng(4); n = 5; w = (x1 - x0) / n
    for k in range(n):
        for a, c in ((y0, 17.80), (17.812, y1)):
            X, Y = np.meshgrid(np.linspace(x0 + k * w + (.006 if k else 0), x0 + (k + 1) * w - (.006 if k < n - 1 else 0), 24), np.linspace(a, c, 14)); e = np.minimum(np.minimum(X - X.min(), X.max() - X), np.minimum(Y - a, c - Y))
            Z = H(Y) - .006 * np.exp(-e / .012) + .0022 * np.sin(X * 2.1 + k) * np.cos(Y * 3.3) + (r.random() - .5) * .006 * (Y > y0 + .12); b.grid(np.stack([X, Y, Z], 2), 'tn_conc2', 2.0)
    X, Y = np.meshgrid([x0, x1], [y0, y1]); b.grid(np.stack([X, Y, H(Y) - .03], 2), 'tn_conc2', 5.0)
    s = J['solids']; s.append(dict(c=[(x0 + x1) / 2, (y0 + y1) / 2 + .1, G - .02], ax=[[1., 0, 0], [0, 1., 0], [0, 0, 1.]], h=[(x1 - x0) / 2, (y1 - y0) / 2 - .1, .078], kind='floor', sector='town', name='drive'))
    return b.done(), []
def add(sector, J, d):
    """d with the new things in it, and without what they stand for"""
    if sector not in ('plant', 'town'): return d
    e, gone = (pit if sector == 'plant' else town)(J); nt = len(d['m']); keep = np.ones(nt, bool); P = d['p'].reshape(nt, 3, 3); at = {m['name']: i for i, m in enumerate(J['mats'])}
    for mat, c, r in gone: keep &= ~((d['m'] == at[mat]) & (np.linalg.norm(P.mean(1) - np.array(c), axis=1) < r))
    k3 = np.repeat(keep, 3); n = len(e['m']); print('finer things:', n, 'triangles, taken out:', int((~keep).sum()))
    o = {k: np.concatenate([d[k][keep], e[k].astype(d[k].dtype)]) for k in ('m', 'probe', 'part', 'size')}
    for k, w in (('p', 3), ('n', 3), ('uv', 2)): o[k] = np.concatenate([d[k].reshape(nt * 3, w)[k3], e[k].reshape(-1, w).astype(d[k].dtype)])
    o['luv'] = np.concatenate([d['luv'].reshape(nt * 3, 2)[k3], np.full((n * 3, 2), -1, d['luv'].dtype)]); return o
