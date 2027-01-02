"""A small workshop for solid things, for finished parts of the world (kw.World) that are altered without the program they were modelled in.

Metres, z up, as in the builders (game x, y, z = x, z, -y). Work(world) collects triangles, a place in the light map for every face and a collider for
every thing; done() hands it over. Every face is its own piece in the light map: `card` counts them, W2 says how large they are."""
import numpy as np, math
I3 = np.eye(3)
def rot(yaw=0, pitch=0, roll=0):
    """degrees; about z, then y, then x"""
    a, b, c = np.radians([yaw, pitch, roll]); ca, sa, cb, sb, cc, sc = math.cos(a), math.sin(a), math.cos(b), math.sin(b), math.cos(c), math.sin(c)
    return np.array([[ca, -sa, 0], [sa, ca, 0], [0, 0, 1]]) @ np.array([[cb, 0, sb], [0, 1, 0], [-sb, 0, cb]]) @ np.array([[1, 0, 0], [0, cc, -sc], [0, sc, cc]])
def unit(v): v = np.asarray(v, float); return v / (np.linalg.norm(v) + 1e-12)
def bend(pts, r=.08, n=6):
    """a line through corners, each rounded off"""
    X = [np.array(p, float) for p in pts]; out = [X[0]]
    for a, b, c in zip(X, X[1:], X[2:]):
        u, v = a - b, c - b; k = min(r, np.linalg.norm(u) * .49, np.linalg.norm(v) * .49); u, v = unit(u), unit(v)
        for t in np.linspace(0, 1, n): out.append((1 - t) ** 2 * (b + u * k) + 2 * t * (1 - t) * b + t * t * (b + v * k))
    return np.array(out + [X[-1]])
class Work:
    def __init__(s, world, names, scale, room=0):
        s.w, s.at, s.scale, s.room, s.mats = world, names, scale, room, list(world.mats); s.T, s.R = np.zeros(3), I3; s.P, s.N, s.U, s.Q, s.M, s.C, s.F, s.B, s.K, s.solid = [], [], [], [], [], [], [], [], [], []; s.cards, s.body, s.lit = 0, 0, True
    # ---- where: a thing is made at its own origin
    def put(s, p=(0, 0, 0), yaw=0, pitch=0, roll=0): s.T, s.R = np.array(p, float), rot(yaw, pitch, roll); return s
    def tint(s, name, of, col=None, **k):
        """another material like one that is there; k: slots of the record by number"""
        if name in s.at: return name
        m = s.mats[s.at[of]].copy()
        if col is not None: m[:3] = col
        for i, v in k.items(): m[int(i[1:])] = v
        s.at[name] = len(s.mats); s.mats.append(m); s.scale[name] = s.scale.get(of, 1.0); return name
    def _out(s, P, N, uv, mat, size, lit=None, cls=0, turn=False):
        """P (n,3,3) N (n,3,3) uv metres (n,3,2): one card"""
        if not len(P): return
        k = s.scale.get(mat, 1.0); U = uv * k
        if turn: U = U[..., ::-1]
        s.P.append(P @ s.R.T + s.T); s.N.append(N @ s.R.T); s.U.append(U); s.Q.append(uv); s.M.append(np.full(len(P), s.at[mat])); lit = s.lit and size > .16 if lit is None else lit
        s.C.append(np.full(len(P), s.cards if lit else -1)); s.cards += bool(lit); s.F.append(np.full(len(P), 0 if size < .05 else 1 if size < .4 else 2 if size < 2.5 else 3)); s.B.append(np.full(len(P), s.body)); s.K.append(np.full(len(P), cls))
    def grid(s, G, mat, size=.5, flip=False, flat=False, uv=None, lit=None, N=None, cls=0, turn=False):
        G = np.asarray(G, float); r, c = G.shape[:2]
        if N is None:
            N = np.cross(np.gradient(G, axis=1), np.gradient(G, axis=0)); N /= np.linalg.norm(N, axis=2, keepdims=True) + 1e-12
        if flip: N = -N
        if uv is None:
            a = np.concatenate([np.zeros((r, 1)), np.cumsum(np.linalg.norm(np.diff(G, axis=1), axis=2), 1)], 1); b = np.concatenate([np.zeros((1, c)), np.cumsum(np.linalg.norm(np.diff(G, axis=0), axis=2), 0)], 0)
            uv = np.stack([np.repeat(a[np.argmax(a[:, -1])][None], r, 0), np.repeat(b[:, np.argmax(b[-1])][:, None], c, 1)], 2)
        I = np.arange(r * c).reshape(r, c); q = np.stack([I[:-1, :-1], I[:-1, 1:], I[1:, 1:], I[1:, :-1]], -1).reshape(-1, 4); t = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); t = t[:, ::-1] if flip else t
        P = G.reshape(-1, 3)[t]; x = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); keep = np.linalg.norm(x, axis=1) > 1e-12; n = N.reshape(-1, 3)[t]
        if flat: n = np.repeat((x / (np.linalg.norm(x, axis=1, keepdims=True) + 1e-12))[:, None], 3, 1)
        s._out(P[keep], n[keep], uv.reshape(-1, 2)[t][keep], mat, size, lit, cls, turn)
    # ---- bodies
    def box(s, c, h, mat, bevel=.006, yaw=0, pitch=0, roll=0, solid=None, lit=None, size=None, skip='', turn=False, kind=None):
        """c: middle, h: whole size; solid: True or a kind of collider (0 wall 1 floor 3 wood 5 metal 7 rail); skip: sides left out, e.g. '-z'"""
        c, h, L = np.array(c, float), np.array(h, float) / 2, rot(yaw, pitch, roll); b = min(bevel, h.min() * .45); size = size or 2 * h.max(); s.body += 1
        for ax in range(3):
            i, j = (ax + 1) % 3, (ax + 2) % 3
            for sg in (-1, 1):
                if ('-' if sg < 0 else '+') + 'xyz'[ax] in skip: continue
                k = np.array([-1, -1, 1, 1.0]); a = np.array([-h[i], -h[i] + b, h[i] - b, h[i]]) if b > 1e-4 else np.array([-h[i], h[i]]); d = np.array([-h[j], -h[j] + b, h[j] - b, h[j]]) if b > 1e-4 else np.array([-h[j], h[j]])
                A, D = np.meshgrid(a, d); G = np.zeros((*A.shape, 3)); G[..., i], G[..., j], G[..., ax] = A, D, sg * h[ax]
                n = np.zeros_like(G); n[..., ax] = sg
                if b > 1e-4:                               # the edge is taken off on the half, and lit round
                    core = np.clip(G, -(h - b), h - b); e = G - core; e /= np.linalg.norm(e, axis=2, keepdims=True) + 1e-12; G = core + e * b; n = e
                uv = np.stack([A, D], 2) if ax != 0 else np.stack([D, A], 2)
                if (ax != 0) != (sg > 0): pass
                I = np.arange(A.size).reshape(A.shape); q = np.stack([I[:-1, :-1], I[:-1, 1:], I[1:, 1:], I[1:, :-1]], -1).reshape(-1, 4); t = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); t = t[:, ::-1] if sg < 0 else t
                s._out((G.reshape(-1, 3) @ L.T + c)[t], (n.reshape(-1, 3) @ L.T)[t], (uv - uv.reshape(-1, 2).min(0)).reshape(-1, 2)[t], mat, size, lit, 0, turn)
        if solid is not None and solid is not False: s.block(c, 2 * h, 5 if solid is True else solid, L)
    def block(s, c, h, kind=5, L=I3):
        """only the collider"""
        R = s.R @ L; s.solid.append((s.R @ np.array(c, float) + s.T, R, np.array(h, float) / 2, kind))
    def turn(s, at, prof, mat, seg=28, axis=2, size=None, solid=None, lit=None, flat=False, cls=0, R=None):
        """a body of revolution: (radius, height) from below; corners sharper than 30 degrees stay sharp"""
        p = np.array(prof, float); s.body += 1; a = np.linspace(0, 2 * np.pi, seg + 1); i, j = (axis + 1) % 3, (axis + 2) % 3; size = size or 2 * max(p[:, 0].max(), np.ptp(p[:, 1]) / 2); runs = [[0]]
        for k in range(1, len(p)):
            runs[-1].append(k)
            if k < len(p) - 1:
                u, v = p[k] - p[k - 1], p[k + 1] - p[k]
                if u @ v < .86 * np.linalg.norm(u) * np.linalg.norm(v): runs.append([k])
        for run in runs:
            q = p[run]; G = np.zeros((len(q), seg + 1, 3)); G[..., i], G[..., j], G[..., axis] = q[:, :1] * np.cos(a), q[:, :1] * np.sin(a), q[:, 1:2]; d = np.gradient(q, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True) + 1e-12; N = np.zeros_like(G)
            N[..., i], N[..., j], N[..., axis] = d[:, 1:2] * np.cos(a), d[:, 1:2] * np.sin(a), -d[:, :1]; L = I3 if R is None else R
            s.grid(G @ L.T + np.array(at, float), mat, size, N=N @ L.T, lit=lit, cls=cls)
        if solid is not None and solid is not False:
            r, h0, h1 = p[:, 0].max(), p[:, 1].min(), p[:, 1].max(); c = np.zeros(3); c[axis] = (h0 + h1) / 2; h = np.full(3, 2 * r); h[axis] = h1 - h0; k = 5 if solid is True else solid; L = I3 if R is None else R
            for y in (0, 45):                              # round: two crossed blocks
                q = np.zeros(3); q[axis] = 1; z = rot(y) if axis == 2 else I3; hh = h.copy(); hh[i] *= .924 if axis == 2 else .9; hh[j] *= .383 * 2 if axis == 2 else .9; s.block(np.array(at, float) + L @ c, hh, k, L @ z)
                if axis != 2: break
            if axis == 2: hh = h.copy(); hh[i], hh[j] = h[i] * .766, h[j] * .924; s.block(np.array(at, float) + L @ c, hh, k, L); s.block(np.array(at, float) + L @ c, hh, k, L @ rot(45))
    def drum(s, a, b, r, mat, seg=20, bevel=.004, size=None, solid=None, lit=None):
        """a round bar from a to b with closed ends"""
        a, b = np.array(a, float), np.array(b, float); d = b - a; L = np.linalg.norm(d); z = d / L; x = unit(np.cross([0, 0, 1.0] if abs(z[2]) < .9 else [1.0, 0, 0], z)); e = min(bevel, r * .4, L * .4)
        s.turn(a, [(0, 0), (r - e, 0), (r, e), (r, L - e), (r - e, L), (0, L)], mat, seg, 2, size or max(L, 2 * r), None, lit, R=np.stack([x, np.cross(z, x), z], 1))
        if solid: s.block((a + b) / 2, (1.8 * r, 1.8 * r, L), 5 if solid is True else solid, np.stack([x, np.cross(z, x), z], 1))
    def tube(s, path, r, mat, seg=10, size=None, lit=None, caps=True):
        X = np.asarray(path, float); s.body += 1; r = np.broadcast_to(np.asarray(r, float), (len(X),)); T = np.gradient(X, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True) + 1e-12; up = np.array([0, 0, 1.0]) if abs(T[0, 2]) < .9 else np.array([1.0, 0, 0]); A = unit(np.cross(T[0], up)); ring, no = [], []; a = np.linspace(0, 2 * np.pi, seg + 1)
        for k in range(len(X)):
            A = unit(A - T[k] * (A @ T[k])); B = np.cross(T[k], A); d = np.cos(a)[:, None] * A + np.sin(a)[:, None] * B; ring.append(X[k] + r[k] * d); no.append(d)
        G, no = np.array(ring), np.array(no); size = size or max(2 * r.max(), np.linalg.norm(np.diff(X, axis=0), axis=1).sum()); s.grid(G, mat, size, N=no, lit=(size > .5 and r.max() > .03) if lit is None else lit)
        if caps:
            for k, f in ((0, True), (-1, False)): s.grid(np.stack([np.repeat(X[k][None], seg + 1, 0), G[k]]), mat, 2 * r.max(), flip=not f, flat=True, lit=False)
    def pipe(s, pts, r, mat, bendr=None, flange='pl_galv', ends=(1, 1), seg=12, clamps=()):
        """a pipe from one thing to another: bends, a flange with bolts where it is joined on"""
        X = bend(pts, bendr or max(3 * r, .06)); s.tube(X, r, mat, seg, caps=False)
        for p, d, on in ((X[0], X[1] - X[0], ends[0]), (X[-1], X[-2] - X[-1], ends[1])):
            if on: d = unit(d); s.drum(p - d * .002, p + d * .016, r * 1.55 + .008, flange, 16, .002, .2, lit=False)
        for p in clamps: s.drum(np.array(p, float) - .01 * unit(np.array(pts[1], float) - pts[0]), np.array(p, float) + .01 * unit(np.array(pts[1], float) - pts[0]), r * 1.18, flange, 12, .001, .1, lit=False)
    def sheet(s, pts, mat, lit=None, two=False, size=None, uv=None):
        """a flat four-cornered plate seen from the side where the corners run against the clock"""
        p = np.array(pts, float); s.body += 1; G = np.array([[p[0], p[1]], [p[3], p[2]]]); u = np.array([[uv[0], uv[1]], [uv[3], uv[2]]], float) if uv is not None else None; size = size or np.linalg.norm(p[2] - p[0]); s.grid(G, mat, size, flat=True, lit=lit, uv=u)
        if two: s.grid(G, mat, size, flat=True, flip=True, lit=lit, uv=u)
    def done(s):
        """into the world: corners, pictures, colliders; .card of the new triangles and where each lies in its card (metres)"""
        g = lambda a: np.stack([a[..., 0], a[..., 2], -a[..., 1]], -1); P, N, U, Q = (np.concatenate(x) for x in (s.P, s.N, s.U, s.Q)); n = len(P); first = len(s.w.P); w = s.w
        w.mats = np.array(s.mats, np.float32); w.add(P=g(P), N=g(N), U=U, L=np.full((n, 3, 2), -1.0), M=np.concatenate(s.M), cls=np.concatenate(s.K), part=np.zeros(n, int), room=np.full(n, s.room), far=np.concatenate(s.F)); S = np.zeros(len(s.solid), w.solids.dtype)
        for i, (c, R, h, k) in enumerate(s.solid): S[i]['c'], S[i]['r'], S[i]['h'], S[i]['kind'] = g(c), np.concatenate([g(R[:, 0]), g(R[:, 1]), g(R[:, 2])]), np.maximum(h, 1e-4), k
        w.solids = np.concatenate([w.solids, S]); return first, np.concatenate(s.C), Q, np.concatenate(s.B)
