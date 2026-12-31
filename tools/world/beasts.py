"""The animals of the town as modelled bodies: each is a few pieces (trunk, head, wings, legs), every piece one closed skin over smoothly joined
rounds, with its markings painted on. Units: the animal is one long, it looks along +z, y is up; the pieces lie as drawWild (game/fauna.cpp) puts
them together. Added to an existing props.kmsh.
usage: beasts.py <props.kmsh> [sheet.png]"""
import math, os, sys, zlib
from multiprocessing import Pool
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import moving

V = lambda *a: np.array(a, float)
S = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
mix = lambda a, b, t: a + (b - a) * t[..., None]


def noise(P, f, seed=0):                                   # smooth value noise, 0..1
    q = P * f + 100.5
    i = np.floor(q).astype(np.int64); u = q - i; u = u * u * (3 - 2 * u)
    def h(k):
        n = (k[..., 0] * 73856093) ^ (k[..., 1] * 19349663) ^ (k[..., 2] * 83492791) ^ (seed * 7919 + 13)
        n = (n ^ (n >> 13)) * 1274126177 & 0x7fffffff
        return ((n ^ (n >> 16)) & 0xffff) / 65535.0
    r = 0
    for c in range(8):
        o = np.array([c & 1, c >> 1 & 1, c >> 2])
        r = r + h(i + o) * np.prod(np.where(o == 1, u, 1 - u), -1)
    return r


fbm = lambda P, f, s=0: .55 * noise(P, f, s) + .3 * noise(P, f * 2.1, s + 1) + .15 * noise(P, f * 4.3, s + 2)


FINE = [1.0]                                               # how closely the nets are knotted; those seen from afar are coarser


class Body:
    """rounds and cones, joined; each carries a colour and says how softly it runs into what was there before"""
    def __init__(s): s.p = []

    def ball(s, c, r, col, k=.03, pitch=0, yaw=0, roll=0):
        a, b, g = pitch, yaw, roll
        Rx = np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])
        Ry = np.array([[math.cos(b), 0, math.sin(b)], [0, 1, 0], [-math.sin(b), 0, math.cos(b)]])
        Rz = np.array([[math.cos(g), -math.sin(g), 0], [math.sin(g), math.cos(g), 0], [0, 0, 1]])
        s.p.append(('b', V(*c), V(*(r if hasattr(r, '__len__') else (r, r, r))), Ry @ Rx @ Rz, V(*col), k)); return s

    def cone(s, a, b, ra, rb, col, k=.03): s.p.append(('c', V(*a), V(*b), (ra, rb), V(*col), k)); return s

    def cut(s, c, r, k=.01): s.p.append(('x', V(*c), V(*r), None, None, k)); return s

    def both(s, what, *a, **kw):                           # on either side
        for x in (-1, 1):
            q = [((x * v[0], *v[1:]) if i == 0 or (what == 'cone' and i == 1) else v) for i, v in enumerate(a)]
            k = dict(kw)
            for t in ('yaw', 'roll'):
                if t in k: k[t] = k[t] * x
            getattr(s, what)(*q, **k)
        return s

    def at(s, P, colour=False):
        d = np.full(P.shape[:-1], 9.0); C = np.zeros(P.shape); W = np.full(P.shape[:-1], 1e-9)
        for q in s.p:
            if q[0] == 'c':
                a, b, (ra, rb) = q[1:4]; ab = b - a; L = max(ab @ ab, 1e-12)
                t = np.clip(((P - a) @ ab) / L, 0, 1); e = np.linalg.norm(P - a - t[..., None] * ab, axis=-1) - (ra + (rb - ra) * t)
            else:
                u = P - q[1]
                if q[0] == 'b': u = u @ q[3]
                r = q[2]; k0 = np.linalg.norm(u / r, axis=-1); k1 = np.linalg.norm(u / (r * r), axis=-1)
                e = np.where(k0 < 1e-3, -r.min(), k0 * (k0 - 1) / np.maximum(k1, 1e-9))
            k = q[5]
            if q[0] == 'x': h = np.clip(.5 - .5 * (d + e) / k, 0, 1); d = d + (-e - d) * h + k * h * (1 - h); continue
            if colour:
                w = np.exp(-np.maximum(e, 0) / max(k * .30, 1e-4)) + 1e-9 * np.exp(-np.maximum(e, 0)); C += w[..., None] * q[4]; W += w
            h = np.clip(.5 + .5 * (d - e) / k, 0, 1); d = d + (e - d) * h - k * h * (1 - h)
        return (d, C / W[..., None]) if colour else d

    def skin(s, cells):
        """a net of quads through every cell the surface runs through"""
        cells = max(int(cells * .76 * FINE[0]), 9); lo, hi = np.full(3, 9.0), np.full(3, -9.0)
        for q in s.p:
            if q[0] == 'x': continue
            for c, r in ((q[1], max(q[3]) if q[0] == 'c' else np.abs(q[3]) @ q[2]), (q[2], max(q[3])) if q[0] == 'c' else (q[1], np.abs(q[3]) @ q[2])): lo, hi = np.minimum(lo, c - r), np.maximum(hi, c + r)
        h = (hi - lo).max() / cells; lo -= 2.3 * h; n = np.ceil((hi - lo) / h + 3.3).astype(int)
        G = np.stack(np.meshgrid(*[lo[i] + h * np.arange(n[i]) for i in range(3)], indexing='ij'), -1)
        F = s.at(G); I = F < 0
        c = sum(I[a:n[0] - 1 + a, b:n[1] - 1 + b, d:n[2] - 1 + d].astype(int) for a in (0, 1) for b in (0, 1) for d in (0, 1))
        on = (c > 0) & (c < 8); idx = np.full(on.shape, -1); idx[on] = np.arange(on.sum()); cell = np.argwhere(on)
        P = np.zeros((len(cell), 3)); W = np.zeros(len(cell))
        for ax in range(3):
            for a in (0, 1):
                for b in (0, 1):
                    o = np.zeros(3, int); o[(ax + 1) % 3], o[(ax + 2) % 3] = a, b; e = o.copy(); e[ax] = 1
                    f0, f1 = F[tuple((cell + o).T)], F[tuple((cell + e).T)]; x = (f0 < 0) != (f1 < 0)
                    t = np.where(x, f0 / np.where(x, f0 - f1, 1), 0); q = (cell + o).astype(float); q[:, ax] += t
                    P[x] += q[x]; W += x
        P = lo + h * P / W[:, None]
        Q = []
        for ax in range(3):
            u, v = (ax + 1) % 3, (ax + 2) % 3
            sl = [slice(1, n[i] - 1) for i in range(3)]; sl[ax] = slice(0, n[ax] - 1); s2 = list(sl); s2[ax] = slice(1, n[ax])
            a, b = I[tuple(sl)], I[tuple(s2)]; e = np.argwhere(a != b)
            if not len(e): continue
            inside = a[tuple(e.T)]; e = e + np.array([0 if i == ax else 1 for i in range(3)])
            def at(du, dv): q = e.copy(); q[:, u] -= du; q[:, v] -= dv; return idx[tuple(q.T)]
            q = np.stack([at(1, 1), at(0, 1), at(0, 0), at(1, 0)], 1); Q.append(np.where(inside[:, None], q, q[:, ::-1]))
        Q = np.concatenate(Q)
        def grad(P, e): return np.stack([s.at(P + e * np.eye(3)[i]) - s.at(P - e * np.eye(3)[i]) for i in range(3)], -1) / (2 * e)
        for _ in range(2): g = grad(P, h * .25); P = P - np.clip(s.at(P), -h, h)[:, None] * g / np.maximum((g * g).sum(-1, keepdims=True), .3)
        N = grad(P, h * .35); N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
        _, C = s.at(P, True)
        ao = np.ones(len(P))
        for r in (.03, .08): ao *= np.clip(.55 + .45 * s.at(P + N * r) / r, .3, 1)
        T = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])
        return P, N, C, ao, T


def sheet(f, nu, nv):                                      # a thin thing: f(u, v) -> point, colour; seen from both sides
    if FINE[0] < 1: nu, nv = max(3, nu // 3), 2 if nv < 5 else 3
    u, v = np.meshgrid(np.linspace(0, 1, nu), np.linspace(0, 1, nv), indexing='ij'); P, C = f(u, v)
    du, dv = np.gradient(P, axis=0), np.gradient(P, axis=1); N = np.cross(du, dv); N /= np.linalg.norm(N, axis=-1, keepdims=True) + 1e-12
    i = np.arange(nu * nv).reshape(nu, nv); a, b, c, d = i[:-1, :-1].ravel(), i[1:, :-1].ravel(), i[1:, 1:].ravel(), i[:-1, 1:].ravel()
    T = np.concatenate([np.stack([a, b, c], 1), np.stack([a, c, d], 1)]); k = nu * nv
    P, N, C = P.reshape(-1, 3), N.reshape(-1, 3), C.reshape(-1, 3)
    return np.concatenate([P, P]), np.concatenate([N, -N]), np.concatenate([C, C * .8]), np.ones(2 * k), np.concatenate([T, T[:, ::-1] + k])


def join(*M):
    k = np.cumsum([0] + [len(m[0]) for m in M])
    return tuple(np.concatenate([m[i] for m in M]) for i in range(4)) + (np.concatenate([m[4] + k[i] for i, m in enumerate(M)]),)


INK, HORN, EYE = V(.012, .012, .014), V(.05, .045, .04), V(.015, .01, .008)

# ---------------------------------------------------------------------------------------------------------------- birds
# colours: back, belly, head, wing, tail, beak, foot; beak: length, depth, hook; tail: length, width, fork; head: size, neck: thickness
BIRDS = dict(
    pigeon=dict(back=(.36, .38, .43), belly=(.33, .35, .41), head=(.18, .20, .26), wing=(.44, .46, .50), tail=(.22, .24, .28), beak=(.07, .06, .06), foot=(.55, .13, .12), bill=(.055, .020, 0), t=(.25, .070, 0), hs=.92),
    sparrow=dict(back=(.36, .22, .12), belly=(.72, .67, .58), head=(.34, .13, .06), wing=(.38, .23, .12), tail=(.22, .15, .10), beak=(.05, .045, .04), foot=(.50, .34, .26), bill=(.050, .034, 0), t=(.28, .055, .02), hs=1.18),
    crow=dict(back=(.020, .021, .027), belly=(.018, .018, .021), head=(.018, .019, .024), wing=(.020, .022, .032), tail=(.018, .019, .024), beak=(.02, .02, .02), foot=(.025, .025, .025), bill=(.120, .040, .25), t=(.30, .080, 0), hs=1.0),
    bulbul=dict(back=(.34, .35, .36), belly=(.52, .51, .49), head=(.42, .43, .45), wing=(.27, .24, .21), tail=(.25, .22, .20), beak=(.05, .05, .05), foot=(.14, .10, .09), bill=(.068, .020, .1), t=(.36, .060, .02), hs=.95),
    starling=dict(back=(.25, .21, .18), belly=(.34, .30, .27), head=(.06, .05, .05), wing=(.22, .18, .15), tail=(.18, .14, .12), beak=(.80, .36, .05), foot=(.78, .40, .08), bill=(.085, .022, 0), t=(.22, .060, 0), hs=1.02),
    wagtail=dict(back=(.10, .10, .11), belly=(.86, .86, .84), head=(.86, .86, .84), wing=(.30, .30, .31), tail=(.05, .05, .05), beak=(.04, .04, .04), foot=(.05, .05, .05), bill=(.055, .015, 0), t=(.46, .030, 0), hs=.92),
    swallow=dict(back=(.035, .05, .13), belly=(.80, .75, .69), head=(.035, .05, .13), wing=(.05, .06, .11), tail=(.04, .05, .10), beak=(.03, .03, .03), foot=(.10, .07, .06), bill=(.028, .015, 0), t=(.42, .060, .80), hs=1.0),
    shrike=dict(back=(.44, .38, .33), belly=(.74, .60, .45), head=(.52, .29, .13), wing=(.10, .09, .08), tail=(.32, .24, .17), beak=(.05, .05, .05), foot=(.07, .06, .06), bill=(.055, .034, .55), t=(.38, .050, 0), hs=1.22),
    kite=dict(back=(.22, .14, .08), belly=(.34, .23, .14), head=(.40, .30, .20), wing=(.20, .13, .08), tail=(.28, .19, .12), beak=(.06, .06, .07), foot=(.62, .50, .12), bill=(.060, .038, .7), t=(.36, .100, .22), hs=.88),
    owl=dict(back=(.30, .22, .15), belly=(.62, .53, .41), head=(.34, .25, .17), wing=(.28, .20, .13), tail=(.27, .19, .13), beak=(.38, .36, .28), foot=(.48, .40, .22), bill=(.030, .034, .9), t=(.20, .080, 0), hs=1.75))


def feathers(P, f, seed):                                  # little scales, dark at the rim
    u, v = P[..., 0] * f, P[..., 2] * f * .7 + P[..., 1] * f * .5
    r = np.floor(v); x = u + .5 * (r % 2); a, b = x - np.floor(x) - .5, v - r
    return S(.55, .95, np.sqrt((a * 1.5) ** 2 + (1 - b) ** 2)) * .5 + .3 * noise(P, f * 2, seed)


def bird(name):
    K = {k: (V(*v) if len(v) == 3 and k not in ('bill', 't') else v) if hasattr(v, '__len__') else v for k, v in BIRDS[name].items()}
    sd = zlib.crc32(name.encode()) & 255; hs = K['hs']; out = {}
    # trunk: level, tail behind, breast before; the pivot is the middle of the back
    b = Body().ball((0, .02, .02), (.112, .122, .22), K['back'], .02).ball((0, -.025, .10), (.102, .112, .16), K['belly'], .06).ball((0, .035, -.16), (.075, .065, .16), K['back'], .07)
    b.cone((0, .07, .15), (0, .13, .23), .080, .058, K['head'] if name in ('pigeon', 'crow', 'kite', 'starling') else K['back'], .06)
    b.both('cone', (.050, -.06, .0), (.060, -.165, .03), .055, .014, K['belly'], .04)
    P, N, C, ao, T = b.skin(46)
    up = N[:, 1]; low = S(.10, -.35, up); C = mix(mix(np.tile(K['back'], (len(P), 1)), C, S(-.05, .12, P[:, 2]) * .8), np.tile(K['belly'], (len(P), 1)), low)
    neck = S(.06, .12, P[:, 1]) * S(.12, .19, P[:, 2])
    if name == 'pigeon': g = noise(P, 30, 3); C = mix(C, g[:, None] * V(.05, .22, .15) + (1 - g[:, None]) * V(.22, .08, .22), neck)
    if name == 'sparrow': C = mix(C, np.tile(V(.80, .77, .72), (len(P), 1)), neck * S(.2, -.2, up)); C = mix(C, np.tile(V(.05, .04, .03), (len(P), 1)), S(.4, .7, noise(P * [1, .3, .25], 60, 4)) * S(.3, .7, up) * .8)
    if name in ('wagtail', 'swallow'): bib = S(.03, .09, P[:, 1]) * S(.17, .21, P[:, 2]) * S(.4, .0, up); C = mix(C, np.tile(V(.04, .04, .05) if name == 'wagtail' else V(.36, .10, .05), (len(P), 1)), bib)
    if name in ('kite', 'owl', 'bulbul'): C = C * (1 - .55 * S(.45, .7, noise(P * [1, .35, .35], 48, sd)))[:, None]
    if name == 'owl': C = mix(C, np.tile(V(.12, .08, .05), (len(P), 1)), S(.62, .75, noise(P * [1, .22, 1], 70, 9)) * low)
    C = C * (1.08 - .32 * feathers(P, 34, sd))[:, None]
    trunk = (P, N, C, ao, T)
    # tail feathers, one over the other
    L, w, fork = K['t']; parts = [trunk]
    for i in range(6):
        for x in (-1, 1):
            a = (i + .4) / 6; ln = L * (1 + fork * (a ** 2.2 - .35)) if fork else L * (1 - .10 * a * a)
            def f(u, v, a=a, x=x, ln=ln):
                wd = w * .34 * (1 - .55 * S(.8, 1.0, u)) * (1 - (fork > .5) * .75 * u * a); ang = a * w * 3.2 * (.6 if L > .4 else 1)
                X = x * (a * w * .55 + math.sin(ang) * u * ln * .55) + (v - .5) * 2 * wd; Z = -.20 - u * ln * math.cos(ang); Y = .045 - .006 * a * 3 - .05 * u * ln - 1.2 * (v - .5) ** 2 * wd
                c = np.tile(K['tail'], (*u.shape, 1)); c = c * (1 - .45 * np.exp(-((v - .5) / .05) ** 2) - .35 * S(.42, .5, abs(v - .5)))[..., None]
                if name == 'pigeon': c = mix(c, np.tile(V(.05, .05, .06), (*u.shape, 1)), S(.72, .78, u) * S(.95, .9, u))
                if name == 'wagtail' and i > 3: c = np.tile(V(.85, .85, .83), (*u.shape, 1))
                if name in ('kite', 'owl'): c = c * (1 - .4 * S(.2, .7, np.sin(u * 40)))[..., None]
                return np.stack([X, Y, Z], -1), c
            parts.append(sheet(f, 9, 5))
    out['body'] = join(*parts)
    # head: pivot where the neck meets it
    bl, bd, hook = K['bill']; flat_ = name == 'owl'
    h = Body().ball((0, .035, .02), (.060 * hs, .060 * hs, (.070 if not flat_ else .056) * hs), K['head'], .02).cone((0, -.055, -.030), (0, .02, 0), .050 if not flat_ else .080, .050 * hs, K['head'], .05)
    if name == 'bulbul': h.cone((0, .085, 0), (0, .115, -.05), .022, .006, K['head'], .03)
    if name == 'pigeon': h.both('ball', (.010, .044, .092), (.011, .009, .012), (.80, .78, .74), k=.006)
    z0 = (.075 if not flat_ else .062) * hs
    if name in ('crow', 'kite', 'shrike', 'owl'):
        tip = (0, .028 - hook * .030 * hs, z0 + bl)
        h.cone((0, .034, z0 - .02), (0, .034 - hook * .004, z0 + bl * .65), bd * .55, bd * .30, K['beak'], .008).cone((0, .034 - hook * .004, z0 + bl * .65), tip, bd * .30, .003, K['beak'], .006).cone((0, .018, z0 - .02), (0, .016, z0 + bl * .55), bd * .30, .003, K['beak'], .004)
    else: h.cone((0, .030, z0 - .012), (0, .024, z0 + bl), bd * .5, .0022, K['beak'], .006).cone((0, .020, z0 - .012), (0, .020, z0 + bl * .85), bd * .36, .0018, K['beak'], .003)
    ex, ey, ez = (.034 * hs, .046, z0 - .018) if flat_ else (.0515 * hs, .046, .040 * hs)
    er = .016 if flat_ else .0125
    h.both('ball', (ex, ey, ez), er, EYE, k=.0022)
    P, N, C, ao, T = h.skin(50)
    near = lambda c, r0, r1: S(r1, r0, np.minimum(np.linalg.norm(P - V(*c), axis=1), np.linalg.norm(P - V(-c[0], *c[1:]), axis=1)))
    put = lambda C, col, m: mix(C, np.tile(V(*col), (len(P), 1)), m)
    beak = S(z0 + .000, z0 + .010, P[:, 2]) * (np.hypot(P[:, 0], P[:, 1] - .028) < .75 * bd + .01); base = np.tile(K['head'], (len(P), 1))
    y, z = P[:, 1], P[:, 2]
    if name == 'sparrow': base = put(base, (.82, .80, .76), S(.045, .030, y)); base = put(base, (.03, .025, .02), near((.052, .018, .015), .010, .018)); base = put(base, (.03, .025, .02), S(.026, .018, y) * S(.03, .05, z)); base = put(base, (.03, .025, .02), S(.012, .006, abs(y - .040)) * S(.045, .06, z))
    if name == 'wagtail': base = put(base, (.05, .05, .05), S(.066, .078, y)); base = put(base, (.05, .05, .05), S(.008, .004, abs(y - .046)))
    if name == 'swallow': base = put(base, (.38, .10, .05), S(.030, .018, y) * S(-.01, .02, z)); base = put(base, (.38, .10, .05), S(.05, .062, z) * S(.05, .06, y))
    if name == 'shrike': base = put(base, (.03, .025, .02), S(.017, .010, abs(y - .045 - .1 * (z - .04))) * S(-.02, .0, z)); base = put(base, (.78, .70, .58), S(.022, .010, y))
    if name == 'bulbul': base = put(base, (.40, .22, .14), near((.055, .025, .005), .012, .030))
    if name == 'starling': base = put(base, (.80, .77, .72), near((.05, .032, .022), .008, .030) * S(.35, .6, noise(P * [1, 1, .4], 90, 4)))
    if name == 'kite': base = put(base, (.10, .06, .04), near((.055, .040, .015), .012, .035))
    if name == 'owl':
        d = np.minimum(np.hypot(P[:, 0] - ex, y - ey), np.hypot(P[:, 0] + ex, y - ey)); face = S(.02, .05, z); base = put(base, (.62, .52, .40), face * S(.052, .046, d)); base = put(base, (.10, .06, .04), face * S(.010, .004, abs(d - .052)))
        base = base * (1 - .35 * face * (np.sin(np.arctan2(y - ey, abs(P[:, 0]) - ex) * 34) > .3) * S(.02, .03, d))[:, None]
    eye = near((ex, ey, ez), er * .99, er * 1.10); ring = near((ex, ey, ez), er * 1.25, er * 1.5)
    iris = dict(pigeon=(.75, .22, .03), owl=(.82, .52, .04), kite=(.28, .14, .05), starling=(.10, .07, .05)).get(name, (.05, .03, .02))
    C = base * (1.06 - .28 * noise(P, 70, sd))[:, None]; C = put(C, K['head'] * .45 if name != 'pigeon' else (.42, .38, .36), ring)
    out_ = V(1, 0, 0) if not flat_ else V(0, 0, 1); c0 = np.where(P[:, :1] > 0, 1, -1) * V(ex, 0, 0) + V(0, ey, ez); rr = np.linalg.norm((P - c0)[:, [1, 2]] if not flat_ else (P - c0)[:, [0, 1]], axis=1)
    C = put(C, iris, eye); C = put(C, EYE, eye * S(er * .62, er * .50, rr)); C = put(C, (.9, .9, .9), eye * S(er * .26, er * .16, np.hypot(y - ey - er * .35, (z - ez - er * .3) if not flat_ else (abs(P[:, 0]) - ex - er * .3))))
    C = put(C, K['beak'], beak)
    out['head'] = (P, N, C, ao, T)
    # wings: rows of feathers, closed along the side (right wing, tip behind) and spread
    def shade(row, k, v, u):                               # row 0 the long ones .. 2 the small ones at the shoulder
        c = np.tile(K['wing'] * (1 - .16 * (2 - row)), (*u.shape, 1)) * (.92 + .16 * ((k * 37) % 7) / 7)
        if name == 'pigeon' and row > 0: c = mix(c, np.tile(V(.05, .05, .06), (*u.shape, 1)), S(.62, .68, u) * (1 if k > 2 else 0))
        if name == 'pigeon' and row == 0: c = c * .55
        if name in ('sparrow', 'bulbul', 'kite', 'owl', 'starling'): c = c * (1 - .45 * np.exp(-((v - .5) / .13) ** 2))[..., None]; c = mix(c, np.tile(V(.62, .50, .36), (*u.shape, 1)), .75 * S(.36, .46, abs(v - .5)) * (.35 if name in ('bulbul', 'kite') else 1))
        if name == 'sparrow' and row == 2: c = mix(c, np.tile(V(.85, .82, .76), (*u.shape, 1)), S(.86, .92, u))
        if name in ('wagtail', 'shrike') and row > 0: c = mix(c, np.tile(V(.84, .83, .80), (*u.shape, 1)), S(.80, .88, u))
        if name in ('owl', 'kite') and row == 0: c = c * (1 - .45 * S(.1, .6, np.sin(u * 34)))[..., None]
        return c * (1 - .5 * np.exp(-((v - .5) / .035) ** 2) - .28 * S(.44, .5, abs(v - .5)))[..., None]
    fold, spread = [], []
    core = Body().ball((.098, .035, .035), (.024, .062, .10), K['wing'], .02, yaw=-.12); q = core.skin(26); fold.append((q[0], q[1], np.tile(K['wing'], (len(q[0]), 1)) * (1.05 - .4 * feathers(q[0], 40, sd))[:, None], q[3], q[4]))
    for row, (cnt, ln, wd) in enumerate(((9, .36, .030), (9, .22, .028), (10, .12, .024))):
        for k in range(cnt):
            a = k / (cnt - 1)
            def f(u, v, a=a, row=row, k=k):
                Y = .075 - .120 * a * (1 - .5 * u) - .012 * row + (v - .5) * wd * (1 - .6 * S(.75, 1, u)) * 1.3 - .055 * u * (1 - a) * (ln / .36); Z = .10 - .03 * a - (.02 if row else .06) - u * ln * (1.0 - .32 * a)
                X = .116 * np.sqrt(np.maximum(.12, 1 - ((Y - .01) / .135) ** 2)) * (1 - .55 * S(-.02, -.42, Z)) * (1 - .25 * S(.05, .16, Z)) + .012 + .005 * row - .008 * u - 3 * (v - .5) ** 2 * wd * .3
                return np.stack([X, Y, Z], -1), shade(row, k, v, u)
            fold.append(sheet(f, 8, 5))
        cnt = (17, 15, 13)[row]
        for k in range(cnt):
            a = k / (cnt - 1); prim = S(.50, .62, V(a))[0]; ang = -.10 + 1.25 * max(0, (a - .45) / .55) ** 1.3; lw = (.23 + .16 * prim * math.sin(min(1, (a - .4) / .5) * 1.7 if a > .4 else 0)) * (1, .52, .26)[row] * (1.25 if name in ('swallow',) and a > .6 else 1)
            def f(u, v, a=a, row=row, k=k, ang=ang, lw=lw):
                rx = .03 + .52 * a; rz = .10 + .05 * math.sin(a * 2.6) - .10 * max(0, a - .5); wd = .036 * (1 - .4 * S(.7, 1, u))
                X = rx + math.sin(ang) * u * lw + math.cos(ang) * (v - .5) * 2 * wd * .75; Z = rz - math.cos(ang) * u * lw + math.sin(ang) * (v - .5) * 2 * wd * .75; Y = .012 * row + .006 * v - .03 * u * lw + .05 * math.sin(a * 2.2)
                return np.stack([X, Y, Z], -1), shade(row, k, v, u)
            spread.append(sheet(f, 7, 4))
    arm = Body().cone((0, 0, .08), (.26, .045, .155), .022, .015, K['wing']).cone((.26, .045, .155), (.55, .045, .09), .015, .006, K['wing'], .01).skin(40); spread.append((arm[0], arm[1], np.tile(K['wing'], (len(arm[0]), 1)), arm[3], arm[4]))
    out['fold'], out['wing'] = join(*fold), join(*spread)
    t = 1.6 if name in ('kite', 'crow', 'owl') else 1
    ft = Body().cone((0, .140, -.004), (0, .008, 0), .0075 * t, .0065 * t, K['foot'], .004)
    for x in (-.55, 0, .55): ft.cone((0, .008, 0), (.055 * math.sin(x), .006, .055 * math.cos(x)), .0060 * t, .0042 * t, K['foot'], .004).cone((.055 * math.sin(x), .006, .055 * math.cos(x)), (.068 * math.sin(x), .001, .068 * math.cos(x)), .0040 * t, .0008, HORN, .002)
    ft.cone((0, .008, 0), (0, .005, -.034), .0055 * t, .003, K['foot'], .004); out['foot'] = ft.skin(30)
    return out


# ---------------------------------------------------------------------------------------------------------- four legs
# tall: height of the back; long: trunk; girth; muzzle: length, width; ear: height, width, how far apart; tail is drawn from pieces of the game
FOURS = {
    'tabby cat': dict(a=(.40, .29, .18), b=(.80, .70, .58), y=.34, g=.105, muz=(.036, .042), ear=(.070, .036, .052), hs=1.08, leg=.028, mark='tabby', nose=(.42, .18, .15), iris=(.55, .52, .10)),
    'black cat': dict(a=(.020, .019, .020), b=(.030, .028, .028), y=.34, g=.100, muz=(.036, .042), ear=(.072, .036, .052), hs=1.08, leg=.027, mark='', nose=(.03, .02, .02), iris=(.70, .55, .06)),
    'white cat': dict(a=(.80, .78, .74), b=(.84, .82, .79), y=.34, g=.108, muz=(.036, .044), ear=(.068, .036, .052), hs=1.08, leg=.028, mark='patch', nose=(.70, .36, .33), iris=(.20, .42, .55)),
    'rat': dict(a=(.24, .19, .15), b=(.46, .42, .38), y=.17, g=.110, muz=(.095, .030), ear=(.050, .034, .044), hs=.98, leg=.020, mark='', nose=(.55, .30, .28), iris=None, bare=(.55, .36, .33)),
    'mouse': dict(a=(.40, .29, .19), b=(.78, .74, .69), y=.19, g=.130, muz=(.085, .028), ear=(.085, .058, .056), hs=1.12, leg=.017, mark='', nose=(.68, .38, .35), iris=None, bare=(.70, .48, .44)),
    'weasel': dict(a=(.60, .33, .11), b=(.86, .72, .50), y=.16, g=.072, muz=(.045, .034), ear=(.026, .030, .042), hs=.86, leg=.020, mark='mask', nose=(.10, .06, .05), iris=None),
    'raccoon dog': dict(a=(.34, .28, .21), b=(.10, .085, .07), y=.30, g=.140, muz=(.070, .036), ear=(.044, .036, .058), hs=1.05, leg=.027, mark='tanuki', nose=(.02, .02, .02), iris=None),
    'civet': dict(a=(.36, .30, .23), b=(.20, .17, .14), y=.24, g=.092, muz=(.075, .032), ear=(.046, .036, .046), hs=.90, leg=.024, mark='civet', nose=(.55, .34, .32), iris=None),
    'mole': dict(a=(.075, .068, .066), b=(.12, .10, .09), y=.115, g=.135, muz=(.100, .024), ear=(0, 0, 0), hs=.95, leg=.030, mark='', nose=(.70, .42, .40), iris=None, bare=(.68, .46, .42))}


def four(name):
    K = FOURS[name]; A, B = V(*K['a']), V(*K['b']); y, g, hs = K['y'], K['g'], K['hs']; cat = 'cat' in name; low = y < .22; out = {}; sd = zlib.crc32(name.encode()) & 255
    bare = V(*K.get('bare', K['a']))
    # trunk: shoulders, ribs, belly, hips; pivot on the ground below its middle
    b = Body().ball((0, y + .010, .17), (g * .86, g * 1.04, .13), A, .02).ball((0, y + .004, .0), (g * .95, g * 1.03, .24), A, .06).ball((0, y + (.006 if not low else .008), -.17), (g * .96, g * 1.04, .15), A, .06)
    b.cone((0, y + .035, .22), (0, y + .085 if not low else y + .03, .33), g * .74, g * .58, A, .06)
    b.both('ball', (g * .52, y - .035, .185), (g * .40, g * .85, .070), A, k=.04).both('ball', (g * .55, y - .035, -.19), (g * .46, g * 1.00, .095), A, k=.04)
    b.cone((0, y + .035, -.28), (0, y + .040, -.345), g * .36, .024, A if 'bare' not in K else bare, .03)
    def fur(P, N, C, legs=0):
        n = fbm(P * [1, 1, .45], 60, sd); C = C * (.80 + .42 * n)[:, None]
        X, Y, Z = P.T; under = S(.15, -.55, N[:, 1]) * S(y + .03, y - .06, Y) if not legs else np.zeros(len(P))
        put = lambda C, col, m: mix(C, np.tile(V(*col), (len(P), 1)), np.clip(m, 0, 1))
        if K['mark'] != 'tanuki': C = put(C, B, under)
        if K['mark'] == 'tabby':
            w = Z * 88 + 5 * noise(P, 11, 5) + 12 * (Y - y); st = S(.05, .75, np.sin(w)) * S(.22, .5, noise(P * [1, 1, 2], 16, 8) + .06)
            if legs: st = S(.2, .7, np.sin(Y * 95 + 2 * noise(P, 20, 2)))
            C = put(C, A * .26, st * (1 - under) * .85); C = put(C, A * .22, S(.018, .008, abs(X)) * S(.6, .9, N[:, 1]) * (0 if legs else .9))
        if K['mark'] == 'patch': C = put(C, (.66, .33, .11), S(.56, .60, noise(P, 7, 21))); C = put(C, (.04, .035, .035), S(.64, .67, noise(P, 7, 40)))
        if K['mark'] == 'tanuki': C = put(C, (.03, .025, .02), S(y + .01, y - .07, Y) + (1 if legs else 0)); C = put(C, (.52, .45, .36), S(.55, .8, n) * .5 * S(y, y + .08, Y))
        if K['mark'] == 'civet' and legs: C = put(C, (.06, .05, .04), S(.14, .06, Y))
        return C
    P, N, C, ao, T = b.skin(60); out['body'] = (P, N, fur(P, N, C), ao, T)
    # head: pivot at the end of the neck
    ml, mw = K['muz']; eh, ew, ea = K['ear']
    h = Body().ball((0, .010, .025), (.066 * hs, .060 * hs, .070 * hs), A, .02).cone((0, -.02, -.05), (0, 0, .0), g * .56, .050 * hs, A, .05).both('ball', (.030 * hs, -.012, .050), (.034 * hs, .030 * hs, .034 * hs), A, k=.03)
    z = .070 * hs
    h.cone((0, -.012, z - .02), (0, -.020, z + ml), mw * .95 if cat else mw * 1.15, mw * (.52 if cat else .36), A, .03)
    if cat: h.both('ball', (.013, -.024, z + ml * .85), (.018, .014, .016), B, k=.010).ball((0, -.040, z + ml * .5), (.018, .012, .020), B, .012)
    h.ball((0, -.012 + (.004 if cat else -.004), z + ml + (.010 if cat else .012)), (.0085, .0060, .0060) if cat else (.0085, .0075, .0070), K['nose'], .004)
    ez, ey, ex, er = z - .008, .018, .031 * hs, .0135 if cat else (.0105 if name in ('raccoon dog', 'civet') else .0120 if name != 'mole' else .0035)
    e0 = V(ex if cat else ex * 1.12, ey, ez if cat else ez - .010); go = e0 - V(0, .006, .012 if cat else ez * .75); go /= np.linalg.norm(go); far = np.linspace(-.03, .08, 400)
    e0 = e0 + go * (far[np.argmax(h.at(e0 + far[:, None] * go) > 0)] - er * .42); ex_, ey, ez_ = e0        # half out of the head, wherever its surface is
    h.both('ball', tuple(e0), er, EYE, k=.0022)
    if eh:
        if cat or name in ('raccoon dog', 'civet'): h.both('cone', (ea * .74, .040 * hs, .006), (ea * 1.04, .042 * hs + eh, .000), ew * (.86 if cat else .66), .0045 if cat else ew * .40, A, k=.014).both('cut', (ea * .92, .052 * hs + eh * .42, .024 if cat else .030), (ew * .40, eh * .42, .018), k=.006)
        else: h.both('ball', (ea, .040 * hs + eh * .40, -.008), (ew * .62, eh * .62, .012), A if 'bare' not in K else mix(A, bare, V(.6))[0], k=.010, roll=-.45).both('cut', (ea * 1.04, .044 * hs + eh * .42, .006), (ew * .42, eh * .44, .010), k=.005)
    P, N, C, ao, T = h.skin(64); X, Y, Z = P.T; aX = abs(X); C0 = C.copy()
    put = lambda C, col, m: mix(C, np.tile(V(*col), (len(P), 1)), np.clip(m, 0, 1)); C = C * (.84 + .34 * fbm(P, 70, sd))[:, None]
    if K['mark'] == 'tabby':
        C = put(C, A * .24, S(.3, .8, np.sin(aX * 330 + 1)) * S(.030, .045, Y) * S(-.05, -.02, Z) * .85); C = put(C, A * .24, S(.004, .0015, abs(Y - .012 + .25 * (.05 - Z))) * S(.050, .040, Z)); C = put(C, B, S(-.012, -.030, Y)); C = put(C, B, S(z + .008, z + .022, Z))
    if K['mark'] == 'patch': C = put(C, (.66, .33, .11), S(.012, .020, X) * S(.012, .026, Y)); C = put(C, (.04, .035, .035), S(-.022, -.030, X) * S(.022, .034, Y))
    if K['mark'] == 'mask': C = put(C, (.07, .04, .03), S(.022, .014, abs(Z - z + .004)) * S(-.016, -.006, Y)); C = put(C, (.85, .78, .66), S(-.016, -.026, Y) * S(z, z + .02, Z))
    if K['mark'] == 'tanuki': d = np.hypot((aX - ex * 1.12) * .8, Y - ey + .5 * (aX - ex)); C = put(C, (.62, .56, .47), S(.02, .035, Y) * S(.0, .03, Z)); C = put(C, (.018, .015, .013), S(.034, .022, d) * S(.0, .02, Z)); C = put(C, (.60, .54, .46), S(z + .01, z + .03, Z))
    if K['mark'] == 'civet': C = put(C, (.10, .08, .06), S(.0, .03, Z) * .8); C = put(C, (.88, .86, .82), S(.013, .008, aX) * S(-.01, .01, Z) * S(-.012, -.004, Y)); C = put(C, (.80, .77, .72), S(.012, .006, np.hypot(aX - .042, Y + .004)))
    if name in ('rat', 'mouse', 'mole'): C = put(C, B, S(-.012, -.028, Y)); C = put(C, bare, S(z + ml * .75, z + ml, Z))
    c0 = np.stack([np.sign(X) * ex_, np.full(len(P), ey), np.full(len(P), ez_)], 1); d = P - c0; dd = np.linalg.norm(d, axis=1); eye = S(er * 1.07, er * .99, dd)
    C = put(C, V(*K['a']) * .25, S(er * 1.45, er * 1.2, dd) * (.8 if cat else .5)); C = put(C, K['iris'] or EYE, eye)
    if cat: C = put(C, EYE, eye * S(er * .30, er * .20, np.abs(d[:, 0] - np.sign(X) * er * .15)) * S(er * .75, er * .6, abs(d[:, 1])))
    C = put(C, (.9, .9, .9), eye * S(er * .28, er * .17, np.hypot(d[:, 0] + er * .28, d[:, 1] - er * .40))); C = put(C, K['nose'], S(.012, .009, np.linalg.norm((P - V(0, -.012 + (.004 if cat else -.004), z + ml + .011)) * [1, 1.3, 1], axis=1)))
    if eh and (cat or 'bare' in K or K['mark']): C = put(C, (.58, .36, .32), S(.045 * hs + .008, .045 * hs + .02, Y) * S(.35, .7, N[:, 2]) * S(ew * .45, ew * .25, abs(aX - ea * .92)) * .8)
    out['head'] = (P, N, C, ao, T)
    # legs, from the shoulder and from the hip down; pivot at the joint, the ground at -h
    lh = y - .035; r = K['leg']; paw = bare if 'bare' in K else (V(.02, .018, .016) if K['mark'] == 'tanuki' else B if name == 'white cat' else A)
    f = Body().cone((0, .015, 0), (0, -lh * .48, -.018), r * 1.35, r * .92, A).cone((0, -lh * .48, -.018), (0, -lh + .020, .004), r * .90, r * .62, A, .02).ball((0, -lh + .013, .018), (r * .82, .013, r * 1.25), paw, .014)
    b = Body().cone((0, .015, .01), (0, -lh * .40, .040), r * 1.75, r * 1.05, A).cone((0, -lh * .40, .040), (0, -lh * .68, -.040), r * 1.02, r * .62, A, .02).cone((0, -lh * .68, -.040), (0, -lh + .016, -.012), r * .60, r * .55, A, .015).ball((0, -lh + .012, .014), (r * .80, .012, r * 1.45), paw, .014)
    for q in (f, b):
        for x in (-.5, 0, .5): q.ball((x * r * .95, -lh + .009, (.018 if q is f else .014) + r * 1.15), (r * .30, .009, r * .42), paw, .005)
        if name == 'mole': q.ball((.02, -lh + .02, .02), (.045, .02, .045), paw, .02)
    for nm, q in (('fore', f), ('hind', b)): P, N, C, ao, T = q.skin(38); Pg = P + V(0, lh, 0); out[nm] = (P, N, fur(Pg, N, C, 1), ao, T)
    return out


# ------------------------------------------------------------------------------------------------- all that creeps
def small(name):
    b = Body(); X = None; gloss = 'plastic'
    def rings(P, C, z0, z1, n, dark=.5): t = (P[:, 2] - z0) / (z1 - z0) * n; return C * (1 - dark * S(.36, .5, abs(t - np.floor(t) - .5)) * (P[:, 2] < max(z0, z1)))[:, None]
    y = .22
    if name in ('black ant', 'big ant', 'venomous ant'):
        c = dict(zip(('black ant', 'big ant', 'venomous ant'), ((.022, .018, .016), (.030, .015, .012), (.34, .075, .025))))[name]; d = (.05, .02, .015) if name == 'venomous ant' else c
        b.ball((0, y + .02, -.29), (.120, .115, .19), d).cone((0, y - .01, -.12), (0, y + .035, -.09), .030, .022, c, .012).ball((0, y + .015, .02), (.062, .068, .115), c, .02).ball((0, y + .035, .10), (.066, .062, .060), c, .03).ball((0, y + .02, .285), (.105, .080, .110), c, .015)
        b.both('cone', (.045, y - .012, .375), (.012, y - .025, .455), .020, .006, c, k=.01).both('ball', (.082, y + .045, .305), (.020, .024, .026), INK, k=.004)
        X = lambda P, N, C: rings(P, C, -.48, -.12, 4, .35)
    elif name in ('honey bee', 'hornet'):
        h = name == 'hornet'; c, d = ((.72, .33, .03), (.055, .03, .015)) if h else ((.55, .33, .08), (.045, .03, .02))
        b.ball((0, y, -.27), (.135, .130, .23), c).cone((0, y, -.45), (0, y - .01, -.54), .030, .004, d, .03).ball((0, y + .03, .08), (.135, .130, .150), (.20, .10, .04) if h else (.42, .28, .11), .015).ball((0, y + .01, .29), (.115, .110, .080), c if h else (.10, .07, .04), .012)
        b.both('ball', (.082, y + .03, .31), (.036, .066, .044), INK, k=.006).both('cone', (.045, y - .065, .34), (.010, y - .09, .37), .026, .010, d, k=.01)
        def X(P, N, C):
            t = (P[:, 2] + .50) / .42 * (6 if h else 5); s_ = S(.42, .30, abs(t - np.floor(t) - .5)) * (P[:, 2] < -.07); C = mix(C, np.tile(V(*d), (len(P), 1)), s_)
            return C * (1 if h else 1) * (.8 + .4 * noise(P, 60))[:, None]
    elif name == 'mantis':
        c = (.30, .52, .13)
        b.ball((0, y + .01, -.25), (.075, .055, .24), c).cone((0, y + .04, -.03), (0, y + .20, .24), .030, .026, c, .03).ball((0, y + .24, .29), (.062, .030, .030), c, .012).both('ball', (.058, y + .255, .295), (.020, .026, .022), (.42, .50, .16), k=.006).cone((0, y + .215, .30), (0, y + .195, .315), .016, .006, c, .01)
        b.both('cone', (.03, y + .17, .20), (.075, y + .06, .30), .018, .022, c, k=.01).both('cone', (.075, y + .06, .30), (.070, y + .21, .40), .021, .013, c, k=.008).both('cone', (.070, y + .21, .40), (.060, y + .08, .43), .012, .003, c, k=.006)
        X = lambda P, N, C: C * (1 - .25 * S(.3, .8, np.sin(P[:, 0] * 260)) * (P[:, 2] < 0) * (N[:, 1] > .2))[:, None]
    elif name == 'stag beetle':
        c = (.040, .022, .016)
        b.ball((0, y - .02, -.20), (.150, .100, .24), c).ball((0, y, .09), (.150, .085, .080), c, .008).ball((0, y - .005, .20), (.115, .065, .065), c, .010)
        b.both('cone', (.060, y - .01, .25), (.115, y + .01, .35), .026, .020, c, k=.012).both('cone', (.115, y + .01, .35), (.045, y + .02, .49), .020, .006, c, k=.01).both('cone', (.110, y + .01, .39), (.060, y + .01, .40), .012, .004, c, k=.008).both('ball', (.108, y + .015, .215), .016, INK, k=.004)
        X = lambda P, N, C: C * (1 - .8 * S(.005, .002, abs(P[:, 0])) * (P[:, 2] < .02) * (N[:, 1] > 0))[:, None]
    elif name == 'cockroach':
        c = (.16, .055, .022)
        b.ball((0, y - .05, -.15), (.170, .055, .33), c).ball((0, y - .025, .17), (.150, .055, .105), (.22, .09, .04), .010).ball((0, y - .055, .265), (.060, .045, .050), (.08, .03, .015), .01).both('cone', (.05, y - .05, -.44), (.09, y - .04, -.52), .012, .004, c, k=.01)
        def X(P, N, C):
            C = mix(C, np.tile(V(.07, .025, .012), (len(P), 1)), S(.07, .05, np.hypot(abs(P[:, 0]) - .05, (P[:, 2] - .17) * .9)) * (N[:, 1] > .2))
            v = S(.5, .9, np.sin((P[:, 0] + .25 * abs(P[:, 2])) * 170)) * (P[:, 2] < .08); return C * (1 - .3 * v)[:, None] * (1 - .6 * S(.006, .002, abs(P[:, 0] - .03 * (P[:, 2] + .1))) * (P[:, 2] < .08))[:, None]
    elif name == 'earwig':
        c = (.13, .055, .03)
        b.ball((0, y - .04, -.12), (.075, .050, .22), c).ball((0, y - .03, .15), (.070, .045, .075), (.30, .15, .06), .01).ball((0, y - .03, .27), (.060, .045, .055), (.10, .04, .025), .01).both('cone', (.030, y - .04, -.32), (.055, y - .04, -.42), .016, .012, c, k=.01).both('cone', (.055, y - .04, -.42), (.010, y - .04, -.50), .012, .003, c, k=.008)
        X = lambda P, N, C: rings(P, C, -.34, .06, 8, .45)
    elif name == 'grasshopper':
        c = (.36, .52, .14)
        b.ball((0, y, -.16), (.060, .070, .28), c).ball((0, y + .02, .13), (.070, .080, .105), c, .015).ball((0, y + .03, .265), (.052, .075, .062), c, .012, pitch=.3).both('ball', (.044, y + .07, .285), (.018, .028, .024), (.16, .09, .05), k=.004)
        b.both('ball', (.062, y + .045, -.17), (.012, .042, .30), (.44, .40, .17), k=.01)
        X = lambda P, N, C: rings(P, C, -.44, .02, 8, .22) * (.85 + .3 * noise(P, 50))[:, None]
    elif name == 'tick':
        c = (.17, .06, .035); b.ball((0, y, -.08), (.30, .13, .36), c).ball((0, y + .03, .16), (.17, .09, .13), (.07, .03, .02), .02).cone((0, y - .02, .27), (0, y - .05, .40), .045, .018, (.06, .03, .02), .02)
        X = lambda P, N, C: C * (.8 + .4 * noise(P, 26))[:, None]
    elif name in ('huntsman', 'joro spider', 'jumping spider', 'giant spider', 'house spider'):
        c = {'huntsman': (.34, .25, .17), 'joro spider': (.62, .52, .08), 'jumping spider': (.085, .078, .074), 'giant spider': (.095, .060, .042), 'house spider': (.30, .22, .15)}[name]; gloss = 'crumb'; j = name == 'jumping spider'
        ab = dict(zip(('huntsman', 'joro spider', 'jumping spider', 'giant spider', 'house spider'), ((.135, .110, .20), (.110, .110, .24), (.130, .115, .18), (.170, .150, .24), (.120, .110, .19))))[name]
        b.ball((0, y + .01, -.10 - ab[2]), ab, c).cone((0, y, -.13), (0, y, -.05), .028, .030, c, .02).ball((0, y, .07), (.120 + .02 * j, .085 + .03 * j, .150), c, .02).both('cone', (.036, y - .02, .20), (.032, y - .10, .245), .034, .022, V(*c) * .7, k=.012).both('cone', (.032, y - .10, .245), (.018, y - .145, .225), .013, .002, INK, k=.006).both('cone', (.060, y - .03, .19), (.085, y - .02, .32), .018, .012, c, k=.01).both('cone', (-.0 + .02, y, -.12 - 2 * ab[2] + .03), (.03, y + .01, -.14 - 2 * ab[2]), .014, .006, c, k=.01)
        big = .030 if j else .013
        for (x, yy, z, r) in ((.032, y + .045, .205, big), (.072, y + .055, .185, big * .7), (.030, y + .075, .165, big * .6), (.070, y + .080, .12, big * .7)): b.both('ball', (x, yy - (0 if not j else .01), z), r, INK, k=.003)
        def X(P, N, C):
            n = fbm(P * [1, 1, .5], 46, 7); C = C * (.62 + .75 * n)[:, None]; Z = P[:, 2]; bk = Z < -.10; put = lambda C, col, m: mix(C, np.tile(V(*col), (len(P), 1)), np.clip(m, 0, 1))
            if name == 'joro spider': C = put(C, (.10, .16, .30), S(.0, .5, np.sin(Z * 62)) * bk); C = put(C, (.60, .06, .03), S(-.50, -.55, Z) * (N[:, 1] < .3)); C = put(C, (.20, .20, .19), ~bk * 1.)
            elif j: C = put(C, (.72, .70, .66), S(.03, .02, abs(Z + .10 + .13 * abs(P[:, 0]))) * (N[:, 1] > 0)); C = put(C, (.72, .70, .66), S(.025, .015, abs(Z + .32)) * (N[:, 1] > 0))
            else: C = put(C, V(*c) * .30, S(.45, .8, np.sin(abs(P[:, 0]) * 30 + Z * 58) * .5 + .5) * bk * (N[:, 1] > .1) * .8); C = put(C, V(*c) * .35, S(.012, .004, abs(P[:, 0])) * ~bk * (N[:, 1] > .3)); C = put(C, V(*c) * 1.7, S(.016, .008, abs(abs(P[:, 0]) - .085)) * ~bk * .5)
            return C
    elif name in ('tree frog', 'toad'):
        t = name == 'toad'; gloss = 'crumb' if t else 'plastic'; c, d = ((.30, .22, .13), (.62, .54, .40)) if t else ((.26, .55, .09), (.86, .86, .76))
        b.ball((0, .20, -.06), (.22 + .03 * t, .15, .30), c, .02, pitch=.28).ball((0, .30, .20), (.19 + .03 * t, .115, .20), c, .06).ball((0, .235, .22), (.165, .075, .17), d, .05).both('ball', (.125, .385, .22), (.062, .062, .066), c, k=.03).both('ball', (.152, .392, .240), .050, EYE, k=.006)
        b.both('cone', (.17, .16, -.20), (.29, .19, .06), .085, .055, c, k=.04).both('cone', (.29, .19, .06), (.27, .05, -.22), .050, .030, c, k=.02).both('cone', (.27, .035, -.22), (.33, .015, .05), .030, .018, c, k=.015)
        b.both('cone', (.16, .22, .16), (.235, .11, .16), .050, .032, c, k=.03).both('cone', (.235, .11, .16), (.20, .02, .27), .030, .020, c, k=.015)
        for x, z in ((.13, .34), (.19, .36), (.25, .34), (.28, .29)): b.both('cone', (.20, .02, .27), (x, .012, z), .012, .009 if t else .011, c, k=.006).both('ball', (x, .012, z), .013 if t else .020, c, k=.004)
        for x, z in ((.29, .14), (.35, .15), (.41, .12), (.43, .05)): b.both('cone', (.33, .015, .04), (x, .010, z), .012, .009, c, k=.008).both('ball', (x, .010, z), .012 if t else .018, c, k=.004)
        if t:
            r = np.random.default_rng(4)
            for _ in range(46): a, z = r.uniform(-1.1, 1.1), r.uniform(-.30, .16); b.ball((.215 * math.sin(a), .20 + .15 * math.cos(a) + .28 * (z + .06) * .5, z), r.uniform(.012, .026), V(*c) * r.uniform(.7, 1.3), .012)
        def X(P, N, C):
            put = lambda C, col, m: mix(C, np.tile(V(*col), (len(P), 1)), np.clip(m, 0, 1)); C = put(C, d, S(-.1, -.5, N[:, 1]) * S(.24, .14, P[:, 1]) * (abs(P[:, 0]) < .22)); C = C * (.78 + .44 * fbm(P, 16, 3))[:, None]
            c0 = np.stack([np.sign(P[:, 0]) * .152, np.full(len(P), .392), np.full(len(P), .240)], 1); q = P - c0; e = S(.0535, .050, np.linalg.norm(q, axis=1))
            C = put(C, (.05, .03, .02), S(.022, .010, abs(P[:, 1] - .345 + .5 * abs(P[:, 2] - .25))) * S(.12, .16, abs(P[:, 0])) * (P[:, 2] < .36) * (0 if t else 1)); C = put(C, (.62, .42, .08), e); C = put(C, EYE, e * S(1.05, .9, np.hypot((q[:, 2] - .006) / .030, q[:, 1] / .017))); C = put(C, (.9, .9, .9), e * S(.012, .007, np.hypot(q[:, 1] - .020, q[:, 2] - .016)))
            return put(C, V(*c) * .35, S(.006, .002, abs(P[:, 1] - .275 - .06 * abs(P[:, 0]))) * S(.22, .28, P[:, 2]))
    elif name in ('grass lizard', 'gecko'):
        k = name == 'gecko'; c, d = ((.44, .40, .34), (.66, .60, .52)) if k else ((.34, .21, .10), (.76, .66, .42)); gloss = 'crumb'
        b.ball((0, .055, .10), (.052 + .012 * k, .034, .150), c).cone((0, .055, -.02), (0, .05, -.10), .036, .026, c, .04).cone((0, .058, .22), (0, .064, .30), .030, .030, c, .03).ball((0, .064, .325), (.040 + .008 * k, .026, .052), c, .02).cone((0, .058, .355), (0, .055, .395), .026, .012, c, .02).both('ball', (.030, .078, .335), .0110 if not k else .0140, EYE, k=.004)
        def X(P, N, C):
            put = lambda C, col, m: mix(C, np.tile(V(*col), (len(P), 1)), np.clip(m, 0, 1)); n = fbm(P, 40, 5); C = put(C, d, S(0, -.5, N[:, 1]))
            if k: C = put(C, V(*c) * .45, S(.52, .66, noise(P * [1, 1, 1.6], 24, 6)) * (N[:, 1] > -.1))
            else: C = put(C, (.09, .05, .03), S(.010, .006, abs(P[:, 1] - .058)) * (abs(P[:, 0]) > .018)); C = put(C, d, S(.005, .002, abs(P[:, 1] - .072)) * (abs(P[:, 0]) > .014))
            C = put(C, EYE, S(.0155, .0120, np.linalg.norm(np.stack([abs(P[:, 0]) - .030, P[:, 1] - .078, P[:, 2] - .335], 1), axis=1)))
            return C * (.70 + .30 * S(-.6, .3, np.sin(P[:, 2] * 420) * np.sin(P[:, 0] * 420)) + .25 * n)[:, None]
    elif name in ('rat snake', 'pit viper'):
        v = name == 'pit viper'; c = (.33, .22, .13) if v else (.27, .30, .16); w = .046 if v else .021; gloss = 'plastic'
        l = .095 if v else .046; b.ball((0, .036, .455), (w, w * .55, l * .62), c).cone((0, .034, .455 + l * .3), (0, .030, .455 + l * .95), w * .62, w * .34, c, .02).cone((0, .026, .40 - l * .1), (0, .032, .44), w * .52, w * .60, c, .02).both('ball', (w * (.66 if v else .74), .036 + w * .26, .455 + l * .38), w * .17, (.62, .45, .08), k=.002)
        def X(P, N, C):
            put = lambda C, col, m: mix(C, np.tile(V(*col), (len(P), 1)), np.clip(m, 0, 1)); f = 26 / w; C = put(C, (.62, .58, .42), S(.0, -.4, N[:, 1])); C = put(C, (.05, .03, .02), S(w * .16, w * .08, abs(P[:, 1] - .036 - w * .10)) * (P[:, 2] < .455 + l * .3) * .9)
            e = np.linalg.norm(np.stack([abs(P[:, 0]) - w * (.66 if v else .74), P[:, 1] - .036 - w * .26, P[:, 2] - .455 - l * .38], 1), axis=1); C = C * (.72 + .4 * S(-.4, .4, np.sin(P[:, 2] * f * 3) * np.sin(P[:, 0] * f * 3)))[:, None]
            C = put(C, (.62, .45, .08), S(w * .21, w * .17, e)); return put(C, EYE, S(w * .21, w * .17, e) * S(w * .07, w * .04, abs(P[:, 2] - .455 - l * .38)))
    elif name == 'slug':
        c = (.44, .36, .27); b.cone((0, .075, .30), (0, .075, -.10), .075, .085, c).cone((0, .075, -.10), (0, .02, -.46), .080, .010, c, .05).ball((0, .125, .10), (.080, .055, .17), (.52, .44, .34), .015).ball((0, .02, -.02), (.110, .020, .42), (.62, .55, .45), .02)
        b.both('cone', (.035, .125, .345), (.075, .265, .43), .016, .010, c, k=.012).both('ball', (.075, .268, .432), .014, INK, k=.004).both('cone', (.030, .065, .365), (.050, .045, .43), .012, .008, c, k=.01)
        X = lambda P, N, C: C * (.62 + .75 * fbm(P * [1, 1, .5], 34, 3))[:, None] * (1 - .35 * S(.3, .9, np.sin(P[:, 0] * 130 + 4 * noise(P, 12))) * (P[:, 1] > .05))[:, None]
    if not b.p: return {}
    P, N, C, ao, T = b.skin(64 if name not in ('toad', 'tree frog') else 80)
    if X: C = X(P, N, C)
    return dict(body=(P, N, C, ao, T, gloss))


def make(name):
    out = {}
    for fine, tail in ((1.0, ''), (.42, '2')):
        FINE[0] = fine; out.update({k + tail: m for k, m in (bird(name) if name in BIRDS else four(name) if name in FOURS else small(name)).items()})
    FINE[0] = 1.0; return name, out


ALL = list(BIRDS) + list(FOURS) + ['black ant', 'big ant', 'honey bee', 'hornet', 'tick', 'mantis', 'huntsman', 'joro spider', 'jumping spider', 'stag beetle', 'cockroach', 'earwig', 'grasshopper', 'slug', 'giant spider', 'venomous ant', 'house spider', 'tree frog', 'toad', 'grass lizard', 'gecko', 'rat snake', 'pit viper']
short = lambda animal, part: 'b_' + animal.replace(' ', '')[:14] + '_' + part


def table():
    with Pool() as p: got = p.map(make, ALL, 1)
    out = {}
    for name, parts in got:
        for part, m in parts.items():
            P, N, C, ao, T = m[:5]; gloss = m[5] if len(m) > 5 else ('plastic' if name == 'crow' and part[:4] == 'head' else 'crumb')
            out[short(name, part)] = (P, N, np.clip(C, 0, 1), ao, T, gloss)
    return out


def main(path, picture=None):
    t = table(); print(len(t), 'pieces', sum(len(m[0]) for m in t.values()), 'verts', sum(len(m[4]) for m in t.values()), 'tris')
    if picture: import beasts_sheet; beasts_sheet.draw(t, picture)
    rows = {}
    for name, (P, N, C, ao, T, gloss) in t.items():
        a = np.abs(N).sum(1, keepdims=True) + 1e-9; o = N[:, :2] / a
        o = np.where(N[:, 2:3] < 0, (1 - np.abs(o[:, ::-1])) * np.where(o >= 0, 1, -1), o); on = np.clip(np.round(o * 32767), -32767, 32767).astype(np.int16).view(np.uint16).astype(np.uint32)
        r = np.zeros(len(P), np.dtype([('p', '<f4', 3), ('n', '<u4'), ('uv', '<f4', 2), ('k', '<u4'), ('c', '<u4')]))
        base = V(.80, .78, .735) if gloss == 'crumb' else V(1, 1, 1); c = np.clip(C / base * 255, 0, 255).astype(np.uint32)
        r['p'], r['n'], r['uv'] = P, on[:, 0] | (on[:, 1] << 16), P[:, [0, 2]]
        r['k'] = moving.MATS.index(gloss) | ((np.clip(ao, 0, 1) * 255).astype(np.uint32) << 8); r['c'] = c[:, 0] | (c[:, 1] << 8) | (c[:, 2] << 16) | (255 << 24)
        rows[name] = (r.tobytes(), T.astype('<u4').tobytes(), (*P.min(0), *P.max(0)))
    moving.store(path, rows)


if __name__ == '__main__': main(*sys.argv[1:])
