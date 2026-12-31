"""Cars: a small tall wagon, a delivery van and a hatchback of no make at all.

The body is one smooth solid (where a formula is 0), seen from the side, from above, from the front and from behind. Doors, windows and lamps are
drawn as outlines in those four views and cut out of the skin with their gaps, folded edges and what lies behind them.
X forward, Y to the left, Z up here; the game gets (Y, Z, X). Metres.
"""
import math
import numpy as np
from scipy.interpolate import PchipInterpolator as Curve
from scipy.spatial import Delaunay
from shapely.geometry import Polygon, LineString, Point, box as rect, MultiPolygon
from shapely.ops import unary_union
import shapely

smax = lambda a, b, k: np.where(np.abs(a - b) < k, np.maximum(a, b) + (k - np.abs(a - b)) ** 2 / (4 * k), np.maximum(a, b))


def curve(*p):
    p = sorted(p); c = Curve([q[0] for q in p], [q[1] for q in p], extrapolate=False)
    lo, hi = p[0], p[-1]
    return lambda x: np.where(x < lo[0], lo[1], np.where(x > hi[0], hi[1], c(np.clip(x, lo[0], hi[0]))))


KIND = dict(
    wagon=dict(hw=.737, wheels=(1.235, -1.225), r=.279, track=.638, sill=.215, belt=.985,
               tumble=curve((.18, .055), (.32, .022), (.52, .004), (.72, 0), (.93, .006), (1.05, .018), (1.35, .055), (1.72, .118)),
               taper=curve((1.72, .135), (1.55, .062), (1.25, .016), (.9, 0), (-1.1, 0), (-1.45, .022), (-1.70, .070)),
               roof=curve((1.75, .74), (1.64, .865), (1.45, .935), (1.17, .995), (1.05, 1.07), (.55, 1.565), (.36, 1.685), (.10, 1.735), (-.4, 1.752), (-1.2, 1.735), (-1.6, 1.69)),
               nose=curve((.18, 1.56), (.27, 1.655), (.45, 1.697), (.62, 1.692), (.78, 1.655), (.92, 1.59), (1.1, 1.5)),
               tail=curve((.18, 1.60), (.30, 1.675), (.50, 1.697), (.85, 1.690), (1.05, 1.668), (1.70, 1.560)),
               a=(1.03, .30), b=(.045, -.045), c=(-.93, -1.03), rear=-1.50, slide=True, cowl=1.10, lamp='tall', seats=(.18, -.72)),
    van=dict(hw=.737, wheels=(1.18, -1.22), r=.279, track=.638, sill=.235, belt=1.045,
             tumble=curve((.18, .045), (.32, .018), (.55, .003), (.80, 0), (1.00, .003), (1.12, .012), (1.45, .042), (1.86, .085)),
             taper=curve((1.72, .120), (1.55, .050), (1.25, .010), (.9, 0), (-1.2, 0), (-1.50, .012), (-1.70, .040)),
             roof=curve((1.75, .86), (1.66, .955), (1.52, 1.035), (1.40, 1.115), (1.00, 1.60), (.80, 1.775), (.52, 1.845), (0, 1.868), (-1.2, 1.862), (-1.62, 1.825)),
             nose=curve((.18, 1.60), (.28, 1.672), (.48, 1.697), (.72, 1.690), (.92, 1.650), (1.05, 1.58), (1.2, 1.48)),
             tail=curve((.18, 1.62), (.30, 1.685), (.50, 1.698), (.90, 1.695), (1.10, 1.685), (1.85, 1.615)),
             a=(1.33, .70), b=(.33, .24), c=(-.80, -.89), rear=-1.54, slide=True, cowl=1.40, lamp='round', seats=(.42, None)),
    hatch=dict(hw=.845, wheels=(1.290, -1.260), r=.300, track=.728, sill=.200, belt=.930,
               tumble=curve((.17, .060), (.30, .028), (.50, .008), (.68, 0), (.86, .006), (.98, .026), (1.22, .110), (1.52, .235)),
               taper=curve((1.98, .240), (1.80, .125), (1.50, .038), (1.1, .004), (.8, 0), (-1.0, 0), (-1.45, .030), (-1.75, .085), (-1.92, .160)),
               roof=curve((2.0, .64), (1.90, .765), (1.65, .865), (1.25, .945), (.98, 1.000), (.84, 1.06), (.25, 1.365), (.02, 1.445), (-.30, 1.492), (-.70, 1.495), (-1.20, 1.455), (-1.55, 1.390), (-1.72, 1.32)),
               nose=curve((.17, 1.78), (.28, 1.900), (.45, 1.955), (.60, 1.945), (.74, 1.885), (.85, 1.78), (1.0, 1.6)),
               tail=curve((.17, 1.72), (.32, 1.865), (.50, 1.905), (.72, 1.895), (.92, 1.840), (1.15, 1.720), (1.45, 1.540)),
               a=(.86, .10), b=(-.215, -.300), c=(-1.13, -1.24), rear=-1.52, slide=False, cowl=.94, lamp='wide', seats=(.02, -.86)))


class Car:
    def __init__(s, kind, coarse=1.0):
        s.k, s.K, s.c = kind, KIND[kind], coarse
        s.out = []                 # (points, normals, picture coordinates, triangles, material, bone)

    # ---- the solid
    def f(s, x, y, z):
        K, y = s.K, np.abs(y)
        side = y - (K['hw'] - K['tumble'](z) - K['taper'](x)) - .0055 * np.exp(-((z - K['belt'] + .115) / .022) ** 2) * np.clip((1.5 - np.abs(x)) * 4, 0, 1)
        q = np.maximum(np.minimum((z - .30) / 1.2, 1), 0)
        top = z - K['roof'](x) + .034 * (y / .6) ** 2
        fr = x - K['nose'](z) + (.075 + .05 * q) * (y / .7) ** 2.4
        re = -x - K['tail'](z) + (.035 + .02 * q) * (y / .7) ** 2.4
        return smax(smax(smax(side, top * .86, .105), fr, .13), smax(re, .19 - z, .02), .085)

    def grad(s, P, e=1e-3):
        g = np.stack([s.f(*(P + d * e).T) - s.f(*(P - d * e).T) for d in np.eye(3)], 1)
        return g / (np.linalg.norm(g, axis=1, keepdims=True) + 1e-12)

    def cast(s, o, d, far=1.6):
        """From inside outwards until the skin."""
        lo, hi = np.zeros(len(o)), np.full(len(o), far)
        for _ in range(34):
            m = (lo + hi) / 2; inside = s.f(*(o + d * m[:, None]).T) < 0
            lo, hi = np.where(inside, m, lo), np.where(inside, hi, m)
        return o + d * lo[:, None]

    # ---- the four views: two coordinates of a view to a point of the skin
    def on(s, view, q):
        q = np.asarray(q, float); n = len(q); a, b = q[:, 0], q[:, 1]
        z = np.zeros(n)
        if view == 'side': return s.cast(np.stack([a, z, b], 1), np.tile([0., 1, 0], (n, 1)), 1.2)
        if view == 'top': return s.cast(np.stack([a, b, z + .5], 1), np.tile([0., 0, 1], (n, 1)), 1.6)
        if view == 'front': return s.cast(np.stack([z + .3, a, b], 1), np.tile([1., 0, 0], (n, 1)), 1.9)
        return s.cast(np.stack([z - .3, a, b], 1), np.tile([-1., 0, 0], (n, 1)), 1.9)

    flat = dict(side=(0, 2), top=(0, 1), front=(1, 2), rear=(1, 2))

    def add(s, P, N, F, mat, uv=None, bone=0, both=False):
        P, N, F = np.asarray(P, float), np.asarray(N, float), np.asarray(F, int)
        if not len(F): return
        uv = P[:, :2] if uv is None else np.asarray(uv, float)
        g = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])
        turn = (g * (N[F].sum(1))).sum(1) < 0
        F = F.copy(); F[turn] = F[turn][:, ::-1]
        s.out.append((P, N, uv, F, mat, bone))

    def mirror(s, i0):
        for P, N, uv, F, m, b in s.out[i0:]:
            s.out.append((P * [1, -1, 1], N * [1, -1, 1], uv, F[:, ::-1], m, b)) if b == 0 else None

    # ---- outlines to triangles
    def fill(s, poly, step=.045, edge=.007):
        res = []; step, edge = step * s.c, max(edge * 2.4, .016) * s.c; poly = poly.simplify(.0005 * s.c)
        for g in (poly.geoms if hasattr(poly, 'geoms') else [poly]):
            if g.is_empty or g.geom_type != 'Polygon' or g.area < 1e-6: continue
            pts = [np.array(r.segmentize(edge).coords)[:-1] for r in [g.exterior, *g.interiors]]
            x0, y0, x1, y1 = g.bounds
            X, Y = np.meshgrid(np.arange(x0, x1, step), np.arange(y0, y1, step * .87)); X[1::2] += step / 2
            q = np.stack([X.ravel(), Y.ravel()], 1)
            for d, st in ((.55 * step, step), (edge * 1.3, step * .4)):          # finer towards the edges
                inn = g.buffer(-d)
                if st != step:
                    X, Y = np.meshgrid(np.arange(x0, x1, st), np.arange(y0, y1, st * .87)); X[1::2] += st / 2
                    q2 = np.stack([X.ravel(), Y.ravel()], 1); ring = inn.difference(g.buffer(-.55 * step))
                    q2 = q2[shapely.contains_xy(ring, q2[:, 0], q2[:, 1])] if not ring.is_empty else q2[:0]; pts.append(q2)
                elif not inn.is_empty: pts.append(q[shapely.contains_xy(inn, q[:, 0], q[:, 1])])
            Q = np.concatenate(pts); Q = Q[np.sort(np.unique(np.round(Q, 6), axis=0, return_index=True)[1])]
            T = Delaunay(Q).simplices; c = Q[T].mean(1)
            res.append((Q, T[shapely.contains_xy(g, c[:, 0], c[:, 1])], g))
        return res

    def skin(s, view, poly, mat, sink=0.0, step=.045, edge=.007, uv=None):
        for Q, T, _ in s.fill(poly, step, edge):
            P = s.on(view, Q); N = s.grad(P)
            s.add(P - N * sink, N, T, mat, Q if uv is None else uv(Q))

    def rim(s, view, poly, mat, a=0.0, b=.012, edge=.007, keep=None):
        """The folded edge of an outline, from depth a to b under the skin. keep: only where this says so."""
        edge = max(edge * 2.4, .016) * s.c; poly = poly.simplify(.0005 * s.c)
        for g in (poly.geoms if hasattr(poly, 'geoms') else [poly]):
            if g.is_empty or g.geom_type != 'Polygon': continue
            for r in [g.exterior, *g.interiors]:
                q = np.array(r.segmentize(edge).coords); P = s.on(view, q); N = s.grad(P)
                t = np.roll(P, -1, 0) - P; t[-1] = t[-2]
                W = np.cross(t, N); W /= np.linalg.norm(W, axis=1, keepdims=True) + 1e-9
                n = len(q); i = np.arange(n - 1)
                if keep is not None: i = i[keep(q[:-1]) & keep(q[1:])]
                F = np.concatenate([np.stack([i, i + 1, i + n], 1), np.stack([i + 1, i + n + 1, i + n], 1)])
                V = np.concatenate([P - N * a, P - N * b])
                for sg in (1, -1): s.add(V, np.concatenate([W, W]) * sg, F, mat)

    # ---- solid bits
    def lathe(s, prof, at, axis, mat, seg=48, bone=0, uvk=(1, 1), arc=None):
        """prof: (along the axis, radius), its outside to the right when going along it."""
        seg = max(6, int(seg / s.c * .8)); prof = np.array(prof, float); axis = np.array(axis, float); axis /= np.linalg.norm(axis)
        u = np.cross(axis, [0, 0, 1.]) if abs(axis[2]) < .9 else np.array([1., 0, 0]); u /= np.linalg.norm(u); w = np.cross(axis, u)
        th = np.linspace(*(arc or (0, 2 * math.pi)), seg + 1); c = np.cos(th)[:, None] * u + np.sin(th)[:, None] * w
        d = np.diff(prof, axis=0); nn = np.stack([-d[:, 1], d[:, 0]], 1); nn /= np.linalg.norm(nn, axis=1, keepdims=True) + 1e-12
        V, N, UV, F = [], [], [], []
        for k in range(len(d)):                 # flat between corners, round where the bend is small
            na = nn[k] if k == 0 or nn[k] @ nn[k - 1] < .72 else (nn[k] + nn[k - 1]) / np.linalg.norm(nn[k] + nn[k - 1])
            nb = nn[k] if k == len(d) - 1 or nn[k] @ nn[k + 1] < .72 else (nn[k] + nn[k + 1]) / np.linalg.norm(nn[k] + nn[k + 1])
            b = len(V) * (seg + 1)
            for p, q in ((prof[k], na), (prof[k + 1], nb)):
                V.append(np.array(at) + axis * p[0] + c * p[1]); N.append(axis * q[0] + c * q[1]); UV.append(np.stack([th / (2 * math.pi) * uvk[0], np.full(seg + 1, (k + (p is prof[k + 1])) * uvk[1])], 1))
            i = np.arange(seg)
            F += [np.stack([b + i, b + i + 1, b + i + seg + 1], 1), np.stack([b + i + 1, b + i + seg + 2, b + i + seg + 1], 1)]
        s.add(np.concatenate(V), np.concatenate(N), np.concatenate(F), mat, np.concatenate(UV), bone)

    def tube(s, pts, r, mat, seg=10, bone=0, closed=False):
        p = np.array(pts, float); seg = max(4, int(seg / s.c)); m_ = max(1, int(4 / s.c))
        if len(p) > 2 and not closed:
            t = np.linspace(0, len(p) - 1, (len(p) - 1) * m_ + 1); p = np.stack([Curve(np.arange(len(p)), p[:, k])(t) for k in range(3)], 1)
        n = len(p); d = np.roll(p, -1, 0) - np.roll(p, 1, 0)
        if not closed: d[0], d[-1] = p[1] - p[0], p[-1] - p[-2]
        d /= np.linalg.norm(d, axis=1, keepdims=True) + 1e-12
        up = np.array([0, 0, 1.]) if abs(d[0][2]) < .9 else np.array([1., 0, 0]); u = np.cross(d, up); u /= np.linalg.norm(u, axis=1, keepdims=True) + 1e-12; w = np.cross(d, u)
        th = np.linspace(0, 2 * math.pi, seg + 1); N = (u[:, None] * np.cos(th)[None, :, None] + w[:, None] * np.sin(th)[None, :, None])
        V = p[:, None] + N * r; F = []
        for i in range(n if closed else n - 1):
            j = np.arange(seg); a, b = i * (seg + 1), (i + 1) % n * (seg + 1)
            F += [np.stack([a + j, a + j + 1, b + j], 1), np.stack([a + j + 1, b + j + 1, b + j], 1)]
        s.add(V.reshape(-1, 3), N.reshape(-1, 3), np.concatenate(F), mat, None, bone)

    def pad(s, size, at, mat, r=.03, rot=(0, 0), bone=0, n=5, bulge=0):
        """A box with rounded edges (seats, mirrors, handles). rot: about Y, about Z, degrees."""
        n = 1 if s.c > 1.5 else 3 if max(size) > .3 or r > .025 else 2; h = np.array(size) / 2; r = min(r, *(h * .98)); V, N, F = [], [], []
        g = np.linspace(-1, 1, 2 * n + 2)
        for ax in range(3):
            for sg in (-1, 1):
                A, B = np.meshgrid(np.arange(2 * n + 2), np.arange(2 * n + 2), indexing='ij')
                q = np.zeros((2 * n + 2, 2 * n + 2, 3)); o = [(ax + 1) % 3, (ax + 2) % 3]
                for G, k in ((A, o[0]), (B, o[1])):
                    t = np.where(G <= n, -1 + G / n * 1.0, (G - n - 1) / n * 1.0)      # -1..0 on one rounding, 0..1 on the other
                    q[..., k] = np.sin(t * math.pi / 4) / math.cos(math.pi / 4) ; q[..., k] = np.clip(q[..., k], -1, 1)
                    q[..., k] = np.where(G <= n, -1, 1) * 1.0 * np.abs(q[..., k]) if False else q[..., k]
                q[..., ax] = sg
                nrm = q / np.linalg.norm(q, axis=2, keepdims=True)
                core = np.zeros_like(q)
                for G, k in ((A, o[0]), (B, o[1])): core[..., k] = np.where(G <= n, -1, 1) * (h[k] - r)
                core[..., ax] = sg * (h[ax] - r)
                p = core + nrm * r
                if bulge: p[..., ax] += sg * bulge * (1 - (p[..., o[0]] / h[o[0]]) ** 2) * (1 - (p[..., o[1]] / h[o[1]]) ** 2)
                b = sum(len(v) for v in V); V.append(p.reshape(-1, 3)); N.append(nrm.reshape(-1, 3)); m = 2 * n + 2
                i, j = np.meshgrid(np.arange(m - 1), np.arange(m - 1), indexing='ij'); a = (b + i * m + j).ravel()
                F += [np.stack([a, a + 1, a + m], 1), np.stack([a + 1, a + m + 1, a + m], 1)]
        V, N = np.concatenate(V), np.concatenate(N)
        ry, rz = (math.radians(q) for q in rot)
        R = np.array([[math.cos(rz), -math.sin(rz), 0], [math.sin(rz), math.cos(rz), 0], [0, 0, 1]]) @ np.array([[math.cos(ry), 0, math.sin(ry)], [0, 1, 0], [-math.sin(ry), 0, math.cos(ry)]])
        s.add(V @ R.T + at, N @ R.T, np.concatenate(F), mat, None, bone)


rnd = lambda p, r: p.buffer(-r).buffer(2 * r).buffer(-r)


def body(kind, coarse=1.0):
    c = Car(kind, coarse); K = c.K; W, hw, r = K['wheels'], K['hw'], K['r']; belt = K['belt']
    Xn, Xt = 1.60 if kind != 'hatch' else 1.84, -1.60 if kind != 'hatch' else -1.565
    # ---- the borders between the views, along the round corners
    xs = np.linspace(Xt, Xn, 220)
    rz = K['roof'](xs)
    edge = c.cast(np.stack([xs, np.full_like(xs, hw - K['taper'](xs) - K['tumble'](rz) - .26), rz - .26 / .86], 1), np.tile([0, .72, .69], (len(xs), 1)) / np.hypot(.72, .69), .8)
    zs = lambda top: np.linspace(.20, top, 70)
    corner = {}
    for sg, x in ((1, Xn), (-1, Xt)):
        z = zs(edge[-1 if sg > 0 else 0][2]); y0 = hw - K['taper'](np.full_like(z, x)) - K['tumble'](z) - .22
        d = edge[-1 if sg > 0 else 0] - np.array([sg * (abs(x) - .22), hw - K['taper'](np.array(x)) - K['tumble'](edge[-1 if sg > 0 else 0][2]) - .22, 0]); q = np.array([sg * .70, .71])
        corner[sg] = c.cast(np.stack([np.full_like(z, sg * (abs(x) - .24)), y0, z], 1), np.tile([q[0], q[1], 0] / np.hypot(*q), (len(z), 1)), .8)
        # it ends exactly where the upper border ends
        e = edge[-1 if sg > 0 else 0]; t = np.clip((z - z[-1] + .25) / .25, 0, 1)[:, None] ** 2; corner[sg] = corner[sg] + (e - corner[sg][-1]) * t
    side = Polygon([*edge[:, [0, 2]], *corner[1][::-1][:, [0, 2]], *corner[-1][:, [0, 2]]]).buffer(0)
    # upper edge of nose and tail, from the left corner over the middle to the right one
    def lip(e, zm):
        y = np.linspace(e[1], -e[1], 81); z = zm + (e[2] - zm) * (y / e[1]) ** 2
        return np.stack([y, z], 1)
    nz, tz = lip(edge[-1], edge[-1][2] + .012), lip(edge[0], edge[0][2] + .012)
    front = Polygon([*nz, *(corner[1][::-1][:, 1:] * [-1, 1]), *corner[1][:, 1:]]).buffer(0)
    rear = Polygon([*tz, *(corner[-1][::-1][:, 1:] * [-1, 1]), *corner[-1][:, 1:]]).buffer(0)
    nP, tP = c.on('front', nz), c.on('rear', tz)
    top = Polygon([*edge[:, :2], *nP[1:-1, :2], *(edge[::-1][:, :2] * [1, -1]), *tP[1:-1][::-1][:, :2]]).buffer(0)
    line = lambda *p, w=.0045: LineString(p).buffer(w / 2, cap_style=2, join_style=1)
    up = lambda x: float(np.interp(x, edge[:, 0], edge[:, 2]))          # height of the upper border there
    arch = lambda x: Point(x, r).buffer(r + .042, 48)
    # ---- the side
    a0, a1 = K['a']; b0, b1 = K['b']; c0, c1 = K['c']; x3 = K['rear']
    drop = .062
    roofline = [(x, up(x) - drop) for x in np.linspace(a1, c1 if kind != 'van' else x3, 24)]
    glass = Polygon([(a0 - .05, belt + .012), *[(x, up(x) - drop) for x in np.linspace(a1 + .05, x3 + .06, 40)], (x3 + .015, belt + (.03 if kind != 'hatch' else .20)), (c1 if kind == 'hatch' else x3 + .02, belt + .012)]).buffer(0)
    glass = rnd(glass, .028)
    pB = Polygon([(b0 + .012, belt - .1), (b1 - .012, belt - .1), (b1 - .03, 2), (b0 - .02, 2)])
    pC = Polygon([(c0 + .012, belt - .1), (c1 - .012, belt - .1), (c1 - .01, 2), (c0 + .0, 2)])
    pA = Polygon([(a0 - .27, belt - .1), (a0 - .315, belt - .1), (a0 - .315 - (.04 if kind != 'hatch' else .0), 2), (a0 - .27 - (.04 if kind != 'hatch' else .0), 2)])
    panes = glass.difference(unary_union([pB, pC, pA]))
    sill = K['sill'] + .085
    door = [line((a0 - .02, belt - .03), (a0 + .015, belt - .20), (a0 + .015, .62), (a0 - .09, sill + .03), (a0 - .14, sill), w=.0045),
            line(((b0 + b1) / 2, up(b0) - .02), ((b0 + b1) / 2, sill)), line((a0 - .14, sill), (c1 + (.35 if kind != 'van' else .30), sill)),
            line(*[(x, up(x) - .022) for x in np.linspace(a1 - .02, (c0 + c1) / 2, 30)]),
            line((a0 - .02, belt - .03), *[(x, z) for x, z in zip(np.linspace(a0 - .015, a1 - .02, 16), np.interp(np.linspace(a0 - .015, a1 - .02, 16), xs, [up(q) - .022 for q in xs]))])]
    if kind == 'hatch': door += [line(((c0 + c1) / 2, up(c0) - .022), ((c0 + c1) / 2, belt - .02), (-1.02, .72), (-.98, .60), (-.905, sill))]
    else: door += [line(((c0 + c1) / 2, up(c0) - .022), ((c0 + c1) / 2, .66), (-.90, sill)), line((c1 - .01, belt - .10), (x3 - .02, belt - .10), w=.011)]
    cut = [line((W[0] + .27, r + .10), (W[0] + .33, .56), (Xn + .1, .60 if kind != 'van' else .62)), line((W[1] - .24, r + .12), (W[1] - .29, .55), (Xt - .1, .57)),
           Point(-1.30 if kind != 'hatch' else -1.36, .80 if kind != 'hatch' else .78).buffer(.075).boundary.buffer(.002)]
    hold = unary_union([arch(W[0]), arch(W[1])])
    # the lamp at the corner reaches round it
    hl = dict(tall=Polygon([(1.42, .905), (1.80, .86), (1.80, .64), (1.50, .665)]), round=Polygon([(1.50, .90), (1.80, .90), (1.80, .68), (1.53, .69)]), wide=Polygon([(1.42, .845), (2.0, .80), (2.0, .665), (1.66, .672)]))[K['lamp']]
    tl = dict(tall=Polygon([(-1.52, 1.50), (-1.80, 1.50), (-1.80, .86), (-1.56, .86)]), round=Polygon([(-1.575, 1.02), (-1.80, 1.02), (-1.80, .64), (-1.575, .64)]), wide=Polygon([(-1.50, .965), (-2.0, .93), (-2.0, .72), (-1.62, .765)]))[K['lamp']]
    hl, tl = rnd(hl, .02), rnd(tl, .02)
    gaps = unary_union([*door, *cut])
    metal = side.difference(unary_union([glass, hold, hl, tl, gaps]))
    i0 = len(c.out)
    c.skin('side', metal, 'paint', step=.05); inner = lambda q: shapely.contains_xy(side.buffer(-.004), q[:, 0], q[:, 1])
    c.rim('side', metal, 'paint', 0, .012, keep=inner)
    c.skin('side', side.difference(unary_union([glass, hold, hl, tl])).intersection(gaps.buffer(.03)), 'gap', .0115, step=.05, edge=.02)
    c.skin('side', glass.difference(panes).difference(line((0, 0), (0, 0))), 'trim', .004, step=.05)
    for g in (panes.geoms if hasattr(panes, 'geoms') else [panes]):
        if g.area < .003: continue
        g = rnd(g.buffer(-.004), .02); c.skin('side', g.difference(g.buffer(-.014)), 'rubber', .003, step=.05); c.skin('side', g.buffer(-.012), 'glass', .006, step=.08, edge=.02)
        c.rim('side', g, 'rubber', .001, .012, edge=.012)
    c.rim('side', hold.intersection(side), 'dark', 0, .05, edge=.012, keep=inner)
    # ---- in the arches
    for x in W: c.lathe([(-.26, .02), (-.26, r + .043), (.035, r + .043)], (x, hw - .10, r), (0, 1, 0), 'dark', 40, arc=(-math.pi - .12, .12))
    # ---- a handle on each door, the mirror, the small lamp in the wing
    hz = belt - .125
    for x, w in ((b0 + .125, .15), (((c0 + c1) / 2 + .125) if kind == 'hatch' else b1 - .125, .15)):
        p = c.on('side', [[x, hz]])[0]; c.skin('side', Point(x - .01, hz).buffer(1).intersection(shapely.affinity.scale(Point(x - .012, hz).buffer(.034), 1.5, 1)), 'gap', -.0006, step=.02)
        c.pad((w, .018, .026), p + [0, .026, 0], 'paint', .009); c.pad((.02, .03, .022), p + [-w * .44, .010, 0], 'paint', .008); c.pad((.02, .03, .022), p + [w * .44, .010, 0], 'paint', .008)
    mx = a0 - .13; p = c.on('side', [[mx, belt + .03]])[0]
    c.pad((.075, .20, .135), p + [.015, .135, .055], 'paint', .036, (0, -8), bulge=.012); c.pad((.004, .165, .105), p + [-.030, .137, .055], 'mirror', .002, (0, -8)); c.pad((.06, .07, .045), p + [.02, .02, -.005], 'trim', .018)
    p = c.on('side', [[W[0] - .36 if kind == 'hatch' else W[0] - .32, .70]])[0]; c.pad((.05, .010, .022), p, 'amber', .005)
    if kind == 'van':
        for x in (a0 - .55,): pass
    else: c.tube([c.on('side', [[x, up(x) - .058]])[0] + [0, .004, 0] for x in np.linspace(a1 - .1, c0, 10)], .005, 'trim')
    # wheels: a tyre with its ribs, a rim, the hub and what is seen of the brake; bones 1-4
    c.mirror(i0)
    # ---- the front
    f = c.K['lamp']; ny = lambda q: q
    low = Polygon([(-.50, .285), (.50, .285), (.46, .405), (-.46, .405)]) if kind != 'van' else Polygon([(-.46, .27), (.46, .27), (.43, .36), (-.43, .36)])
    if kind == 'wagon': grill = Polygon([(-.40, .705), (.40, .705), (.42, .805), (-.42, .805)])
    elif kind == 'van': grill = Polygon([(-.36, .745), (.36, .745), (.36, .80), (-.36, .80)])
    else: grill = Polygon([(-.46, .445), (.46, .445), (.40, .60), (-.40, .60)])
    grill, low = rnd(grill, .02), rnd(low, .02)
    if K['lamp'] == 'tall': hf = Polygon([(.46, .875), (.80, .875), (.80, .645), (.47, .655)])
    elif K['lamp'] == 'round': hf = Polygon([(.44, .905), (.80, .905), (.80, .675), (.44, .675)])
    else: hf = Polygon([(.46, .775), (.95, .83), (.95, .668), (.50, .672)])
    hf = rnd(hf, .03); hfs = unary_union([hf, shapely.affinity.scale(hf, -1, 1, origin=(0, 0))])
    fog = unary_union([Point(q, .365 if kind != 'hatch' else .345).buffer(.042) for q in (-.60, .60)])
    bump = unary_union([line((-.9, .60 if kind != 'van' else .62), (-.47, .63), (.47, .63), (.9, .60 if kind != 'van' else .62)) if kind != 'hatch' else line((-.52, .672), (.52, .672))])
    m = front.difference(unary_union([grill, low, hfs, fog, bump]))
    c.skin('front', m, 'paint', step=.05); inner = lambda q: shapely.contains_xy(front.buffer(-.004), q[:, 0], q[:, 1])
    c.rim('front', m, 'paint', 0, .014, keep=inner); c.skin('front', front.intersection(bump.buffer(.03)).difference(hfs), 'gap', .0125, step=.05, edge=.02)
    for g, n in ((grill, 3 if kind != 'hatch' else 4), (low, 3)):
        c.skin('front', g, 'dark', .045, step=.06, edge=.02); c.rim('front', g, 'trim', 0, .046)
        x0, y0, x1, y1 = g.bounds
        for k in range(n):
            z = y0 + (y1 - y0) * (k + .5) / n; ys = np.linspace(-1, 1, 24) * min(abs(q[0]) for q in np.array(LineString([(-2, z), (2, z)]).intersection(g).coords))
            q = c.on('front', np.stack([ys, np.full_like(ys, z)], 1)); c.tube(q - [.016, 0, 0], .0075, 'chrome' if g is grill and kind == 'wagon' else 'trim', 8)
    c.skin('front', fog, 'lens', .004, step=.02); c.rim('front', fog, 'trim', 0, .03)
    # the lamps: a dark bowl, a bright dish and a small round lens in it, a cover of clear glass
    lamps(c, 'front', hf, front, kind); i1 = len(c.out)
    sidelamp = hl.intersection(side)
    if not sidelamp.is_empty: c.skin('side', sidelamp, 'clear', .001, step=.04); c.skin('side', sidelamp, 'bezel', .035, step=.04); c.rim('side', sidelamp, 'bezel', .001, .036, keep=lambda q: shapely.contains_xy(side.buffer(-.004), q[:, 0], q[:, 1]))
    sidetail = tl.intersection(side)
    if not sidetail.is_empty: c.skin('side', sidetail, 'redglass', .0005, step=.03); c.skin('side', sidetail, 'redbowl', .028, step=.05); c.rim('side', sidetail, 'redbowl', .0008, .029, keep=lambda q: shapely.contains_xy(side.buffer(-.004), q[:, 0], q[:, 1]))
    c.mirror(i1)
    # ---- behind
    rw = dict(wagon=Polygon([(-.56, 1.04), (.56, 1.04), (.50, 1.50), (-.50, 1.50)]), van=Polygon([(-.56, 1.09), (.56, 1.09), (.52, 1.60), (-.52, 1.60)]), hatch=Polygon([(-.56, .985), (.56, .985), (.44, 1.315), (-.44, 1.315)]))[kind]
    rw = rnd(rw, .04).intersection(rear.buffer(-.02))
    tf = dict(tall=Polygon([(.605, 1.50), (.9, 1.50), (.9, .86), (.605, .86)]), round=Polygon([(.60, 1.02), (.9, 1.02), (.9, .64), (.60, .64)]), wide=Polygon([(.50, .90), (.95, .955), (.95, .72), (.53, .755)]))[K['lamp']]
    tf = rnd(tf, .025).intersection(rear); tfs = unary_union([tf, shapely.affinity.scale(tf, -1, 1, origin=(0, 0))])
    gx = .60 if kind != 'hatch' else .50
    gate = unary_union([line((-gx, 2), (-gx, .60), (-gx + .06, .555), (gx - .06, .555), (gx, .60), (gx, 2)), line((-.9, .57), (-gx, .585)), line((.9, .57), (gx, .585))])
    well = rnd(Polygon([(-.24, .60), (.24, .60), (.24, .80), (-.24, .80)]), .02) if kind != 'hatch' else rnd(Polygon([(-.24, .335), (.24, .335), (.24, .525), (-.24, .525)]), .02)
    m = rear.difference(unary_union([rw, tfs, gate, well]))
    c.skin('rear', m, 'paint', step=.05); inner = lambda q: shapely.contains_xy(rear.buffer(-.004), q[:, 0], q[:, 1])
    c.rim('rear', m, 'paint', 0, .012, keep=inner); c.skin('rear', rear.intersection(gate.buffer(.03)).difference(unary_union([rw, tfs, well])), 'gap', .0115, step=.05, edge=.02)
    c.skin('rear', well, 'paint', .022, step=.05); c.rim('rear', well, 'paint', 0, .023)
    c.skin('rear', rw.difference(rw.buffer(-.035)), 'trim', .003, step=.05); c.skin('rear', rw.buffer(-.034), 'glass', .004, step=.08, edge=.02); c.rim('rear', rw, 'rubber', 0, .012)
    # a tail lamp: clear red over a bowl with a bright bar for every row of lamps
    c.skin('rear', tfs, 'redglass', .0005, step=.03); c.skin('rear', tfs, 'redbowl', .030, step=.05); c.rim('rear', tfs, 'redbowl', .0008, .031, keep=inner)
    for z in np.arange(tf.bounds[1] + .025, tf.bounds[3] - .01, .036):
        g = LineString([(0, z), (2, z)]).intersection(tf.buffer(-.012))
        if g.is_empty or g.geom_type != 'LineString': continue
        ys = np.linspace(g.coords[0][0], g.coords[-1][0], 9)
        for sg in (1, -1): c.tube(c.on('rear', np.stack([sg * ys, np.full(9, z)], 1)) + [.021, 0, 0], .009, 'reddish', 8)
    z0, z1 = tf.bounds[1], tf.bounds[3]
    for sg in (1, -1):                       # reversing lamp and direction lamp in the red
        q = rnd(rect(*sorted([sg * (tf.bounds[0] + .025), sg * (tf.bounds[0] + .115)]), 0, 0).buffer(0) if False else Polygon([(sg * (tf.bounds[0] + .03), z0 + .035), (sg * (tf.bounds[0] + .11), z0 + .035), (sg * (tf.bounds[0] + .11), z0 + .035 + (z1 - z0) * .20), (sg * (tf.bounds[0] + .03), z0 + .035 + (z1 - z0) * .20)]), .008)
        c.skin('rear', q, 'lens', -.0008, step=.02); c.skin('rear', shapely.affinity.translate(q, 0, (z1 - z0) * .24), 'amber', -.0008, step=.02)
    p = c.on('rear', [[.0, rw.bounds[1] - .035]])[0]; c.pad((.03, .055, .05), p, 'trim', .012); c.tube([p + [-.03, 0, 0], p + [-.035, .15, .015], p + [-.02, .36, .04]], .006, 'trim')
    # ---- above: bonnet, screen, roof
    ws0, ws1 = K['cowl'], a1 - .02
    yw = lambda x: np.interp(x, edge[:, 0], edge[:, 1])
    screen = Polygon([(ws0 - .03, -yw(ws0) + .055), (ws0 - .03, yw(ws0) - .055), *[(x, yw(x) - .040) for x in np.linspace(ws0 - .06, ws1, 12)], *[(x, -yw(x) + .040) for x in np.linspace(ws1, ws0 - .06, 12)]]).buffer(0)
    screen = rnd(screen, .03); cowl = rnd(Polygon([(ws0 + .075, -yw(ws0) + .03), (ws0 + .075, yw(ws0) - .03), (ws0 - .035, yw(ws0) - .03), (ws0 - .035, -yw(ws0) + .03)]), .02).difference(screen.buffer(.004))
    bon = [line((ws0 + .09, -yw(ws0) + .012), (ws0 + .09, yw(ws0) - .012)), *[line(*[(x, sg * (yw(x) - .012)) for x in np.linspace(ws0 + .09, Xn - .015, 16)]) for sg in (1, -1)]]
    if kind != 'van': bon.append(line(*[(x - .045, y) for x, y in nP[:, :2]]))
    rib = [line((ws1 - .16, sg * y), (Xt + .22, sg * y), w=.010) for sg in (1, -1) for y in (.16, .34)] if kind == 'van' else []
    seam = [line(*[(x, sg * (yw(x) - .035)) for x in np.linspace(ws1 - .05, Xt + .12, 30)], w=.008) for sg in (1, -1)]
    g = unary_union(bon + seam)
    m = top.difference(unary_union([screen, cowl, g, *rib]))
    c.skin('top', m, 'paint', step=.055); inner = lambda q: shapely.contains_xy(top.buffer(-.004), q[:, 0], q[:, 1])
    c.rim('top', m, 'paint', 0, .010, keep=inner); c.skin('top', top.intersection(unary_union([g, *rib]).buffer(.03)).difference(unary_union([screen, cowl])), 'gap', .0095, step=.06, edge=.02)
    c.skin('top', screen.difference(screen.buffer(-.045)), 'trim', .003, step=.06); c.skin('top', screen.buffer(-.044), 'glass', .004, step=.09, edge=.025); c.rim('top', screen, 'rubber', 0, .012)
    c.skin('top', cowl, 'dark', .012, step=.05); c.rim('top', cowl, 'trim', 0, .013)
    for y0, y1 in ((.42, -.10), (-.02, -.50)):       # wipers at rest
        q = c.on('top', [[ws0 + .01, y0], [ws0 - .025, y0 - .06], [ws0 - .055, (y0 + y1) / 2], [ws0 - .060, y1]]); c.tube(q + [0, 0, .012], .006, 'trim', 6); q = c.on('top', np.stack([np.linspace(ws0 - .048, ws0 - .066, 8), np.linspace(y0 - .04, y1, 8)], 1)); c.tube(q + [0, 0, .004], .004, 'rubber', 5)
    q = c.on('top', [[Xt + .30, 0]])[0]; c.tube([q, q + [-.07, 0, .10]], .0035, 'trim', 6)
    # ---- number plates
    for x, z, sg in ((c.on('front', [[0, .515 if kind != 'hatch' else .37]])[0][0] + .012, .515 if kind != 'hatch' else .37, 1), (c.on('rear', [[0, (well.bounds[1] + well.bounds[3]) / 2]])[0][0] + .010, (well.bounds[1] + well.bounds[3]) / 2, -1)):
        V = np.array([[x, sg * -.165 * -1, z - .0825], [x, sg * .165 * -1, z - .0825], [x, sg * .165 * -1, z + .0825], [x, sg * -.165 * -1, z + .0825]]); V[:, 1] *= 1
        c.add(V, np.tile([sg, 0, 0], (4, 1)), [[0, 1, 2], [0, 2, 3]], 'plate', [[1, 0], [0, 0], [0, 1], [1, 1]]); c.pad((.008, .336, .171), (x - sg * .006, 0, z), 'chrome', .003)
    inside(c, kind, belt)
    # ---- below
    c.pad((3.0 if kind != 'hatch' else 3.4, hw * 1.72, .05), (0, 0, .235), 'dark', .02)
    c.pad((.03, .9, .10), (W[0] - .4, 0, .19), 'dark', .01); c.tube([(-1.0, .3, .20), (Xt + .06, .36, .22), (Xt - .02, .36, .215)], .021, 'steel')
    for k, (x, sg) in enumerate(((W[0], 1), (W[0], -1), (W[1], 1), (W[1], -1))): wheel(c, kind, (x, sg * K['track'], r), sg, r, k + 1)
    return c


def lamps(c, view, hf, front, kind):
    for sg in (1, -1):
        h = hf if sg > 0 else shapely.affinity.scale(hf, -1, 1, origin=(0, 0)); h = h.intersection(front)
        c.skin(view, h, 'clear', .0005, step=.05); c.skin(view, h, 'bezel', .055, step=.05); c.rim(view, h, 'bezel', .001, .056, keep=lambda q: shapely.contains_xy(front.buffer(-.004), q[:, 0], q[:, 1]))
        y0, z0, y1, z1 = h.bounds; zc = (z0 + z1) / 2; w = y1 - y0
        spots = [(.34, .072), (.74, .040)] if kind == 'wagon' else [(.42, .098)] if kind == 'van' else [(.30, .052), (.60, .052)]
        for t, r in spots:
            y = y0 + w * t if sg > 0 else y1 - w * t
            p = c.on(view, [[y, zc]])[0]; d = p.copy(); d[0] = c.on(view, [[y + r * 1.1 * math.cos(q), zc + r * 1.1 * math.sin(q)] for q in np.linspace(0, 6.3, 13)])[:, 0].min() - .050
            c.lathe([(.040, r), (.018, r * .93), (.004, r * .66), (.0, r * .42)], d, (1, 0, 0), 'dish', 40); c.lathe([(.0, r * .44), (.022, r * .42), (.034, r * .30), (.040, .0)], d, (1, 0, 0), 'lens', 32); c.lathe([(.040, r), (.043, r * 1.06), (.036, r * 1.10), (.0, r * 1.10)], d, (1, 0, 0), 'chrome', 40)


def inside(c, kind, belt):
    """What is seen through the glass: seats, dashboard, wheel, linings."""
    K = c.K; hw = K['hw']; f, b = K['seats']; w = .47 if kind != 'hatch' else .50; y = .335 if kind != 'hatch' else .37; fl = .42
    for x, two in ((f, True), (b, True)):
        if x is None: continue
        for sg in (1, -1):
            c.pad((.50, w, .17), (x + .02, sg * y, fl + .10), 'cloth', .06, (-7, 0), bulge=.015); c.pad((.15, w * .96, .62), (x - .30, sg * y, fl + .43), 'cloth', .06, (-17, 0), bulge=.02); c.pad((.09, .25, .17), (x - .41, sg * y, fl + .83), 'cloth', .04, (-12, 0), bulge=.01)
            c.tube([(x - .39, sg * y - .05, fl + .68), (x - .40, sg * y - .05, fl + .78)], .006, 'chrome', 6); c.tube([(x - .39, sg * y + .05, fl + .68), (x - .40, sg * y + .05, fl + .78)], .006, 'chrome', 6)
    d = f + .68
    c.pad((.34, hw * 1.72, .26), (d + .10, 0, belt - .10), 'trim', .07, (6, 0)); c.pad((.10, .34, .20), (d - .06, 0, belt - .10), 'trim', .03); c.pad((.02, .22, .13), (d - .115, 0, belt - .045), 'mirror', .006)
    c.pad((.16, .30, .10), (d - .05, -y, belt + .045), 'trim', .04)
    # the wheel, on the right as here
    o = np.array([d - .26, -y, belt - .06]); ax = np.array([-math.cos(.42), 0, math.sin(.42)]); u = np.array([0, 1., 0]); v = np.cross(ax, u); th = np.linspace(0, 2 * math.pi, 41)[:-1]
    c.tube([o + (u * math.cos(t) + v * math.sin(t)) * .178 for t in th], .0145, 'trim', 10, closed=True); c.pad((.05, .13, .11), o - ax * .02, 'trim', .03, (24, 0))
    for t in (0, math.pi, 1.5 * math.pi): c.tube([o - ax * .01, o + (u * math.cos(t) + v * math.sin(t)) * .175], .012, 'trim', 6)
    c.tube([o - ax * .02, o - ax * .30], .03, 'trim', 10)
    for sg in (1, -1): c.pad((1.9, .03, belt - .36), (-.05, sg * (hw - .075), (belt + .30) / 2 - .02), 'trim', .012)
    if kind == 'van': c.pad((1.75, 1.22, .03), (-.68, 0, .60), 'trim', .01); c.pad((.62, .50, .42), (-.95, .28, .84), 'card', .006); c.pad((.45, .42, .30), (-.95, -.32, .78), 'card', .006); c.pad((.40, .36, .26), (-.92, .28, 1.19), 'card', .006); c.pad((.02, 1.2, .5), (.02, 0, .95), 'trim', .01)
    c.tube([(d + .02, 0, belt + .50 if kind != 'hatch' else belt + .36), (d - .02, 0, belt + .47 if kind != 'hatch' else belt + .34)], .008, 'trim', 6); c.pad((.03, .22, .06), (d - .06, 0, belt + (.46 if kind != 'hatch' else .33)), 'trim', .014)


def wheel(c, kind, at, sg, r, bone):
    ax = (0, sg, 0); w = .0775 if kind != 'hatch' else .0925; R = r * .655
    # tyre: bead, side with its bulge, shoulder, tread with four grooves
    side = [(w * .80, R * .985), (w * .97, R * 1.05), (w * 1.05, r * .80), (w * 1.02, r * .90), (w * .90, r * .965), (w * .76, r * .988)]
    tread = []
    for x in (.70, .42, .14, -.14, -.42, -.70): tread += [(w * (x + .07), r * .9965), (w * (x + .055), r * .972), (w * (x - .055), r * .972), (w * (x - .07), r * .9965)]
    prof = side + [(a, q + .0015 * (1 - (a / w) ** 2)) for a, q in tread] + [(-a, q) for a, q in side[::-1]]
    c.lathe(prof, at, ax, 'tyre', 72, bone)
    # rim
    c.lathe([(-w * .8, R * .985), (w * .55, R * .93), (w * .74, R * .955), (w * .88, R * 1.005), (w * .86, R * 1.02), (w * .78, R * 1.0)][::-1], at, ax, 'alloy', 60, bone); c.lathe([(w * .60, R * .925), (-w * .4, R * .90)], at, ax, 'alloy', 48, bone)
    c.lathe([(-.018, 0), (-.018, R * .70), (-.030, R * .70)][::-1], at, ax, 'steel', 40, bone)
    a = np.array(at, float); A = np.array([0, sg, 0.])
    n, wd = dict(wagon=(7, .20), van=(8, .0), hatch=(10, .13))[kind]
    if kind == 'van':                                   # a steel wheel with its holes and a small cap
        c.lathe([(w * .56, R * .93), (w * .40, R * .80), (w * .50, R * .60), (w * .34, R * .40), (w * .36, R * .30), (w * .60, R * .28), (w * .66, R * .18), (w * .67, 0)], at, ax, 'steelp', 60, bone)
        for k in range(n):
            t = 2 * math.pi * (k + .5) / n; q = a + A * (w * .47) + np.array([math.cos(t), 0, math.sin(t)]) * R * .72; c.lathe([(.006, .0), (.006, R * .085), (-.004, R * .10)][::-1], q, ax, 'dark', 16, bone)
    else:
        for k in range(n):
            t = 2 * math.pi * k / n; d = np.array([math.cos(t), 0, math.sin(t)]); e = np.array([-math.sin(t), 0, math.cos(t)])
            V, N, F = [], [], []; m = 9
            for i in range(m):
                q = i / (m - 1); rr = R * (.16 + .80 * q); hw_ = R * wd * (.62 + .55 * abs(q - .35) ** 1.5 * 1.6) * .5; dep = w * (.62 - .10 * q + .12 * q * q)
                for j, (s_, z_) in enumerate(((-1, -.026), (-1, -.006), (-.72, 0), (.72, 0), (1, -.006), (1, -.026))):
                    V.append(a + A * (dep + z_) + d * rr + e * (s_ * hw_)); N.append(A * (0 if j in (0, 5) else .7 if j in (1, 4) else 1) + e * ((-1 if j < 3 else 1) * (1 if j in (0, 5) else .7 if j in (1, 4) else .15)))
                if i: F += [[(i - 1) * 6 + j, (i - 1) * 6 + j + 1, i * 6 + j] for j in range(5)] + [[(i - 1) * 6 + j + 1, i * 6 + j + 1, i * 6 + j] for j in range(5)]
            c.add(V, np.array(N) / np.linalg.norm(N, axis=1, keepdims=True), F, 'alloy', None, bone)
        c.lathe([(w * .40, R * .24), (w * .60, R * .22), (w * .64, R * .16), (w * .66, 0)], at, ax, 'alloy', 40, bone)
        for k in range(4):
            t = 2 * math.pi * (k + .5) / 4; c.lathe([(.0, .0095), (.012, .009), (.014, 0)], a + A * (w * .56) + np.array([math.cos(t), 0, math.sin(t)]) * R * .185, ax, 'steel', 6, bone)


if __name__ == '__main__':
    import sys, time, collections
    for k in sys.argv[1:] or KIND:
        for q in (1.0, 3.0):
            t = time.time(); c = body(k, q); n = collections.Counter()
            for o in c.out: n[o[4]] += len(o[3])
            print(k, q, sum(n.values()), 'triangles', round(time.time() - t, 1), 's', n.most_common(7))
