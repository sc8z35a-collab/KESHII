"""What moves about in the town: two small cars, their wheels, and the round piece every animal is put together from. Added to an existing props.kmsh.
usage: moving.py <props.kmsh>"""
import math, os, struct, sys
import numpy as np

MATS = ['card', 'edge', 'steel', 'steel2', 'red', 'plastic', 'cloth', 'paper', 'rust', 'green', 'sheet', 'crumb', 'fly', 'dark', 'tape', 'glow', 'noodle']
CARS = dict(                                               # the same outlines as detail.py: nose at -x
    van=dict(x=[-1.70, -1.67, -1.58, -1.47, -1.38, -1.00, -.93, -.86, -.10, -.02, .06, .96, 1.03, 1.10, 1.50, 1.58, 1.66, 1.70],
             top=[.66, .80, .93, .99, 1.03, 1.70, 1.76, 1.79, 1.84, 1.845, 1.85, 1.86, 1.86, 1.86, 1.84, 1.82, 1.72, 1.45], w=[.62, .69, .725, .735, .74, .74, .74, .74, .74, .74, .74, .74, .74, .74, .735, .73, .72, .69],
             belt=(1.00, 1.62), glass=[(7, 8), (10, 11), (13, 14)], shield=(4, 5), wheels=(-1.12, 1.10), r=.27, rear=(1.12, 1.60)),
    hatch=dict(x=[-1.72, -1.69, -1.60, -1.30, -1.02, -.93, -.24, -.16, -.08, .16, .24, .32, .98, 1.06, 1.14, 1.42, 1.60, 1.70],
               top=[.52, .66, .78, .89, .95, .98, 1.45, 1.485, 1.505, 1.53, 1.535, 1.535, 1.50, 1.49, 1.47, 1.34, 1.05, .86], w=[.60, .68, .73, .755, .76, .76, .76, .76, .76, .76, .76, .76, .76, .76, .755, .74, .72, .69],
               belt=(.96, 1.36), glass=[(8, 9), (11, 12)], shield=(5, 6), wheels=(-1.12, 1.08), r=.28, rear=(1.02, 1.30)))


class Mesh:
    def __init__(s): s.t = []                              # (three points, three normals or None, material, tint, glow)

    def tri(s, a, b, c, m, tint=(1, 1, 1), n=None, glow=0): s.t.append((np.array([a, b, c], float), n, MATS.index(m), tint, glow))

    def quad(s, a, b, c, d, m, tint=(1, 1, 1), glow=0): s.tri(a, b, c, m, tint, None, glow), s.tri(a, c, d, m, tint, None, glow)

    def box(s, size, at, m, tint=(1, 1, 1), glow=0):
        h = np.array(size) / 2
        for k in range(3):
            for g in (-1, 1):
                u, v = np.zeros(3), np.zeros(3)
                u[(k + 1) % 3], v[(k + 2) % 3] = h[(k + 1) % 3], h[(k + 2) % 3]
                c = np.array(at, float); c[k] += g * h[k]
                q = [c - u - v, c + u - v, c + u + v, c - u + v]
                s.quad(*(q if g > 0 else q[::-1]), m, tint, glow)

    def disc(s, r, w, at, m, tint=(1, 1, 1), n=28):        # a wheel, its axle along y
        P = [(r * math.cos(2 * math.pi * k / n), r * math.sin(2 * math.pi * k / n)) for k in range(n)]
        for k in range(n):
            a, b = P[k], P[(k + 1) % n]
            at_ = lambda q, y: (at[0] + q[0], at[1] + y, at[2] + q[1])
            s.quad(at_(a, -w / 2), at_(b, -w / 2), at_(b, w / 2), at_(a, w / 2), m, tint)
            s.tri(at_((0, 0), w / 2), at_(a, w / 2), at_(b, w / 2), m, tint), s.tri(at_((0, 0), -w / 2), at_(b, -w / 2), at_(a, -w / 2), m, tint)

    def pack(s, smooth):
        """shared normals where the bend is less than `smooth` degrees"""
        T = np.array([t[0] for t in s.t])
        fn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
        area = np.linalg.norm(fn, axis=1, keepdims=True) + 1e-15
        un = fn / area
        near = {}
        for i, t in enumerate(T):
            for p in t:
                near.setdefault(tuple(np.round(p, 4)), []).append(i)
        lim = math.cos(math.radians(smooth))
        rows, index, seen = [], [], {}
        for i, t in enumerate(T):
            for j, p in enumerate(t):
                given = s.t[i][1]
                if given is not None:
                    n = np.array(given[j], float)
                else:
                    n = sum(fn[k] for k in near[tuple(np.round(p, 4))] if un[k] @ un[i] > lim)
                n = n / (np.linalg.norm(n) + 1e-12)
                key = (*np.round(p, 5), *np.round(n, 3), s.t[i][2], *s.t[i][3], s.t[i][4])
                if key not in seen:
                    seen[key] = len(rows)
                    rows.append(key)
                index.append(seen[key])
        return np.array(rows), np.array(index, '<u4')


def car(kind):
    K = CARS[kind]
    m = Mesh()
    X, T, Wd, (b0, b1) = K['x'], K['top'], K['w'], K['belt']
    z0, ring, R = .30, 10, []
    for x, t, w in zip(X, T, Wd):
        lev = [z0, z0, z0 + .05, .52, b0 - .02, b0, b1, t - .07, t - .015, t]
        y = [0, w - .10, w - .02, w, w, w - .004, w - .075, w - .10, w - .17, 0]
        zz = [min(l, t - .07 * (1 - (i - 2) / 6) * .5 if 2 < i < 7 else t, t if i > 7 else t - .002 * (9 - i)) for i, l in enumerate(lev)]
        R.append([(x, -y[i], zz[i]) for i in range(ring)] + [(x, y[i], zz[i]) for i in range(ring - 2, 0, -1)])
    n = ring * 2 - 2
    pane = (.05, .06, .07)
    for s in range(len(X) - 1):
        for k in range(n):
            side, roof = k in (5, n - 6), k in (7, 8, 9, 10)
            g = (side and any(p <= s < q for p, q in K['glass'])) or (roof and K['shield'][0] <= s < K['shield'][1] and k in (8, 9))
            a, b, c, d = R[s][k], R[s + 1][k], R[s + 1][(k + 1) % n], R[s][(k + 1) % n]
            m.quad(a, b, c, d, 'tape' if g else 'plastic', pane if g else (1, 1, 1))
    for k in range(1, n - 1):
        m.tri(R[0][0], R[0][k], R[0][k + 1], 'plastic'), m.tri(R[-1][0], R[-1][k + 1], R[-1][k], 'plastic')
    w = max(Wd)
    for s in (-1, 1):
        for u in K['wheels']:
            m.disc(K['r'] + .05, .02, (u, s * (w - .004), K['r'] + .03), 'dark', (.4, .4, .4))
        m.box((.09, .17, .13), (X[K['shield'][0]] + .22, s * (w + .09), b0 + .09), 'plastic')
        m.box((.06, .24, .15), (X[1] + .015, s * (Wd[2] - .15), T[1] - .10), 'glow', (1, .97, .88), .55)
        m.box((.05, .10, .36 if kind == 'van' else .20), (X[-2] + .02, s * (Wd[-2] - .055), .95), 'glow', (.5, .03, .02), .25)
        m.box((.13, .022, .028), (0, s * (w + .008), b0 - .10), 'steel2')
    m.box((.03, .62, .075), (X[0] - .003, 0, .52), 'dark')
    m.box((.03, .90, .09), (X[0] + .004, 0, .385), 'dark')
    m.box((.012, .33, .165), (X[0] - .02, 0, .44), 'paper', (.92, .80, .20)), m.box((.012, .33, .165), (X[-1] + .02, 0, .62), 'paper', (.92, .80, .20))
    a, b = K['rear']
    if kind == 'van': m.box((.03, 1.16, b - a), (X[-2] + .03, 0, (a + b) / 2), 'tape', pane)
    return m


def wheel():
    m = Mesh()
    m.disc(1, .62, (0, 0, 0), 'dark', (1.2, 1.2, 1.2)), m.disc(.62, .64, (0, 0, 0), 'steel2', (.8, .8, .82))
    for k in range(5):
        g = k * 2 * math.pi / 5
        for s in (-1, 1): m.box((.16, .02, .16), (math.cos(g) * .38, s * .325, math.sin(g) * .38), 'dark')
    return m


def blob():
    m = Mesh()
    nu, nv = 20, 12
    p = lambda i, j: (math.cos(2 * math.pi * i / nu) * math.sin(math.pi * j / nv), math.sin(2 * math.pi * i / nu) * math.sin(math.pi * j / nv), math.cos(math.pi * j / nv))
    for j in range(nv):
        for i in range(nu):
            a, b, c, d = p(i, j), p(i, j + 1), p(i + 1, j + 1), p(i + 1, j)
            if j < nv - 1: m.tri(a, b, c, 'crumb', n=(a, b, c))
            if j > 0: m.tri(a, c, d, 'crumb', n=(a, c, d))
    return m


def read(path):
    d = open(path, 'rb').read()
    _, n, nv, ni = struct.unpack_from('<4sIII', d, 0)
    H = [struct.unpack_from('<24sIIII3f3f', d, 16 + 64 * i) for i in range(n)]
    v0 = 16 + 64 * n
    i0 = v0 + 32 * nv
    return [(h[0], d[v0 + 32 * h[1]:v0 + 32 * (h[1] + h[2])], d[i0 + 4 * h[3]:i0 + 4 * (h[3] + h[4])], h[5:]) for h in H]


def store(path, new):
    """new: name -> (vertices, indices, box); those of the same name are replaced"""
    groups = [g for g in read(path) if g[0].rstrip(b'\0').decode() not in new] + [(k.encode(), *v) for k, v in new.items()]
    head, VB, IB, v, i = [], [], [], 0, 0
    for name, vb, ib, box in groups:
        head.append(struct.pack('<24sIIII3f3f', name, v, len(vb) // 32, i, len(ib) // 4, *box))
        VB.append(vb), IB.append(ib)
        v, i = v + len(vb) // 32, i + len(ib) // 4
    with open(path + '.new', 'wb') as f:
        f.write(struct.pack('<4sIII', b'KMSH', len(head), v, i) + b''.join(head) + b''.join(VB) + b''.join(IB))
    os.replace(path + '.new', path)


def main(path):
    new = dict(car_van=(car('van'), 35), car_hatch=(car('hatch'), 35), wheel=(wheel(), 35), blob=(blob(), 60))
    done = {}
    for name, (m, smooth) in new.items():
        P, I = m.pack(smooth)
        q = np.stack([P[:, 0], P[:, 2], -P[:, 1]], 1).astype('<f4')
        nn = np.stack([P[:, 3], P[:, 5], -P[:, 4]], 1)
        a = np.abs(nn).sum(1, keepdims=True) + 1e-9
        o = nn[:, :2] / a
        o = np.where(nn[:, 2:3] < 0, (1 - np.abs(o[:, ::-1])) * np.where(o >= 0, 1, -1), o)
        on = np.clip(np.round(o * 32767), -32767, 32767).astype(np.int16).view(np.uint16).astype(np.uint32)
        r = np.zeros(len(q), np.dtype([('p', '<f4', 3), ('n', '<u4'), ('uv', '<f4', 2), ('k', '<u4'), ('c', '<u4')]))
        r['p'], r['n'], r['uv'] = q, on[:, 0] | (on[:, 1] << 16), P[:, [0, 2]]
        ao = np.clip(.45 + P[:, 2], .3, 1) if name.startswith('car') else np.ones(len(q))
        r['k'] = P[:, 6].astype(np.uint32) | ((ao * 255).astype(np.uint32) << 8) | ((P[:, 10] * 255).astype(np.uint32) << 16)
        c = np.clip(P[:, 7:10] * 255, 0, 255).astype(np.uint32)
        r['c'] = c[:, 0] | (c[:, 1] << 8) | (c[:, 2] << 16) | (255 << 24)
        done[name] = (r.tobytes(), I.tobytes(), (*q.min(0), *q.max(0)))
        print(name, len(q), 'verts', len(I) // 3, 'tris')
    store(path, done)


if __name__ == '__main__': main(sys.argv[1])
