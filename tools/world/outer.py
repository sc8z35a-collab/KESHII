"""What lies round the town (A-77): it ended at four barriers, and behind them stood one plain box of a house on each empty lot. Now a ring road leads
round all of it, 240 by 165 metres, with houses that are lived in on both sides, a large park, a school, fields and a river with a bridge; everywhere
one can walk. Whole lots are taken over from the town (as they were modelled there, with their bicycles and washing), painted differently, and set
along the new streets. outer.py <folder with the town as it was> -> assets/outer.kwld and the town without its old surroundings.
Coordinates as in the builders: x east, y north, z up."""
import json, math, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kw, again
from shape import Work, rot, unit, bend
G = -3.845; HERE = os.path.dirname(os.path.abspath(__file__))
CORE = (-112.6, 46.0, -48.0, 62.0)                                    # the town as it stays
RING = (-186.0, 186.0, -94.0, 122.0)                                  # what is built anew round it
E1, W1, N1, S1 = 100.0, -140.0, 96.0, -68.0                           # the middle lines of the ring road
b2g = lambda a: np.stack([a[..., 0], a[..., 2], -a[..., 1]], -1); g2b = lambda a: np.stack([a[..., 0], -a[..., 2], a[..., 1]], -1)
class Town:
    """the town taken apart, to take lots from it"""
    def __init__(s, src):
        s.w = w = kw.World('town', src + '/town.kwld'); s.b = b = w.bodies(); n = b.max() + 1; s.P, s.N = g2b(w.P), g2b(w.N); s.lo = np.full((n, 3), 9e9); s.hi = -s.lo
        for k in range(3): np.minimum.at(s.lo, b, s.P[:, k]); np.maximum.at(s.hi, b, s.P[:, k])
        s.c, s.s = (s.lo + s.hi) / 2, (s.hi - s.lo).max(1); s.ch = again.charts(w); s.M = np.zeros(n, int); s.M[b] = w.M; s.names = {int(k): v for k, v in json.load(open(HERE + '/town_names.json')).items()}
        s.sc = g2b(w.solids['c'].astype(float))
    def cut(s, x0, x1, y0, y1, small=.12, large=12.0, low=-9, drop=(), high=99):
        """numbers of the triangles and colliders of what stands between there"""
        c = s.c; q = (c[:, 0] > x0) & (c[:, 0] < x1) & (c[:, 1] > y0) & (c[:, 1] < y1) & (s.s > small) & (s.s < large) & (s.hi[:, 2] > G + low) & (s.lo[:, 2] < G + high)
        for d in drop: q &= ~((c[:, 0] > d[0]) & (c[:, 0] < d[1]) & (c[:, 1] > d[2]) & (c[:, 1] < d[3]))
        e = s.sc; z = (e[:, 0] > x0) & (e[:, 0] < x1) & (e[:, 1] > y0) & (e[:, 1] < y1) & (s.w.solids['h'].max(1) < large / 2) & (e[:, 2] + .05 > G + low)
        for d in drop: z &= ~((e[:, 0] > d[0]) & (e[:, 0] < d[1]) & (e[:, 1] > d[2]) & (e[:, 1] < d[3]))
        return np.where(q[s.b])[0], np.where(z)[0]
class Yard(Work):
    """a Work into which pieces of the town can be set"""
    def __init__(s, town, names, scale): super().__init__(town.w, names, scale); s.town = town; s.st = []; s.ss = []
    def stamp(s, part, at, yaw=0, origin=(0, 0), paint=None, dz=0.0):
        """part: (triangles, colliders) of the town; origin: the point of the town that comes to `at`; paint: material -> material"""
        t, z = part; R = rot(yaw); o = np.array([*origin, 0.0]); p = np.array([*at, dz]); m = s.town.w.M[t]
        if paint: m = np.array([paint.get(i, i) for i in range(len(s.mats) + 1)])[m]
        s.st.append((t, R, o, p, m, len(s.st)))
        for i in z:
            q = s.town.w.solids[i]; r = q['r'].reshape(3, 3).astype(float); A = np.stack([g2b(r[k]) for k in range(3)], 1); s.solid.append((R @ (s.town.sc[i] - o) + p, R @ A, q['h'].astype(float), int(q['kind'])))
    def finish(s, name):
        """everything as a sector of its own"""
        T = s.town; w = kw.World.__new__(kw.World); w.name = name; w.mats = np.array(s.mats, np.float32); w.lights = T.w.lights[:0].copy(); w.probes = T.w.probes[:0].copy(); w.parts = ['']; out = {k: [] for k in w.KEYS}; Q, C = [], []; cc = s.cards
        if s.P:
            P, N = np.concatenate(s.P), np.concatenate(s.N); n = len(P); out['P'].append(b2g(P)); out['N'].append(b2g(N)); out['U'].append(np.concatenate(s.U)); out['M'].append(np.concatenate(s.M)); out['cls'].append(np.concatenate(s.K)); out['part'].append(np.zeros(n, int)); out['room'].append(np.zeros(n, int)); out['far'].append(np.concatenate(s.F)); Q.append(np.concatenate(s.Q)); C.append(np.concatenate(s.C))
        nc = T.ch.max() + 1
        for t, R, o, p, m, i in s.st:
            out['P'].append(b2g((T.P[t] - o) @ R.T + p)); out['N'].append(b2g(T.N[t] @ R.T)); out['U'].append(T.w.U[t]); out['M'].append(m); out['cls'].append(T.w.cls[t]); out['part'].append(np.zeros(len(t), int)); out['room'].append(np.zeros(len(t), int)); out['far'].append(T.w.far[t]); Q.append(T.w.L[t] * 4096 / 13.0); k = T.ch[t]; C.append(np.where(k >= 0, k + cc + i * nc, -1))
        for k in out:
            if k != 'L': setattr(w, k, np.concatenate(out[k]))
        w.L = np.full((len(w.P), 3, 2), -1.0); S = np.zeros(len(s.solid), T.w.solids.dtype)
        for i, (c, R, h, k) in enumerate(s.solid): S[i]['c'], S[i]['r'], S[i]['h'], S[i]['kind'] = b2g(c), np.concatenate([b2g(R[:, 0]), b2g(R[:, 1]), b2g(R[:, 2])]), np.maximum(h, 1e-4), k
        w.solids = S; C = np.concatenate(C); _, C2 = np.unique(C, return_inverse=True); C2 = C2.ravel(); C2 = np.where(C >= 0, C2, -1); return w, C2, np.concatenate(Q)
# ------------------------------------------------------------------------------------------------ streets
def slab(s, x0, x1, y0, y1, m, z=.0, t=.10, kind=1, turn=False): s.box(((x0 + x1) / 2, (y0 + y1) / 2, z - t / 2), (x1 - x0, y1 - y0, t), m, 0, solid=kind, skip='-z', turn=turn)
def street(s, a, b, w=6.0, side=1.6, line=True, cuts=(), walks=(1, 1)):
    """a straight street from a to b (along x or y), with pavements, kerbs, gutters and lines; cuts: where another one comes in (from, to, which side)"""
    a, b = np.array(a, float), np.array(b, float); d = unit(b - a); L = np.linalg.norm(b - a); ax = abs(d[0]) > .5; n = np.array([-d[1], d[0]])
    def q(u0, u1, v0, v1, m, z, t, kind=None):
        p, r = a + d * u0 + n * v0, a + d * u1 + n * v1; x0, x1, y0, y1 = min(p[0], r[0]), max(p[0], r[0]), min(p[1], r[1]), max(p[1], r[1]); s.box(((x0 + x1) / 2, (y0 + y1) / 2, z - t / 2), (x1 - x0, y1 - y0, t), m, 0, solid=kind, skip='-z')
    k = max(1, int(round(L / 30)))
    for i in range(k): q(L * i / k, L * (i + 1) / k, -w / 2, w / 2, 'ou_asph', 0, .10, 1)
    for j, sg in enumerate((1, -1)):
        if not walks[j]: continue
        cut = sorted((c[0], c[1]) for c in cuts if c[2] in (0, sg)); u = 0; runs = []
        for c0, c1 in cut + [(L, L)]:
            if c0 > u + .3: runs.append((u, c0))
            u = max(u, c1)
        for u0, u1 in runs:
            m = max(1, int(round((u1 - u0) / 30)))
            for i in range(m): x, y = u0 + (u1 - u0) * i / m, u0 + (u1 - u0) * (i + 1) / m; lo, hi = sorted((sg * (w / 2 + .14), sg * (w / 2 + side))); q(x, y, lo, hi, 'ou_walk', .12, .22, 1)
            lo, hi = sorted((sg * (w / 2), sg * (w / 2 + .16))); q(u0, u1, lo, hi, 'ou_conc', .135, .20); lo, hi = sorted((sg * (w / 2 - .45), sg * (w / 2))); q(u0, u1, lo, hi, 'ou_conc', .014, .02)
        if line:
            for u0, u1 in runs: lo, hi = sorted((sg * (w / 2 - .81), sg * (w / 2 - .69))); q(u0, u1, lo, hi, 'ou_line', .007, .004)
    if line:
        u = 1.5
        while u < L - 3:
            if not any(c[0] - 2 < u < c[1] + 1 for c in cuts): q(u, u + 3, -.06, .06, 'ou_line', .007, .004)
            u += 6
    for u in np.arange(6, L - 3, 9.0):
        if any(c[0] - 1 < u < c[1] + 1 for c in cuts): continue
        for sg in (1, -1): p = a + d * u + n * sg * (w / 2 - .22); s.box((*p, .008), ((.50, .34, .014) if ax else (.34, .50, .014)), 'ou_galv', 0); [s.box((*(p + n * (-.13 + i * .052)), .0165), ((.44, .022, .004) if ax else (.022, .44, .004)), 'ou_black', 0, lit=False) for i in range(6)]
def zebra(s, x, y, along, w=6.0, n=6):
    for i in range(n): u = -w / 2 + .55 + i * (w - 1.0) / (n - 1) * .98; s.box((x + (0 if along == 'x' else u), y + (u if along == 'x' else 0), .0075), ((2.8, .45, .004) if along == 'x' else (.45, 2.8, .004)), 'ou_line', 0)
def rail(s, pts, h=.95, m='ou_white', gap=2.0):
    for a, b in zip(pts, pts[1:]):
        a, b = np.array([*a, .12] if len(a) == 2 else a, float), np.array([*b, .12] if len(b) == 2 else b, float); L = np.linalg.norm(b - a); k = max(1, int(round(L / gap)))
        for z in (.35, .62, h - .03): s.tube([a + [0, 0, z], b + [0, 0, z]], .022, m, 8, 3, lit=False)
        for i in range(k + 1): p = a + (b - a) * i / k; s.tube([p, p + [0, 0, h]], .034, m, 8, 3, lit=False)
        d = b - a; s.block((a + b) / 2 + [0, 0, h / 2], (L, .06, h + .1), 7, rot(math.degrees(math.atan2(d[1], d[0]))))
def fence(s, pts, h=1.1, m='ou_green', step=.16, foot=True):
    """bars on a low wall"""
    for a, b in zip(pts, pts[1:]):
        a, b = np.array(a, float), np.array(b, float); L = np.linalg.norm(b - a); y = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])); c = (a + b) / 2
        if foot: s.box((*c, .12), (L, .16, .30), 'ou_conc', .01, y)
        for z in (.38, h): s.box((*c, z), (L, .035, .035), m, 0, y)
        for i in range(int(L / step)): p = a + (b - a) * (i + .5) / int(L / step); s.box((*p, h / 2 + .19), (.018, .018, h - .38), m, 0, y, lit=False, size=1.2)
        for i in range(int(L / 2) + 1): p = a + (b - a) * i / int(L / 2); s.box((*p, h / 2 + .05), (.05, .05, h + .1), m, .004, y)
        s.block((*c, h / 2), (L, .08, h + .2), 7, rot(y))
# ------------------------------------------------------------------------------------------------ the park
def bench(s, x, y, yaw):
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array([x, y, 0]) + T, R @ rot(yaw)
    for i in range(4): s.box((0, -.18 + i * .105, .42), (1.5, .09, .035), 'ou_plank', .005)
    for i in range(3): s.box((0, .20 + i * .012, .54 + i * .13), (1.5, .025, .09), 'ou_plank', .005, roll=-8)
    for u in (-.6, .6): s.box((u, 0, .20), (.06, .42, .40), 'ou_dark', .008); s.box((u, .235, .60), (.06, .05, .50), 'ou_dark', .006, roll=-8)
    s.block((0, 0, .22), (1.5, .45, .44), 3); s.block((0, .22, .6), (1.5, .08, .5), 3); s.T, s.R = T, R
def swings(s, x, y, yaw, n=2, h=2.4):
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array([x, y, 0]) + T, R @ rot(yaw); w = n * 1.5 + .5
    for u in (-w / 2, w / 2): [s.tube([(u, 0, h), (u, a * .95, 0)], .04, 'ou_yel', 12, 2.4, lit=True) for a in (-1, 1)]
    s.tube([(-w / 2 - .1, 0, h), (w / 2 + .1, 0, h)], .045, 'ou_yel', 12, 3, lit=True); rail(s, [(-w / 2, -2.6, 0), (w / 2, -2.6, 0)], .65, 'ou_blue', 1.6); s.T, s.R = T, R       # seats and chains move: the game draws them
def slide(s, x, y, yaw, h=2.3):
    """a tower with a roof, steps behind, a chute in front and a tube of bars beside it"""
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array([x, y, 0]) + T, R @ rot(yaw)
    for a in (-.62, .62):
        for b in (-.62, .62): s.box((a, b, (h + 1.95) / 2), (.11, .11, h + 1.95), 'ou_red', .01, solid=5)
    s.box((0, 0, h - .03), (1.30, 1.30, .07), 'ou_plank', .004, solid=3)
    for a, b, c, d in ((-.62, 0, .05, 1.2), (.62, 0, .05, 1.2)): s.box((a, b, h + .45), (c, d, .75), 'ou_blue', .01, solid=5)
    G_ = np.array([[(x_, -.95, h + 1.72 + 0), (x_, 0, h + 2.32), (x_, .95, h + 1.72)] for x_ in (-.95, .95)]); [s.grid(G_[:, i:i + 2], 'ou_yel', 2, flat=True, flip=f) for i in (0, 1) for f in (False, True)]
    n = 8
    for i in range(n): s.box((0, .70 + (n - i) * .235, h * (i + .5) / n * .97), (1.0, .27, .05), 'ou_plank', .004, solid=3)
    for a in (-.54, .54): s.box((a, .70 + 4.4 * .235, h / 2 - .02), (.05, math.hypot(n * .235, h), .18), 'ou_red', .004, roll=-math.degrees(math.atan2(h, n * .235))); s.tube([(a, .62, h + .85), (a, .70 + n * .235, .95)], .022, 'ou_red', 8, 2); s.tube([(a, .70 + n * .235, 0), (a, .70 + n * .235, .95)], .022, 'ou_red', 8, 2)
    pr = [(-.62, h), (-1.0, h - .12), (-3.3, .55), (-3.8, .33), (-4.5, .28)]; X = bend([(0, a, b) for a, b in pr], .25, 5); V = []
    for v, dz in ((-.30, .20), (-.28, .02), (-.20, 0), (.20, 0), (.28, .02), (.30, .20)): V.append([(v, p[1], p[2] + dz) for p in X])
    V = np.array(V); s.grid(V, 'ou_galv', 4, flip=False); s.grid(V, 'ou_galv', 4, flip=True, lit=False)
    for a, b in zip(pr, pr[1:]): L = math.hypot(b[0] - a[0], b[1] - a[1]); s.block((0, (a[0] + b[0]) / 2, (a[1] + b[1]) / 2 - .02), (.58, L, .05), 5, rot(0, 0, math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])) + 180))
    s.box((0, -4.3, .13), (.44, .05, .26), 'ou_red', .004); s.T, s.R = T, R
def gym(s, x, y, yaw, n=(4, 4, 4), c=.55):
    """a climbing frame"""
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array([x, y, 0]) + T, R @ rot(yaw); m = ('ou_blue', 'ou_yel', 'ou_red'); X, Y, Z = n
    o = np.array([-X * c / 2, -Y * c / 2, 0])
    for i in range(X + 1):
        for j in range(Y + 1):
            top = Z if 0 < i < X and 0 < j < Y else Z - 1; s.tube([o + [i * c, j * c, 0], o + [i * c, j * c, top * c]], .019, m[0], 8, 2, lit=False)
    for k in range(1, Z + 1):
        lo, hi = (0, None) if k < Z else (1, -1)
        for j in range(lo, Y + 1 - lo): s.tube([o + [lo * c, j * c, k * c], o + [(X - lo) * c, j * c, k * c]], .019, m[1], 8, 2, lit=False)
        for i in range(lo, X + 1 - lo): s.tube([o + [i * c, lo * c, k * c], o + [i * c, (Y - lo) * c, k * c]], .019, m[2], 8, 2, lit=False)
    s.block((0, 0, Z * c / 2), (X * c, Y * c, Z * c), 5); s.T, s.R = T, R
def spring(s, x, y, yaw, m):
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array([x, y, 0]) + T, R @ rot(yaw); t = np.linspace(0, 10 * np.pi, 90); s.tube(np.stack([.085 * np.cos(t), .085 * np.sin(t), .03 + t / t[-1] * .32], 1), .014, 'ou_dark', 6, .4, lit=False); s.box((0, 0, .015), (.34, .34, .03), 'ou_dark', .004)
    s.box((0, 0, .46), (.74, .17, .22), m, .07); s.box((.34, 0, .72), (.24, .13, .36), m, .05, pitch=12); s.box((.46, 0, .84), (.24, .12, .14), m, .05); s.box((-.05, 0, .585), (.30, .19, .035), 'ou_dark', .012); s.tube([(.30, -.19, .74), (.30, .19, .74)], .014, 'ou_galv', 8, .4, lit=False); [s.tube([(.10, a * .10, .42), (.10, a * .24, .40)], .016, 'ou_galv', 8, .3, lit=False) for a in (-1, 1)]; s.block((0, 0, .4), (.8, .3, .8), 3); s.T, s.R = T, R
def seesaw(s, x, y, yaw):
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array([x, y, 0]) + T, R @ rot(yaw); [s.tube([(0, a * .22, .55), (b * .25, a * .24, 0)], .028, 'ou_blue', 10, 1, lit=False) for a in (-1, 1) for b in (-1, 1)]; s.tube([(0, -.28, .55), (0, .28, .55)], .03, 'ou_galv', 10, .6, lit=False); s.box((0, 0, .60), (3.4, .22, .05), 'ou_red', .01, pitch=9, solid=3)
    for a in (-1, 1): s.tube(bend([(a * 1.25, -.16, .62 - a * .2), (a * 1.25, -.16, .86 - a * .2), (a * 1.25, .16, .86 - a * .2), (a * 1.25, .16, .62 - a * .2)], .05), .014, 'ou_galv', 8, .5, lit=False)
    s.T, s.R = T, R
def bars(s, x, y, yaw):
    """three bars to turn on, each higher than the last, and a ladder to hang from"""
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array([x, y, 0]) + T, R @ rot(yaw)
    for i, h in enumerate((.9, 1.15, 1.4)): s.tube([(i * 1.6, 0, h), ((i + 1) * 1.6, 0, h)], .016, 'ou_galv', 10, 1.6, lit=False); s.tube([(i * 1.6, 0, 0), (i * 1.6, 0, h + .05)], .035, 'ou_green', 10, 1.4); s.block((i * 1.6 + .8, 0, h), (1.6, .05, .05), 7)
    s.tube([(4.8, 0, 0), (4.8, 0, 1.45)], .035, 'ou_green', 10, 1.4)
    for a in (0, .7): s.tube(bend([(6.2, a, 0), (6.2, a, 2.05), (9.0, a, 2.05), (9.0, a, 0)], .2), .03, 'ou_yel', 10, 3)
    for i in range(9): s.tube([(6.45 + i * .29, 0, 2.05), (6.45 + i * .29, .7, 2.05)], .016, 'ou_galv', 8, .7, lit=False)
    s.T, s.R = T, R
def goal(s, x, y, yaw, w=3.0, h=2.0, d=1.0):
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array([x, y, 0]) + T, R @ rot(yaw); s.tube(bend([(-w / 2, 0, 0), (-w / 2, 0, h), (w / 2, 0, h), (w / 2, 0, 0)], .06), .045, 'ou_white', 12, 3)
    for a in (-1, 1): s.tube([(a * w / 2, 0, h), (a * w / 2, d * .5, h), (a * w / 2, d, .03)], .022, 'ou_white', 8, 2, lit=False); s.tube([(a * w / 2, d, .03), (a * w / 2, 0, .03)], .022, 'ou_white', 8, 1, lit=False); s.block((a * w / 2, d / 2, h / 2), (.08, d, h), 5)
    s.tube([(-w / 2, d, .03), (w / 2, d, .03)], .022, 'ou_white', 8, 3, lit=False)
    for G_ in ([[(x_, d * .5 + d * .5 * (1 - z / h), z) for x_ in (-w / 2, w / 2)] for z in (.03, h)], [[(x_, 0, h), (x_, d * .5, h)] for x_ in (-w / 2, w / 2)]): s.grid(np.array(G_), 'ou_net', 3, flat=True, lit=False, cls=1)
    s.block((0, d * .8, h / 2), (w, .1, h), 7); s.T, s.R = T, R
def lamp_(s, x, y): s.tube([(x, y, 0), (x, y, 3.9)], [.05, .035], 'ou_dark', 12, 4, caps=True); s.drum((x, y, 0), (x, y, .32), .085, 'ou_dark', 14); s.turn((x, y, 3.88), [(.05, 0), (.17, .04), (.19, .30), (.10, .36), (0, .37)], 'ou_lampg', 18, size=.5, lit=False); s.turn((x, y, 4.24), [(.24, 0), (.20, .05), (.0, .11)], 'ou_dark', 18, size=.5, lit=False); s.block((x, y, 2), (.14, .14, 4), 5)
def flowers(s, x0, x1, y0, y1, n, seed):
    r = np.random.RandomState(seed); m = ('ou_red', 'ou_yel', 'ou_white', 'ou_pink', 'ou_lilac'); s.box(((x0 + x1) / 2, (y0 + y1) / 2, .11), (x1 - x0, y1 - y0, .10), 'ou_soil', .03)
    for a, b, c, d in ((x0, x1, y0, y0), (x0, x1, y1, y1), (x0, x0, y0, y1), (x1, x1, y0, y1)): s.box(((a + b) / 2, (c + d) / 2, .10), (max(b - a, 0) + .14, max(d - c, 0) + .14, .22), 'ou_brick', .02, solid=0)
    for i in range(n):
        x, y, h, k = r.uniform(x0 + .15, x1 - .15), r.uniform(y0 + .15, y1 - .15), r.uniform(.14, .30), m[int((r.rand() * .6 + .4 * ((i * 7) % 5) / 5) * 5) % 5]; a = r.uniform(0, 3.1)
        for t in (a, a + 1.57): d = np.array([math.cos(t), math.sin(t), 0]) * .045; p = np.array([x, y, .15 + h]); s.sheet([p - d - [0, 0, .03], p + d - [0, 0, .03], p + d + [0, 0, .05], p - d + [0, 0, .05]], k, two=True, lit=False, size=.3)
        q = np.array([x, y, .15]); d = np.array([math.cos(a), math.sin(a), 0]) * .07; s.sheet([q - d, q + d, q + d * .2 + [0, 0, h], q - d * .2 + [0, 0, h]], 'ou_leaf', two=True, lit=False, size=.3)
def park(s, tree):
    """between the town and the ring road: x 47..95, y 18.6..91"""
    x0, x1, y0, y1 = 47.2, 95.2, 18.8, 91.0; mid = 71.0; slab(s, x0, x1, y0, 52, 'ou_dirt', .05, .14); slab(s, x0, x1, 52, y1, 'ou_lawn', .05, .14); P = lambda a, b, c, d, m='ou_flag', z=.062: s.box(((a + b) / 2, (c + d) / 2, z - .01), (b - a, d - c, .02), m, 0)
    P(mid - 2.2, mid + 2.2, y0, 40.8); P(x0 + 2, x1 - 2, 49.2, 51.8); P(mid - 1.6, mid + 1.6, 51.8, y1 - 2); s.turn((mid, 45.0, .05), [(0, .012), (6.6, .012), (6.6, 0)][::1], 'ou_flag', 40, size=12); gate = ((mid - 3.2, mid + 3.2),)
    fence(s, [(x0, y0), (mid - 3.2, y0)]); fence(s, [(mid + 3.2, y0), (x1, y0)]); fence(s, [(x0, y0), (x0, y1)]); fence(s, [(x0, y1), (mid - 3, y1)]); fence(s, [(mid + 3, y1), (x1, y1)]); fence(s, [(x1, y0), (x1, 47.6)]); fence(s, [(x1, 53.4), (x1, y1)])
    for x in (mid - 2.2, mid - .75, mid + .75, mid + 2.2): s.turn((x, y0, 0), [(.09, 0), (.09, .66), (.06, .74), (0, .76)], 'ou_conc', 16, size=.8, solid=0)
    for a in (-1, 1): s.box((mid + a * 3.2, y0, .85), (.5, .5, 1.7), 'ou_brick', .02, solid=0); s.box((mid + a * 3.2, y0, 1.74), (.6, .6, .08), 'ou_conc', .02)
    # the fountain in the middle
    f = (mid, 45.0); s.turn((*f, .05), [(3.0, 0), (3.0, .46), (2.94, .50), (2.66, .50), (2.62, .46), (2.62, .12), (0, .12)], 'ou_stone', 48, size=6); s.turn((*f, .05), [(2.63, .36), (0, .37)], 'ou_water', 40, size=5); s.turn((*f, .05), [(.42, .1), (.30, .5), (.20, .95), (.24, 1.02), (.85, 1.14), (.90, 1.22), (.84, 1.24), (.16, 1.10), (.10, 1.5), (.30, 1.58), (.32, 1.64), (0, 1.60)], 'ou_stone', 28, size=2)
    for a in (0, 45): s.block((*f, .28), (5.6, 2.35, .55), 0, rot(a)); s.block((*f, .28), (2.35, 5.6, .55), 0, rot(a))
    for i in range(6): t = math.radians(30 + i * 60); bench(s, f[0] + 5.2 * math.cos(t), f[1] + 5.2 * math.sin(t), math.degrees(t) - 90)
    # west: where the children play
    s.box((58.2, 30.6, .058), (17.6, 20.0, .018), 'ou_sand', 0); slide(s, 53.6, 35.2, 0); swings(s, 62.6, 36.8, 0, 2); swings(s, 62.6, 26.2, 0, 2); gym(s, 52.6, 24.4, 12); seesaw(s, 57.6, 29.6, 20); [spring(s, 56.0 + i * 1.5, 22.6, 200 + i * 35, m) for i, m in enumerate(('ou_red', 'ou_yel', 'ou_blue'))]
    s.box((57.4, 39.0, .075), (4.0, 3.2, .05), 'ou_sandpit', 0); [s.box(c, h, 'ou_plank', .02, solid=3) for c, h in (((57.4, 37.3, .17), (4.4, .24, .24)), ((57.4, 40.7, .17), (4.4, .24, .24)), ((55.3, 39.0, .17), (.24, 3.2, .24)), ((59.5, 39.0, .17), (.24, 3.2, .24)))]
    [s.turn((56.6 + i * .9, 38.6 + i * .6, .1), [(.24 - .05 * i, 0), (.16, .10), (.05, .17 - .02 * i), (0, .18 - .02 * i)], 'ou_sandpit', 14, size=.5) for i in range(3)]; s.turn((58.4, 38.4, .1), [(.07, 0), (.09, .15), (.095, .15), (.08, .0)], 'ou_red', 14, size=.2, lit=False); bars(s, 48.6, 46.4, -90) if False else bars(s, 48.8, 29.6, 90)
    for x, y, a in ((51.0, 20.4, 0), (60.5, 20.4, 0), (66.9, 27.0, -90), (66.9, 34.0, -90), (75.6, 24.0, 90), (75.6, 33.0, 90)): bench(s, x, y, a + 180 if a == 0 else a)
    # east: a roof to sit under, the lavatory, a tap, flowers
    q = (86.0, 40.5)
    for a in (-1.9, 1.9):
        for b in (-1.9, 1.9): s.box((q[0] + a, q[1] + b, 1.25), (.16, .16, 2.4), 'ou_wood', .01, solid=3)
    for i in range(4): R = rot(90 * i); s.sheet([np.array([*q, 0]) + R @ np.array(v) for v in ((-2.7, -2.7, 2.35), (2.7, -2.7, 2.35), (.15, -.15, 3.65), (-.15, -.15, 3.65))], 'ou_kawara', two=True); s.box(np.array([*q, 2.36]) + R @ np.array([0, -1.9, 0]), (3.9, .12, .16), 'ou_wood', .01, 90 * i)
    s.box((*q, .10), (4.6, 4.6, .12), 'ou_flag', .01, solid=1); s.box((*q, .78), (1.5, .8, .06), 'ou_plank', .008, solid=3); [s.box((q[0] + a, q[1], .45), (.10, .6, .62), 'ou_wood', .01) for a in (-.55, .55)]; [s.box((q[0], q[1] + b, .50), (1.5, .32, .05), 'ou_plank', .008, solid=3) for b in (-.85, .85)]; [s.box((q[0] + a, q[1] + b, .31), (.08, .26, .34), 'ou_wood', .01) for a in (-.6, .6) for b in (-.85, .85)]
    t = (91.0, 23.4); s.box((t[0], t[1], 1.35), (5.4, 4.2, 2.6), 'ou_tile', .01, solid=0); s.box((t[0], t[1], 2.74), (6.2, 5.0, .18), 'ou_conc', .02); [s.box((t[0] + a, t[1] + 2.11, 1.12), (.95, .05, 2.0), m, .004) for a, m in ((-1.6, 'ou_blue'), (1.6, 'ou_red'))]; s.box((t[0], t[1] + 2.9, 1.15), (.10, 1.6, 2.1), 'ou_tile', .01, solid=0); [s.box((t[0] - 1.6 + i * 1.6, t[1] - 2.11, 2.1), (.9, .03, .45), 'ou_glassd', .004) for i in range(3)]
    flowers(s, 77.2, 83.4, 20.0, 21.6, 150, 3); flowers(s, 63.0, 68.0, 42.2 - 1.2, 42.2, 80, 4); flowers(s, 74.0, 79.0, 42.2 - 1.2, 42.2, 80, 5); flowers(s, x0 + 3, mid - 4, 53.0, 54.2, 170, 6); flowers(s, mid + 4, x1 - 3, 53.0, 54.2, 170, 7)
    for x, y in ((66.0, 21.0), (76.0, 21.0), (66.4, 48.6), (75.6, 48.6), (50.0, 50.5), (92.0, 50.5), (68.8, 64), (68.8, 78), (50.0, 41.5)): lamp_(s, x, y)
    c = (78.6, 46.6); s.tube([(c[0], c[1], 0), (c[0], c[1], 3.3)], .05, 'ou_green', 12, 3.4); s.drum((c[0] - .10, c[1], 3.55), (c[0] + .10, c[1], 3.55), .33, 'ou_green', 32, .02); [s.drum((c[0] + a * .102, c[1], 3.55), (c[0] + a * .108, c[1], 3.55), .28, 'ou_white', 32, .001) for a in (-1, 1)]; [s.box((c[0] + a * .112, c[1], 3.55 + .09), (.004, .016, .19), 'ou_black', 0) or s.box((c[0] + a * .114, c[1] - a * .05, 3.55 + .03), (.004, .13, .02), 'ou_black', 0, roll=30 * a) for a in (-1, 1)]; s.block((*c, 1.6), (.14, .14, 3.2), 5)
    # north: the meadow, west of the path for the ball, east of it a hill with a pipe through it and a pond
    goal(s, 58.3, 57.3, 180); goal(s, 58.3, 84.6, 0); [s.box(c_, h_, 'ou_line', 0) for c_, h_ in (((58.3, 71, .052), (16.0, .08, .004)), ((50.3, 71, .052), (.08, 27.2, .004)), ((66.3, 71, .052), (.08, 27.2, .004)), ((58.3, 57.4, .052), (16, .08, .004)), ((58.3, 84.6, .052), (16, .08, .004)))]; s.grid(np.array([[(58.3 + rr * math.cos(t_), 71 + rr * math.sin(t_), .054) for t_ in np.linspace(0, 2 * np.pi, 41)] for rr in (2.42, 2.5)]), 'ou_line', 5, flip=True, flat=True)
    u, v = np.meshgrid(np.linspace(-1, 1, 31), np.linspace(-1, 1, 31)); r2 = np.hypot(u, v); H = 2.1 * np.clip(1 - r2 ** 2, 0, 1) ** 1.5; s.grid(np.stack([83.4 + u * 6.2, 61.8 + v * 5.4, .05 + H], 2), 'ou_lawn', 12); [s.block((83.4, 61.8, .05 + h_ / 2), (2 * 6.2 * k_, 2 * 5.4 * k_ * .72, h_), 1) or s.block((83.4, 61.8, .05 + h_ / 2), (2 * 6.2 * k_ * .72, 2 * 5.4 * k_, h_), 1) for h_, k_ in ((.3, .88), (.6, .78), (.9, .68), (1.2, .57), (1.5, .46), (1.8, .32), (2.08, .16))]
    t = np.linspace(0, 2 * np.pi, 61); rp = 1 + .16 * np.sin(2 * t + .6) + .09 * np.sin(3 * t); ring = lambda k_, z: np.stack([84.6 + 6.6 * k_ * rp * np.cos(t), 78.6 + 5.2 * k_ * rp * np.sin(t), np.full(61, z)], 1); s.grid(np.array([ring(0.001, .068), ring(1, .068)]), 'ou_water', 13, flat=True); s.grid(np.array([ring(.98, .06), ring(1.03, .15), ring(1.10, .13), ring(1.13, .04)]), 'ou_stone', 13)
    rr = np.random.RandomState(8)
    for i in range(70): a_ = i / 70 * 6.283; k_ = 1.06 * (1 + .16 * math.sin(2 * a_ + .6) + .09 * math.sin(3 * a_)); s.turn((84.6 + 6.6 * k_ * math.cos(a_), 78.6 + 5.2 * k_ * math.sin(a_), .04), [(0, 0), (.26 * rr.uniform(.6, 1.2), .05), (.20 * rr.uniform(.7, 1.2), .20), (0, .27)], 'ou_stone', 9, size=.5, lit=False)
    for i in range(160): a_ = rr.uniform(2.2, 4.2); k_ = rr.uniform(.80, .97) * (1 + .16 * math.sin(2 * a_ + .6) + .09 * math.sin(3 * a_)); p = np.array([84.6 + 6.6 * k_ * math.cos(a_), 78.6 + 5.2 * k_ * math.sin(a_), .05]); w_ = rr.uniform(0, 3.1); d = np.array([math.cos(w_), math.sin(w_), 0]) * .03; h_ = rr.uniform(.6, 1.3); l_ = np.array([rr.uniform(-.12, .12), rr.uniform(-.12, .12), h_]); s.sheet([p - d, p + d, p + l_ + d * .1, p + l_ - d * .1], 'ou_reed', two=True, lit=False, size=.9)
    s.block((84.6, 78.6, .2), (11.6, 8.0, .5), 7)
    for i in range(13): a_ = (i - 6) / 6; s.box((84.6 + a_ * 7.2, 74.4 + .0, .24 + .5 * (1 - a_ * a_)), (.56 * 2 * .97, 1.5, .06), 'ou_plank', .004, turn=True, pitch=math.degrees(math.atan(1.0 * a_ / 7.2)), solid=3) if False else None
    for x, y, h, k in ((49.6, 22.0, 1.0, 0), (64.9, 23.2, .9, 1), (49.4, 42.8, 1.1, 2), (78.0, 27.6, 1.0, 3), (90.6, 32.0, 1.1, 0), (79.6, 36.4, .85, 2), (92.0, 46.0, 1.0, 4), (49.6, 56.6, 1.2, 1), (49.4, 64.0, 1.1, 0), (49.6, 72.4, 1.2, 3), (49.2, 80.8, 1.0, 4), (51.0, 88.6, 1.2, 2), (59.5, 89.0, 1.1, 0), (66.6, 88.4, 1.0, 1), (75.6, 88.6, 1.15, 3), (83.0, 89.0, 1.1, 0), (91.8, 88.2, 1.2, 2), (92.6, 80.0, 1.0, 1), (92.8, 70.6, 1.1, 4), (92.6, 59.0, 1.1, 0), (74.8, 57.6, .9, 2), (75.0, 69.0, 1.0, 3)): tree(x, y, h, k)
def school(s):
    """x 47..95, y -63..-13: three storeys, the yard in front, everything behind bars and a gate"""
    x0, x1, y0, y1 = 47.2, 95.2, -63.0, -13.4; slab(s, x0, x1, y0, y1, 'ou_sand', .05, .14); fence(s, [(x0, y1), (66.5, y1)], 1.5, 'ou_green', .14); fence(s, [(73.5, y1), (x1, y1)], 1.5, 'ou_green', .14); fence(s, [(x0, y0), (x0, y1)], 1.5); fence(s, [(x1, y0), (x1, y1)], 1.5); fence(s, [(x0, y0), (x1, y0)], 1.5)
    for a in (66.3, 73.7): s.box((a, y1, .95), (.6, .6, 1.9), 'ou_brick', .02, solid=0); s.box((a, y1, 1.94), (.7, .7, .10), 'ou_conc', .02)
    for i in range(30): s.box((66.9 + i * .22, y1, .85), (.03, .03, 1.2), 'ou_dark', 0, lit=False, size=1.3)
    [s.box((70, y1, z), (6.8, .05, .05), 'ou_dark', 0) for z in (.28, 1.44)]; s.block((70, y1, .9), (7, .1, 1.8), 7)
    bx0, bx1, by0, by1, H = 50.0, 92.5, -60.5, -51.5, 11.2; cx, cy = (bx0 + bx1) / 2, (by0 + by1) / 2; s.box((cx, cy, H / 2), (bx1 - bx0, by1 - by0, H), 'ou_wall', .01, solid=0); s.box((cx, cy, H + .25), (bx1 - bx0 + .5, by1 - by0 + .5, .5), 'ou_conc', .02); rail(s, [(bx0, by1, H + .5), (bx1, by1, H + .5)], 1.1, 'ou_white', 2.5)
    for f in range(3):
        z = .9 + f * 3.5; s.box((cx, by1 + .16, z - .42), (bx1 - bx0, .34, .16), 'ou_conc', .01)
        for i in range(12):
            x = bx0 + 1.9 + i * 3.52; 
            if f == 0 and i in (5, 6): continue
            s.box((x, by1 + .02, z + 1.0), (2.9, .06, 1.7), 'ou_glassd', 0); [s.box((x + a, by1 + .06, z + 1.0), (.05, .05, 1.72), 'ou_galv', 0) for a in (-1.45, -.72, 0, .72, 1.45)]; [s.box((x, by1 + .06, z + 1.0 + b), (2.94, .05, .05), 'ou_galv', 0) for b in (-.85, .30, .85)]
            s.sheet([(x - 1.40, by1 + .052, z + .2), (x - 1.40 + .5 + .25 * (i % 3), by1 + .052, z + .2), (x - 1.40 + .5 + .25 * (i % 3), by1 + .052, z + 1.8), (x - 1.40, by1 + .052, z + 1.8)], 'ou_cream', lit=False)
    s.box((cx, by1 + 1.6, 3.3), (8.2, 3.2, .25), 'ou_conc', .02, solid=1); [s.box((cx + a, by1 + 2.9, 1.65), (.35, .35, 3.1), 'ou_conc', .02, solid=0) for a in (-3.7, 3.7)]; s.box((cx, by1 + .03, 1.5), (6.4, .08, 2.9), 'ou_glassd', 0); [s.box((cx - 3.2 + i * 1.07, by1 + .09, 1.5), (.06, .06, 2.9), 'ou_galv', 0) for i in range(7)]; s.drum((cx, by1 + .02, 9.9), (cx, by1 + .14, 9.9), .85, 'ou_white', 36, .02); s.box((cx, by1 + .16, 10.15), (.05, .02, .5), 'ou_black', 0); s.box((cx + .19, by1 + .16, 9.9), (.4, .02, .05), 'ou_black', 0)
    goal(s, 52.8, -32.0, 90, 4.2, 2.1, 1.2); goal(s, 89.6, -32.0, -90, 4.2, 2.1, 1.2); t = np.linspace(0, 2 * np.pi, 81)
    for k_ in range(4): w_ = lambda r_: np.stack([71.2 + np.sign(np.cos(t)) * 7.5 + r_ * np.cos(t), -32 + r_ * np.sin(t), np.full(81, .0535)], 1); s.grid(np.array([w_(9.0 + k_ * 1.1), w_(9.07 + k_ * 1.1)]), 'ou_line', 20, flip=True, flat=True, lit=False)
    gym(s, 50.4, -19.0, 0, (5, 3, 4)); bars(s, 82.0, -16.4, 0); s.tube([(64.0, -48.6, 0), (64.0, -48.6, 9.0)], .05, 'ou_white', 12, 9); s.box((64.7, -48.6, 8.3), (1.3, .012, .85), 'ou_white', 0, lit=False); s.drum((64.7, -48.609, 8.3), (64.7, -48.591, 8.3), .26, 'ou_red', 28, .001, lit=False); s.box((70.5, -46.5, .55), (3.2, 2.0, 1.0), 'ou_conc', .02, solid=0)
def river(s):
    """beyond the ring road: dikes, water, a bridge that carries the street on"""
    y0, y1 = -94.0, 122.0
    for sg, x in ((1, 124.0), (-1, 156.0)):
        for a, b in ((y0, 9.0), (19.0, y1)):
            for k in range(max(1, int((b - a) / 30))): n = max(1, int((b - a) / 30)); p, q = a + (b - a) * k / n, a + (b - a) * (k + 1) / n; X = [(x - sg * 6.0, .0), (x - sg * 1.6, 2.1), (x + sg * 1.6, 2.1), (x + sg * 7.0, -1.2)]; G_ = np.array([[(u, v, z) for u, z in X] for v in (p, q)]); s.grid(G_[:, :2], 'ou_lawn', 30, flat=True, flip=sg < 0); s.grid(G_[:, 1:3], 'ou_path', 30, flat=True, flip=sg < 0); s.grid(G_[:, 2:], 'ou_lawn', 30, flat=True, flip=sg < 0)
            m = (a + b) / 2; s.block((x, m, 1.0), (3.2, b - a, 2.2), 1); L = math.hypot(4.4, 2.1); s.block((x - sg * 3.8, m, 1.0), (L, b - a, .1), 1, rot(0, -sg * math.degrees(math.atan2(2.1, 4.4)))); L = math.hypot(5.4, 3.3); s.block((x + sg * 4.3, m, .42), (L, b - a, .1), 1, rot(0, sg * math.degrees(math.atan2(3.3, 5.4))))
    for k in range(6): a, b = y0 + (y1 - y0) * k / 6, y0 + (y1 - y0) * (k + 1) / 6; s.sheet([(131.5, a, -1.16), (148.5, a, -1.16), (148.5, b, -1.16), (131.5, b, -1.16)], 'ou_water')
    s.block((140, (y0 + y1) / 2, -1.6), (18, y1 - y0, .8), 1)
    # the bridge: y 9..19, rises to the dikes and over
    X = [(104.6, 0), (118.0, 1.2), (124.0, 2.1), (132.0, 2.5), (140.0, 2.62), (148.0, 2.5), (156.0, 2.1), (162.0, 1.2), (176.0, 0), (186.0, 0)]
    for (a, za), (b, zb) in zip(X, X[1:]):
        L = math.hypot(b - a, zb - za); m = np.array([(a + b) / 2, 14, (za + zb) / 2]); p = -math.degrees(math.atan2(zb - za, b - a)); f = lambda y0_, y1_, m_, z_, t_, k_=None: s.box(m + [0, (y0_ + y1_) / 2 - 14, z_ - t_ / 2], (L + .02, y1_ - y0_, t_), m_, 0, pitch=p, solid=k_)
        f(11, 17, 'ou_asph', 0, .3, 1); f(9.0, 11, 'ou_walk', .12, .4, 1); f(17, 19.0, 'ou_walk', .12, .4, 1); f(11.69, 11.81, 'ou_line', .007, .004); f(16.19, 16.31, 'ou_line', .007, .004)
        if a >= 118 and b <= 162: f(8.8, 9.0, 'ou_conc', .35, .9); f(19.0, 19.2, 'ou_conc', .35, .9); rail(s, [(a, 8.95, za + .35), (b, 8.95, zb + .35)], .85, 'ou_green'); rail(s, [(a, 19.05, za + .35), (b, 19.05, zb + .35)], .85, 'ou_green')
        else:
            for yy, sg in ((9.0, -1), (19.0, 1)): s.grid(np.array([[(a, yy, za + .1), (b, yy, zb + .1)], [(a, yy + sg * 3.0 * max(za, .01) / 1.2, 0), (b, yy + sg * 3.0 * max(zb, .01) / 1.2, 0)]]), 'ou_lawn', 12, flat=True, flip=sg > 0)
    for x in (134.0, 146.0): s.box((x, 14, .3), (1.0, 9.0, 4.0), 'ou_conc', .05)
def fields(s):
    """west of the ring road: rice stubble, rows of vegetables, a hut"""
    r = np.random.RandomState(3)
    for i, (y0, y1) in enumerate(((-64, -40), (-38, -14), (-12, 9), (20, 44), (46, 70), (72, 92))):
        x0, x1 = -182.0, -146.0; m = ('ou_straw', 'ou_soil', 'ou_soil', 'ou_straw', 'ou_soil', 'ou_lawn')[i]; slab(s, x0, x1, y0, y1, m, -.08, .1); [s.box(((a + b) / 2, (c + d) / 2, .0), (b - a, d - c, .30), 'ou_lawn', .06, solid=1) for a, b, c, d in ((x0 - .4, x1 + .4, y0 - .5, y0), (x0 - .4, x1 + .4, y1, y1 + .5), (x1, x1 + .5, y0, y1))]
        if m == 'ou_soil':
            for k in range(int((y1 - y0) / 1.1)):
                y = y0 + .8 + k * 1.1; s.box(((x0 + x1) / 2, y, -.03), (x1 - x0 - 1.5, .55, .14), 'ou_soil', .05)
                for x in np.arange(x0 + 1.5, x1 - 1, .62):
                    if r.rand() < .85: c = np.array([x + r.uniform(-.06, .06), y, .04]); h = r.uniform(.16, .34); [s.sheet([c - d_, c + d_, c + d_ * 1.9 + [0, 0, h], c - d_ * 1.9 + [0, 0, h]], ('ou_leaf', 'ou_reed')[k % 2], two=True, lit=False, size=.45) for d_ in (np.array([.06, .03, 0]), np.array([-.03, .06, 0]))]
        if m == 'ou_straw':
            for k in range(5): c = np.array([x0 + 5 + k * 6, (y0 + y1) / 2 + r.uniform(-4, 4), -.05]); s.turn(c, [(.75, 0), (.7, .7), (.42, 1.35), (.10, 1.75), (0, 1.8)], 'ou_straw', 14, size=1.8, solid=4)
    s.box((-150.5, 15 + 1.0, 1.15), (3.2, 2.4, 2.3), 'ou_wood', .01, solid=3) if False else None
# ------------------------------------------------------------------------------------------------ all of it
LOTS = [(-47.0, 26.6, 0), (-36.2, 26.6, 0), (-1.2, 26.6, 0), (9.8, 26.6, 0), (20.6, 26.6, 0), (31.6, 26.6, 0), (41.4, 26.6, 0), (-46.6, -19.8, 180), (-35.6, -19.8, 180), (-24.8, -19.8, 180), (-14.0, -19.8, 180), (-3.2, -19.8, 180), (7.6, -19.8, 180), (18.6, -19.8, 180), (29.8, -19.8, 180), (-71.3, -7.2, 90), (-71.3, -18.2, 90), (-71.3, -29.4, 90), (-71.3, -40.4, 90)]
def lots(t, small):
    """every house of the town with its garden: (parts, origin at the middle of its front edge, its yaw)"""
    out = []
    for x, y, yaw in LOTS:
        d = 8.0; R = rot(yaw); f = np.array([x, y, 0]) + R @ np.array([0, -d, 0]); k = [f + R @ np.array(v) for v in ((-5.35, .05, 0), (5.35, 13.4, 0))]; x0, x1, y0, y1 = min(k[0][0], k[1][0]), max(k[0][0], k[1][0]), min(k[0][1], k[1][1]), max(k[0][1], k[1][1]); out.append((t.cut(x0, x1, y0, y1, small, 11.0), (f[0], f[1]), yaw))
    return out
def build(t):
    nm = {v: k for k, v in t.names.items()}; s = Yard(t, dict(nm), {}); s.put((0, 0, G)); g = s.tint; A = nm
    for n, of, col, k in (('ou_asph', 'tn_asphalt2', None, .2), ('ou_walk', 'tn_walk', None, 1.0), ('ou_conc', 'tn_conc2', None, .5), ('ou_line', 'tn_paint', None, 1), ('ou_galv', 'tn_galv', None, 1), ('ou_black', 'tn_black', None, 1), ('ou_white', 'tn_white', None, 1), ('ou_green', 'tn_fgreen', None, 1), ('ou_dark', 'tn_dark', None, 1), ('ou_plank', 'pl_plank', None, .7), ('ou_red', 'tn_red', None, 1), ('ou_yel', 'tn_paint_y', (.78, .50, .03), 1), ('ou_blue', 'tn_white', (.05, .22, .52), 1), ('ou_pink', 'tn_white', (.80, .28, .42), 1), ('ou_lilac', 'tn_white', (.42, .26, .66), 1), ('ou_dirt', 'tn_dirt', None, .5), ('ou_lawn', 'tn_lawn', None, .5), ('ou_sand', 'tn_dirt', (1.25, 1.15, .95), .6), ('ou_sandpit', 'tn_dirt', (1.75, 1.55, 1.15), .9), ('ou_soil', 'tn_dirt', (.52, .44, .36), .6), ('ou_straw', 'tn_lawn', (2.3, 1.75, .85), .6), ('ou_brick', 'tn_brick', None, .8), ('ou_stone', 'tn_conc', (.62, .62, .60), .6), ('ou_flag', 'tn_conc2', (.80, .76, .70), .4), ('ou_path', 'tn_conc2', (.70, .66, .58), .4), ('ou_wood', 'pl_plank', (.42, .30, .20), .7), ('ou_wall', 'tn_cream', None, .3), ('ou_cream', 'tn_white', (.78, .70, .50), 1), ('ou_tile', 'tn_tileg', None, .8), ('ou_kawara', 'tn_roof_d', None, .5)):
        g(n, of, col); s.scale[n] = k
    g('ou_water', 'tn_black', (.035, .060, .060), _16=.02); g('ou_glassd', 'tn_black', (.05, .07, .09), _16=.06); g('ou_lampg', 'tn_white', (.9, .88, .8)); g('ou_leaf', 'tn_white', (.09, .20, .05), _16=.7); g('ou_reed', 'tn_white', (.16, .25, .06), _16=.7); s.scale['ou_net'] = 6.0; s.at['ou_net'] = A['tn_mesh']
    x0, x1, y0, y1 = RING
    # the ground under everything, in plates
    for a, b, c, d in ((x0, W1 - 3, y0, y1), (W1 + 3, CORE[0], y0, y1), (CORE[1], E1 - 3, y0, y1), (E1 + 3, 118, y0, y1), (162, x1, y0, y1), (CORE[0], CORE[1], CORE[3], y1), (CORE[0], CORE[1], y0, CORE[2])):
        nx, ny = max(1, int(round((b - a) / 40))), max(1, int(round((d - c) / 40)))
        for i in range(nx):
            for j in range(ny): slab(s, a + (b - a) * i / nx, a + (b - a) * (i + 1) / nx, c + (d - c) * j / ny, c + (d - c) * (j + 1) / ny, 'ou_dirt' if (i + j) % 2 else 'ou_lawn', -.02, .2)
    # streets: the ring, and what joins it to the town
    hw = 4.6
    street(s, (W1, N1), (E1, N1), cuts=((0, hw - 1.6, 0), (-62 - W1 - 1.6, -54 - W1 + 1.6, -1), (E1 - W1 - 3, E1 - W1 + 9, 0))); street(s, (W1, S1), (E1, S1), cuts=((0, 3, 0), (-62 - W1 - 1.6, -54 - W1 + 1.6, 1), (E1 - W1 - 3, E1 - W1 + 9, 0)))
    street(s, (E1, S1 - 3), (E1, N1 + 3), cuts=((0, 6, 1), (N1 - S1, N1 - S1 + 6, 1), (14 - S1 + 3 - hw, 14 - S1 + 3 + hw, 0), (-10 - S1 + 3 - 2, -10 - S1 + 3 + 2, 1))); street(s, (W1, S1 - 3), (W1, N1 + 3), cuts=((0, 6, -1), (N1 - S1, N1 - S1 + 6, -1), (14 - S1 + 3 - hw, 14 - S1 + 3 + hw, -1)))
    street(s, (CORE[1], 14), (E1 - 3, 14)); street(s, (W1 + 3, 14), (CORE[0] + .6, 14)); street(s, (E1 + 3, 14), (104.7, 14), line=False); street(s, (-58, CORE[3]), (-58, N1 - 3), 8.0); street(s, (-58, S1 + 3), (-58, CORE[2]), 8.0); street(s, (42, -10), (E1 - 3, -10), 4.0, .0, False, walks=(0, 0))
    for x, y, a in ((E1 - 5.4, 14, 'x'), (E1, 14 - 5.6, 'y'), (E1, 14 + 5.6, 'y'), (W1 + 5.4, 14, 'x'), (-58, N1 - 5.6, 'y'), (-58, S1 + 5.6, 'y'), (71, 14, 'x')): zebra(s, x, y, a, 6.0 if a == 'x' or abs(x) > 90 else 8.0, 6 if abs(x) > 60 else 8)
    # houses along both sides, each a lot of the town in other colours
    r = np.random.RandomState(21); fine, plain_ = lots(t, .33), lots(t, .75); walls = [A[n] for n in ('tn_clad', 'tn_cladw', 'tn_cream', 'tn_sage', 'tn_grey', 'tn_tileg') if n in A]; roofs = [A[n] for n in ('tn_roof_d', 'tn_roof_b', 'tn_roof_r') if n in A]; extra = [g('ou_w%d' % i, 'tn_clad' if i % 2 else 'tn_cream', c) for i, c in enumerate(((.62, .50, .36), (.34, .40, .46), (.70, .66, .58), (.30, .24, .20), (.52, .30, .22), (.44, .52, .44)))]; walls2 = walls + [s.at[e] for e in extra]; last = [-1, -1]
    def row(p0, p1, yaw, near, skip=(), w=10.75):
        p0, p1 = np.array(p0, float), np.array(p1, float); L = np.linalg.norm(p1 - p0); n = int(L / w); d = unit(p1 - p0)
        for i in range(n):
            u = (i + .5) * L / n; p = p0 + d * u
            if any(a < u < b for a, b in skip): continue
            k = r.randint(len(LOTS))
            while k in last: k = r.randint(len(LOTS))
            last.pop(0); last.append(k); q, o, y = (fine if near else plain_)[k]; pal = {m: int(r.choice(walls2)) for m in walls}; pal.update({m: int(r.choice(roofs)) for m in roofs}); s.stamp(q, p, yaw - y, o, pal, 0.0)
    row((-51.5, N1 - hw), (45.5, N1 - hw), 180, True); row((-64.6, N1 - hw), (W1 + hw + 14, N1 - hw), 180, True); row((W1 + hw + 14, N1 + hw), (112, N1 + hw), 0, False); row((-51.5, S1 + hw), (45.5, S1 + hw), 0, True); row((W1 + hw + 14, S1 + hw), (-64.6, S1 + hw), 0, True); row((W1 + 2, S1 - hw), (112, S1 - hw), 180, False)
    row((W1 + hw, S1 + hw + .5), (W1 + hw, 8.6), 90 + 180, True); row((W1 + hw, 19.4), (W1 + hw, N1 - hw - 14), 270, True); row((E1 + hw, S1 + 1), (E1 + hw, 3.5), 270, True) ; row((E1 + hw, 24.5), (E1 + hw, N1 - 1), 270, True); row((-63.8 - 0.0, 64.0), (-63.8, N1 - hw - 14), 90, True) if False else None
    row((CORE[1] + 1.4, 9.2), (E1 - hw, 9.2), 180, True) if False else None
    # shops and a car park on the corner by the town: the doctor's and two houses, seen from the street
    for k, x in ((2, 53.0), (15, 64.0), (4, 75.0), (11, 86.5)): q, o, y = fine[k]; s.stamp(q, (x, 9.3), 180 - y, o, {m: int(r.choice(walls2)) for m in walls})
    # poles and their wires, lamps, a crossing with lights, as in the town
    pole = t.cut(-31.4, -29.4, 17.6, 19.4, .02, 14, 1.2); ps = []
    for a, b, off, ax in (((W1, N1), (E1, N1), -3.9, 0), ((W1, S1), (E1, S1), 3.9, 0), ((E1, S1), (E1, N1), 3.9, 1), ((W1, S1), (W1, N1), 3.9, 1), ((CORE[1], 14), (E1, 14), 3.9, 0), ((W1, 14), (CORE[0], 14), 3.9, 0)):
        a, b = np.array(a, float), np.array(b, float); L = np.linalg.norm(b - a); d = unit(b - a); n_ = np.array([-d[1], d[0]]); k = max(2, int(round(L / 27))); line = [a + d * L * (i + .5) / k + n_ * off for i in range(k)]; ps.append(line)
        for p in line: wire_pole(s, p, d)
        for p, q in zip(line, line[1:]): wires(s, p, q, d)
    sig = t.cut(-66.5, -49.5, 6.5, 21.5, .03, 9, 1.0, drop=((-61.8, -54.2, 11.2, 16.8),)); s.stamp(sig, (E1, 14), 0, (-58, 14))
    # what belongs to a street: machines, a stop for the bus, bicycles, boards, dustbins
    vend = t.cut(-32.6, -25.5, 7.8, 9.6, .02, 4); s.stamp(vend, (64, 18.3), 180, (-29, 9.0)) if len(vend[0]) else None
    def tree(x, y, h, k): a = TREES[k % len(TREES)]; s.stamp(t.cut(a[0] - a[2], a[0] + a[2], a[1] - a[2], a[1] + a[2], .02, 9, .35), (x, y), (x * 37 + y * 53) % 360, a[:2], None, .0)
    park(s, tree); school(s); river(s); fields(s)
    for y in np.arange(26, 120, 9.5): tree(118.9 if False else 126.4, y, 1, int(y) % 5) if False else None
    for i, y in enumerate(np.arange(-60, 92, 11.0)): tree(E1 - 3.9, y, 1, i % 5) if not (4 < y < 24) and not (-14 < y < -6) else None
    for i, x in enumerate(np.arange(-128, 92, 17.0)): tree(x, N1 + 3.9, 1, (i + 2) % 5)
    return s
TREES = [(-27.0, 21.6, 2.6), (-23.4, 25.6, 2.0), (-23.0, 35.0, 2.2), (-10.2, 36.0, 1.9), (-27.2, 30.0, 2.2)]
def wire_pole(s, p, d):
    """a pole of concrete with arms for the wires, as they stand along every street"""
    x, y = p; h = 9.2; n = np.array([-d[1], d[0], 0]); e = np.array([d[0], d[1], 0]); s.tube([(x, y, 0), (x, y, h)], [.16, .10], 'ou_conc', 14, 9, lit=True); s.block((x, y, h / 2), (.3, .3, h), 5); yw = math.degrees(math.atan2(n[1], n[0]))
    for z, L in ((h - .35, 1.7), (h - 1.0, 1.5)): s.box((x, y, z), (L, .09, .09), 'ou_galv', .004, yw); [s.drum(np.array([x, y, z + .04]) + n * u * L, np.array([x, y, z + .20]) + n * u * L, .04, 'ou_white', 10, .01, .25, lit=False) for u in (-.45, -.2, .2, .45)]
    s.box((x, y, 6.2), (.5, .07, .07), 'ou_galv', .004, yw); q = np.array([x, y, 5.5]); s.tube(bend([q, q + [0, 0, .25], q + [0, 0, .35] - n * 1.3 * np.sign(1)], .15), .025, 'ou_galv', 8, 1.5, lit=False); s.box(q + [0, 0, .33] - n * 1.5, (.55, .20, .09), 'ou_white', .02, yw); s.box((x, y, 1.0), (.345, .345, 1.5), 'ou_yel' if int(x + y) % 3 == 0 else 'ou_conc', .0) if False else None
def wires(s, p, q, d):
    n = np.array([-d[1], d[0], 0]); h = 9.2; a, b = np.array([*p, 0]), np.array([*q, 0]); t = np.linspace(0, 1, 9)[:, None]; sag = lambda k: np.concatenate([np.zeros((9, 2)), -4 * k * t * (1 - t)], 1)
    for z, L, us in ((h - .13, 1.7, (-.45, -.2, .2, .45)), (h - .78, 1.5, (-.45, .2, .45)), (6.2, .5, (0,)), (5.95, .1, (0,))):
        for u in us: s.tube(a + (b - a) * t + n * u * L + [0, 0, z] + sag(.45 if z > 7 else .6), .010 if z > 7 else .022, 'ou_black', 5, 30, lit=False, caps=False)
def rooms(w):
    """where the light is taken from for what moves, and for what has no place in the light map: name, point, box"""
    b = lambda n, at, lo, hi: (tuple(b2g(np.array(at, float))), tuple(np.minimum(b2g(np.array(lo, float)), b2g(np.array(hi, float)))), tuple(np.maximum(b2g(np.array(lo, float)), b2g(np.array(hi, float)))), n.encode()); H = G + 30
    L = [b('o_park_s', (71, 36, G + 1.7), (46, 18, G - 1), (96, 52, H)), b('o_park_n', (70, 70, G + 1.7), (46, 52, G - 1), (96, 92, H)), b('o_school', (71, -32, G + 1.7), (46, -64, G - 1), (96, -12, H)), b('o_river', (128, 14, G + 4.2), (118, -94, G - 3), (186, 122, H)), b('o_east', (100, 40, G + 1.7), (95, -72, G - 1), (118, 101, H)), b('o_north', (0, 96, G + 1.7), (-145, 90, G - 1), (96, 122, H)), b('o_south', (0, -68, G + 1.7), (-145, -94, G - 1), (96, -62, H)), b('o_west', (-140, 40, G + 1.7), (-186, -94, G - 1), (-134, 122, H)), b('o_any', (72, 14, G + 1.7), (-186, -94, G - 3), (186, 122, H))]; w.probes = np.array(L, kw.PROBE)
    c = w.P.mean(1); n = len(c); room = np.full(n, len(L) - 1); done = np.zeros(n, bool)
    for i, (at, lo, hi, _) in enumerate(L): q = ((c > np.array(lo)) & (c < np.array(hi))).all(1) & ~done; room[q] = i; done |= q
    w.room = room
def town_without(t):
    """the town keeps its blocks; barriers and the old surroundings as far as the new ones reach are gone"""
    c, big = t.c, t.s; out = ((c[:, 0] < CORE[0] - .4) | (c[:, 0] > CORE[1] + .3) | (c[:, 1] < CORE[2] - .2) | (c[:, 1] > CORE[3] + .2)) & (c[:, 0] > RING[0]) & (c[:, 0] < RING[1]) & (c[:, 1] > RING[2]) & (c[:, 1] < RING[3]) & (big < 300); wide = out & False
    names = t.names; bar = np.zeros(len(c), bool)
    for x0, x1, y0, y1 in ((43.0, 46.3, 9.2, 18.8), (-112.5, -109.0, 9.2, 18.8), (-63.8, -52.2, -48.2, -45.4), (-63.8, -52.2, 59.2, 62.2), (40.0, 46.2, -12.2, -7.8)): bar |= (c[:, 0] > x0) & (c[:, 0] < x1) & (c[:, 1] > y0) & (c[:, 1] < y1) & (t.lo[:, 2] > G - .02) & (big < 3) & (t.hi[:, 2] < G + 1.35) & ((t.hi - t.lo)[:, 2] > .02)
    lanes = (big > 300) & (big < 600) & (t.hi[:, 2] < G); print('town: surroundings', out.sum(), 'pieces, barriers', bar.sum(), 'lanes', lanes.sum()); return ~(out | bar | lanes)
if __name__ == '__main__':
    t = Town(sys.argv[1]); s = build(t); w, C, Q = s.finish('outer'); rooms(w); kw.CELL['outer'] = 20.0; w.L = np.full((len(w.P), 3, 2), -1.0); used, new = np.unique(w.M, return_inverse=True); w.M = new.ravel(); w.mats = w.mats[used]; again.page(w, 0, C, Q, dens=12.0); import scars; scars.mark(w, {n: int(np.where(used == i)[0][0]) for n, i in s.at.items() if i in used}); w.save(os.environ.get('OUT'))
    keep = town_without(t); k = t.w; sol = k.solids; c = g2b(sol['c'].astype(float)); h = sol['h'].max(1); z = ((c[:, 0] < CORE[0] - .4) | (c[:, 0] > CORE[1] + .3) | (c[:, 1] < CORE[2] - .2) | (c[:, 1] > CORE[3] + .2)) & (h < 300)
    for x0, x1, y0, y1 in ((43.0, 46.3, 9.2, 18.8), (-112.5, -109.0, 9.2, 18.8), (-63.8, -52.2, -48.2, -45.4), (-63.8, -52.2, 59.2, 62.2), (40.0, 46.2, -12.2, -7.8)): z |= (c[:, 0] > x0) & (c[:, 0] < x1) & (c[:, 1] > y0) & (c[:, 1] < y1) & (h < 6) & (c[:, 2] > G + .2)
    print('town solids', len(sol), '->', (~z).sum()); k.solids = sol[~z]; k.keep(keep[t.b]); again.page(k, len(k.P), np.zeros(0, int), np.zeros((0, 3, 2)), old=3.0); scars.mark(k, {n: [i for i, v in t.names.items() if v == n] for n in scars.HOW}); k.save(os.environ.get('OUT') and os.environ['OUT'].replace('outer', 'town_new'))
    f = HERE + '/../../assets/town.hard'; q = np.fromfile(f, sol.dtype); c = g2b(q['c'].astype(float)); z = (c[:, 0] > CORE[0] - .4) & (c[:, 0] < CORE[1] + .3) & (c[:, 1] > CORE[2] - .2) & (c[:, 1] < CORE[3] + .2) & ~((c[:, 0] > 42.5) & (c[:, 1] > 9.2) & (c[:, 1] < 18.8)); print('town.hard', len(q), '->', z.sum()); q[z].tofile(f) if not os.environ.get('OUT') else None
