"""Writes what the engine loads: assets/<sector>.kwld, light maps, probes, world textures, sky.

usage: pack_world.py geo <sector> | light <sector> | tex | sky
Game space is (x, z, -y) of Blender's.
"""
import sys, os, json, struct, math, glob, re
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'lib'))
sys.path.insert(0, os.path.join(HERE, '..'))
import texio

W = os.environ.get('KESHII_WORLD', '/tmp/claude-0/s/409333587856/scratchpad/world')
A = os.path.join(HERE, '..', '..', 'assets')
SRC = os.environ.get('KESHII_SRC', '/tmp/claude-0/s/409333587856/scratchpad/assets_src')
SECT = ('flat', 'town', 'plant', 'outer')
CELL = dict(flat=2.2, town=13.0, plant=5.5, outer=20.0)
KIND = dict(wall=0, floor=1, ceiling=2, wood=3, soft=4, metal=5, glass=6, rail=7)
GR = dict(key=0, env=1, prac=2)
Image.MAX_IMAGE_PIXELS = None


def oct16(n):
    n = n / (np.abs(n).sum(1, keepdims=True) + 1e-12)
    xy = n[:, :2].copy()
    b = n[:, 2] < 0
    f = (1 - np.abs(n[:, 1::-1])) * np.where(n[:, :2] >= 0, 1, -1)
    xy[b] = f[b]
    q = np.clip(np.round(xy * 32767), -32767, 32767).astype(np.int32) & 0xffff
    return (q[:, 0] | (q[:, 1] << 16)).astype(np.uint32)


G3 = lambda a: np.stack([a[..., 0], a[..., 2], -a[..., 1]], -1)


# ---------------------------------------------------------------- textures: shared by all sectors
HI = os.environ.get('KESHII_HI', '/tmp/claude-0/s/409333587856/scratchpad/hi')      # the same surfaces photographed twice to four times as finely
# What the little ones stand on and what the eye comes nearest to: as fine as there is. All others there is a finer picture of: half of that.
NEAR = 'pl_belt pl_green pl_steel pl_galv pl_card pl_conc pl_concf pl_floor pl_wall pl_mat fl_floor fl_walnut fl_wood fl_tatami fl_table'.split()


def finer(f):
    if not f or not f.startswith(SRC + '/'):
        return f
    g = re.sub(r'_[12]K-JPG_', '_4K-JPG_', f.replace(SRC, HI, 1))
    return g if os.path.exists(g) else f


def tex_keys(k):
    """The up to three pictures of a material: colour+opacity, relief+rough+metal, light."""
    k = dict(k, **{q: finer(k[q]) for q in ('alb', 'opa', 'nor', 'rgh', 'met')})
    a = ('A', k['alb'], k['opa'], 0) if k['alb'] or k['opa'] else None
    b = ('B', k['nor'], k['rgh'], k['met'], k.get('orm')) if any((k['nor'], k['rgh'], k['met'], k.get('orm'))) else None
    e = ('A', k['emap'], None, 0) if k['emap'] else None
    return a, b, e


def tex_list():
    L, res = [], {}
    for s in SECT + ('living',):
        f = f'{W}/{s}.json'
        if not os.path.exists(f):
            continue
        for k in json.load(open(f))['mats']:
            for t in tex_keys(k):
                if t:
                    if t not in res:
                        L.append(t)
                    most = max([Image.open(f).size[0] for f in t[1:] if isinstance(f, str)], default=0)
                    want = 4096 if k['name'] in NEAR else 2048 if k['name'][:3] in ('pl_', 'fl_', 'tn_', 'lv_') or most >= 4096 else max(k['res'], 1024 if s != 'town' else 0)
                    res[t] = max(res.get(t, 0), min(want, max(most, 512)))
    return L, res


def one_tex(job):
    i, t, r = job
    p = f'{A}/world/t{i}.ktex'
    sig = json.dumps([t, r, 2])
    if os.path.exists(p) and os.path.exists(f'{W}/t{i}.sig') and open(f'{W}/t{i}.sig').read() == sig:
        return 0
    rd = lambda f, m: np.asarray(Image.open(f).convert(m).resize((r, r), Image.LANCZOS if Image.open(f).size[0] > r else Image.BICUBIC), np.float32) / 255
    if t[0] == 'A':
        c = rd(t[1], 'RGB') if t[1] else np.ones((r, r, 3), np.float32) * .5
        o = np.ones((r, r), np.float32)
        if t[2]:
            o = rd(t[2], 'L')
        elif t[1]:
            im = Image.open(t[1])
            if im.mode in ('RGBA', 'LA', 'PA'):
                o = rd(t[1], 'RGBA')[..., 3]
        levels = mips(np.dstack([srgb2lin(c), o]), cover=o.min() < .5)
        texio.write_tex_mips(p, [[np.dstack([lin2srgb(l[..., :3]), l[..., 3]]).astype(np.float32)] for l in levels], 'bc7_srgb')
    else:
        n = rd(t[1], 'RGB') if t[1] else np.dstack([np.full((r, r), .5), np.full((r, r), .5), np.ones((r, r))]).astype(np.float32)
        if t[4]:
            o = rd(t[4], 'RGB')
            ro, me = o[..., 1], o[..., 2]
        else:
            ro = rd(t[2], 'L') if t[2] else np.ones((r, r), np.float32)
            me = rd(t[3], 'L') if t[3] else np.ones((r, r), np.float32)
        v = n * 2 - 1
        L = []
        s = np.dstack([v, ro, me])
        while True:
            q = s[..., :3]
            m = np.linalg.norm(q, axis=2, keepdims=True)
            u = q / np.maximum(m, 1e-6)
            # what the relief loses with distance comes back as roughness
            rr = np.clip(np.sqrt(np.clip(s[..., 3:4] ** 2 + (1 - np.clip(m, 0, 1)) * .55, 0, 1)), 0, 1)
            L.append([np.dstack([u[..., :2] * .5 + .5, rr, s[..., 4:5]]).astype(np.float32)])
            if s.shape[0] <= 4:
                break
            s = s.reshape(s.shape[0] // 2, 2, s.shape[1] // 2, 2, 5).mean((1, 3))
        texio.write_tex_mips(p, L, 'bc7')
    open(f'{W}/t{i}.sig', 'w').write(sig)
    return 1


srgb2lin = lambda a: np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)
lin2srgb = lambda a: np.where(a <= .0031308, a * 12.92, 1.055 * np.clip(a, 0, 1) ** (1 / 2.4) - .055)


def mips(a, cover=False):
    L = [a]
    c0 = (a[..., 3] > .5).mean()
    while L[-1].shape[0] > 4:
        s = L[-1]
        w = s[..., 3:4] if cover else np.ones(s.shape[:2] + (1,), np.float32)
        f = lambda x: x.reshape(x.shape[0] // 2, 2, x.shape[1] // 2, 2, x.shape[2]).mean((1, 3))
        rgb = f(s[..., :3] * (w + 1e-3)) / f(w + 1e-3)
        L.append(np.dstack([rgb, f(s[..., 3:4])]))
    if cover:                       # leaves must not thin out with distance
        for i in range(1, len(L)):
            al = L[i][..., 3]
            lo, hi = 1.0, 6.0
            for _ in range(12):
                m = (lo + hi) / 2
                if (np.clip(al * m, 0, 1) > .5).mean() < c0:
                    lo = m
                else:
                    hi = m
            L[i] = np.dstack([L[i][..., :3], np.clip(al * lo, 0, 1)])
    return L


def tex():
    os.makedirs(f'{A}/world', exist_ok=True)
    L, res = tex_list()
    from multiprocessing import Pool
    with Pool(int(os.environ.get('JOBS', 3))) as po:
        n = sum(po.imap_unordered(one_tex, [(i, t, res[t]) for i, t in enumerate(L)]))
    for f in (f for f in glob.glob(f'{A}/world/t*.ktex') if os.path.basename(f)[1:-5].isdigit()):
        if int(os.path.basename(f)[1:-5]) >= len(L):
            os.remove(f)
    print('textures', len(L), 'new', n, 'MB', sum(os.path.getsize(f) for f in glob.glob(f'{A}/world/t*.ktex')) / 1e6)


# ---------------------------------------------------------------- geometry
def pack_mats(mats, avg):
    B = []
    L, _ = tex_list()
    ix = {t: i for i, t in enumerate(L)}
    for k, (c, al) in zip(mats, avg):
        a, b, e = tex_keys(k)
        w = k['wear'] or {}
        em = np.array(k['emit'], float) * k['es']
        glows = em.max() > 0 or (k['emap'] and k['es'])
        lum = np.array([.2126, .7152, .0722])
        mean = float((np.array(c) @ lum) / max(1e-3, np.array(k['tint'], float) @ lum))
        fl = (1 if k['cut'] else 0) | (2 if k['two'] else 0) | (4 if k['glass'] else 0) | (8 if b and (k['met'] or (k.get('orm') is not None)) else 0) | (16 if b and k['nor'] else 0) | (32 if b and (k['rgh'] or k.get('orm')) else 0) | (64 if k.get('dyed') else 0)
        at = w.get('at') or [0, 0, 0]
        B.append(struct.pack('<4f4f4f4f4f4i4f4f', *(k['glass'] or k['tint']), k['rm'], *em, float(GR[k['group']]) if glows else -1.0, w.get('rust', 0), w.get('grime', 0), w.get('dust', 0), w.get('mold', 0), w.get('stain', 0), w.get('seed', 0), w.get('base', 0), w.get('r', 0),
                             k['ra'], k['metal'] or 0, k['nstr'], k['sat'], ix[a] if a else -1, ix[b] if b else -1, ix[e] if e else -1, fl, *[float(q) for q in k['blink']], k['scroll'], min(max(mean, .02), 1.0), k.get('coat') or 0.0, 0.0, 0.0))
    return b''.join(B)


# The ground of the town goes on under the works, right through the cellar: there it is cut away. Corners, normals and both sets of picture
# coordinates of the pieces are where they were on the whole triangle.
CELLAR = ((-94.82, -86.18, 37.98, 43.62), (-94.72, -89.68, 35.18, 38.02))
def hollow(d):
    nt = len(d['m']); V = np.concatenate([d['p'].reshape(nt, 3, 3), d['n'].reshape(nt, 3, 3), d['uv'].reshape(nt, 3, 2), d['luv'].reshape(nt, 3, 2)], 2).astype(np.float64)
    one = {k: d[k] for k in ('m', 'probe', 'part', 'size')}; cut = 0
    for x0, x1, y0, y1 in CELLAR:
        lo, hi = V[:, :, :3].min(1), V[:, :, :3].max(1)
        hit = np.where((lo[:, 0] < x1) & (hi[:, 0] > x0) & (lo[:, 1] < y1) & (hi[:, 1] > y0) & (hi[:, 2] > -5.9) & (lo[:, 2] < -3.70))[0]
        new, of = [], []
        for i in hit:
            poly = [V[i, k] for k in range(3)]
            for ax, at, sg in ((0, x0, -1), (0, x1, 1), (1, y0, -1), (1, y1, 1)):       # what lies outside on this side stays, the rest goes on
                out, inn = [], []
                for a, b in zip(poly, poly[1:] + poly[:1]):
                    da, db = (a[ax] - at) * sg, (b[ax] - at) * sg
                    (out if da >= 0 else inn).append(a)
                    if (da > 0) != (db > 0) and da != db: c = a + (b - a) * (da / (da - db)); out.append(c); inn.append(c)
                for k in range(1, len(out) - 1): new.append((out[0], out[k], out[k + 1])); of.append(i)
                poly = inn
                if len(poly) < 3: break
        keep = np.ones(len(V), bool); keep[hit] = False; cut += len(hit)
        V = np.concatenate([V[keep], np.array(new).reshape(-1, 3, V.shape[2])]); one = {k: np.concatenate([q[keep], q[of]]) if of else q[keep] for k, q in one.items()}
    print('cut away above the cellar:', cut)
    n = len(V); return dict(one, p=V[:, :, :3].reshape(-1, 3).astype(np.float32), n=V[:, :, 3:6].reshape(-1, 3).astype(np.float32), uv=V[:, :, 6:8].reshape(-1, 2).astype(np.float32), luv=V[:, :, 8:10].reshape(-1, 2).astype(np.float32))
def uncar(d, J):
    """The cars that stand about are drawn as those that drive are (tools/living/cars.py): the first ones go, and a list of where they stood stays."""
    nt = len(d['m']); P = d['p'].reshape(nt, 3, 3); gone = np.zeros(nt, bool); rows = []
    for i, s in enumerate(q for q in J['solids'] if q['name'] == 'car' or abs(q['h'][0] - 1.72) < .004):
        c, u, h = np.array(s['c']), np.array(s['ax'][0]), np.array(s['h']); u = u / np.linalg.norm(u); v = np.array([-u[1], u[0], 0]); q = P - c
        gone |= ((np.abs(q @ u) < h[0] + .16) & (np.abs(q @ v) < h[1] + .26) & (q[..., 2] > -h[2] - .05) & (q[..., 2] < h[2] + .30)).all(1)
        kind = 'hatch' if h[2] < .8 else ('wagon', 'van', 'wagon')[i % 3]
        rows.append('    {"%s", {%.3ff, %.3ff, %.3ff}, %.4ff, %d},' % (kind, c[0], c[2] - h[2], -c[1], math.atan2(-u[0], u[1]), i))
    open(os.path.join(HERE, '../../native/src/game/parked.gen.h'), 'w').write('// Written by tools/world/pack_world.py: cars that stand about in the town.\n#pragma once\nstruct Parked { const char* kind; vec3 at; float yaw; int id; };\ninline constexpr Parked PARKED[] = {\n' + '\n'.join(rows) + '\n};\n')
    print('cars', len(rows), 'triangles', int(gone.sum()))
    k = ~gone; k3 = np.repeat(k, 3); return {n: (d[n][k3] if len(d[n]) == 3 * nt else d[n][k]) for n in ('m', 'probe', 'part', 'size', 'p', 'n', 'uv', 'luv')}
def geo(sector):
    d = np.load(f'{W}/{sector}.npz')
    J = json.load(open(f'{W}/{sector}.json'))
    if sector == 'town': d = uncar(hollow(d), J)
    from extra import add
    d = add(sector, J, d)
    mats = J['mats']
    nt = len(d['m'])
    P = d['p'].reshape(nt, 3, 3)
    ar = np.linalg.norm(np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]), axis=1)
    ok = ar > 1e-12
    mk = d['m'][ok]
    P = P[ok]
    N = d['n'].reshape(nt, 3, 3)[ok]
    U = d['uv'].reshape(nt, 3, 2)[ok].astype(np.float64)
    LU = d['luv'].reshape(nt, 3, 2)[ok]
    pr, pt, sz = d['probe'][ok], d['part'][ok], d['size'][ok]
    n = len(mk)
    sc = np.array([k['scale'] for k in mats])[mk][:, None]
    ro = np.radians(np.array([k['rot'] for k in mats]))[mk][:, None]
    sf = np.array([(k.get('shift') or [0, 0]) for k in mats], np.float64)[mk][:, None, :]
    x, y = U[..., 0] * sc, U[..., 1] * sc
    u, v = x * np.cos(ro) - y * np.sin(ro) + sf[..., 0], x * np.sin(ro) + y * np.cos(ro) + sf[..., 1]
    v = 1 - v
    # keep the numbers small: whole tiles do not matter
    tiled = np.array([not (k['alb'] or '').startswith(W) or k['scale'] != 1 for k in mats])[mk][:, None]
    u, v = np.where(tiled, u - np.floor(u.mean(1, keepdims=True)), u), np.where(tiled, v - np.floor(v.mean(1, keepdims=True)), v)
    cls = np.array([3 if k.get('mul') else 2 if k['glass'] else 1 if k['cut'] else 0 for k in mats])[mk]
    cen = P.mean(1)
    cell = CELL[sector]
    lm = LU[..., 0].min(1) >= 0
    sizec = np.where(sz < .10, 0, np.where(sz < .45, 1, np.where(sz < 2.5, 2, 3)))
    ci = np.floor(cen[:, :2] / cell).astype(np.int64)
    if sector == 'town':
        far = (np.abs(cen[:, 0] + 33) > 95) | (np.abs(cen[:, 1] - 7) > 70)
        ci = np.where(far[:, None], np.floor(cen[:, :2] / 90).astype(np.int64) + 1000, ci)
    # probe per chunk: by room, or the nearest
    probes = J['probes']
    pn = J['probe_names']
    names = [p['name'] for p in probes]
    room = np.array([names.index(q) if q in names else -1 for q in pn])[pr]
    if (room < 0).any():
        at = np.array([p['at'] for p in probes])
        c2 = np.round(cen / 4) * 4
        uq, inv = np.unique(c2[room < 0], axis=0, return_inverse=True)
        near = np.argmin(((uq[:, None] - at[None]) ** 2 * np.array([1, 1, 4.0])).sum(2), 1)
        room[room < 0] = near[inv.ravel()]
    key = np.stack([cls, pt, room, sizec, ci[:, 0], ci[:, 1]], 1)
    uq, inv = np.unique(key, axis=0, return_inverse=True)
    inv = inv.ravel()
    order = np.lexsort((mk, inv))
    P, N, LU, mk, inv, u, v = P[order], N[order], LU[order], mk[order], inv[order], u[order], v[order]
    rec = np.zeros((n * 3, 8), np.uint32)
    gp = G3(P.reshape(-1, 3)).astype(np.float32)
    rec[:, :3] = gp.view(np.uint32)
    rec[:, 3] = oct16(G3(N.reshape(-1, 3)).astype(np.float64))
    rec[:, 4] = u.reshape(-1).astype(np.float32).view(np.uint32)
    rec[:, 5] = v.reshape(-1).astype(np.float32).view(np.uint32)
    l = LU.reshape(-1, 2)
    has = np.repeat(LU[..., 0].min(1) >= 0, 3)
    q = np.clip(np.round(l * 65535), 0, 65535).astype(np.uint32)
    rec[:, 6] = np.where(has, q[:, 0] | (q[:, 1] << 16), 0xffffffff)
    rec[:, 7] = np.repeat(mk, 3).astype(np.uint32)
    V, idx = np.unique(rec, axis=0, return_inverse=True)
    idx = idx.ravel()
    # vertices in the order they are used
    first = np.full(len(V), len(idx), np.int64)
    np.minimum.at(first, idx, np.arange(len(idx)))
    o = np.argsort(first)
    back = np.empty(len(V), np.int64)
    back[o] = np.arange(len(V))
    V, idx = V[o], back[idx].astype(np.uint32)
    ends = np.nonzero(np.diff(inv))[0] + 1
    starts = np.concatenate([[0], ends])
    stops = np.concatenate([ends, [n]])
    B = [struct.pack('<4s11I', b'KWLD', 3, len(V), len(idx), len(starts), len(mats), len(J['solids']), len(J['lights']), len(probes), len(J['part_names']), 0, 0)]
    B += [V.tobytes(), idx.tobytes()]
    P3 = gp.reshape(n, 3, 3)
    for a, b in zip(starts, stops):
        k = uq[inv[a]]
        lo, hi = P3[a:b].min((0, 1)), P3[a:b].max((0, 1))
        reach = (5.0, 26.0, 90.0, 1e9)[k[3]] * (1.0 if sector != 'flat' else .8)
        B.append(struct.pack('<3fI3fIIIIf', *lo, a * 3, *hi, (b - a) * 3, int(k[0]), int(k[1]), int(k[2]), reach))
    B.append(pack_mats(mats, J['avg']))
    g3 = lambda q: (q[0], q[2], -q[1])
    for s in J['solids']:
        ax = [g3(q) for q in s['ax']]
        B.append(struct.pack('<3f9f3fI', *g3(s['c']), *ax[0], *ax[1], *ax[2], *[max(1e-4, h) for h in s['h']], KIND.get(s['kind'], 0)))
    for l in J['lights']:
        pt_ = l['kind'] == 'point'
        ux, uz = (np.array(l['ux']), np.array(l['uz'])) if not pt_ else (np.array([l.get('radius', .05), 0, 0]), np.zeros(3))
        hx, hy = np.linalg.norm(ux), np.linalg.norm(uz)
        area = 4 * hx * hy
        rad = l.get('power', 0) / (math.pi * area) if not pt_ and l['kind'] == 'rect' else l.get('power', 0) / (4 * math.pi ** 2) if pt_ else 1.0
        n3 = np.array(l.get('n', (0, 0, -1)), float)
        n3 /= np.linalg.norm(n3)
        B.append(struct.pack('<3fI3ff3ff3ff3fI', *g3(l['c']), {'rect': 0, 'point': 1, 'window': 2}[l['kind']], *g3(ux / max(hx, 1e-9)), hx, *g3(uz / max(hy, 1e-9)), hy, *g3(n3), rad, *(l.get('col') or (1, 1, 1)), GR[l['group']]))
    for p in probes:
        lo, hi = g3(p['lo']), g3(p['hi'])
        lo, hi = np.minimum(lo, hi), np.maximum(lo, hi)
        B.append(struct.pack('<3f3f3f24s', *g3(p['at']), *lo, *hi, p['name'].encode()[:23]))
    for q in J['part_names']:
        B.append(struct.pack('<24s', q.encode()[:23]))
    open(f'{A}/{sector}.kwld', 'wb').write(b''.join(B))
    print(sector, 'tris', n, 'verts', len(V), 'chunks', len(starts), 'mats', len(mats), 'solids', len(J['solids']), 'MB', sum(map(len, B)) / 1e6)


# ---------------------------------------------------------------- light
def rgba(path):
    import OpenEXR
    c = OpenEXR.File(path, separate_channels=True).channels()
    return np.stack([np.asarray(c[k].pixels, np.float32) for k in 'RGBA' if k in c], -1)


def light(sector):
    import oidn_lm
    J = json.load(open(f'{W}/{sector}.json'))
    n = J['atlas']
    out = []
    top = []
    for g in ('key', 'env', 'prac'):
        f = f'{W}/{sector}_{g}.npy'
        if not os.path.exists(f):
            out.append(np.zeros((n, n), np.float32))
            top.append(1e-3)
            continue
        a = np.load(f).astype(np.float32)                       # rows from below, as the coordinates in the vertices count them
        m = a[..., 3] > .5
        v = np.nan_to_num(a[..., :3].mean(2))
        v = np.where(m, v, 0)
        v = oidn_lm.clean(v, m)
        t = float(np.percentile(v[m], 99.95)) * 1.25
        out.append(np.clip(v, 0, t))
        top.append(max(t, 1e-3))
    # stored by powers of two: fine steps in the dark
    K = 400.0
    enc = [np.log2(1 + v / t * K) / math.log2(1 + K) for v, t in zip(out, top)]
    texio.write_tex(f'{A}/{sector}_lma.ktex', np.dstack(enc[:2]), 'bc5', mips=False)
    texio.write_tex(f'{A}/{sector}_lmb.ktex', enc[2], 'bc4', mips=False)
    L = ['top ' + ' '.join('%.6g' % t for t in top)]
    from pack_scenes import sh9, cube
    for i, p in enumerate(J['probes']):
        fs = [f'{W}/pr_{sector}_{i}_{g}.exr' for g in ('key', 'env', 'prac')]
        if not all(map(os.path.exists, fs)):
            continue
        im, amb = [], []
        for g, f in zip(('key', 'env', 'prac'), fs):
            e = rgba(f)
            a = np.clip(np.nan_to_num(e[..., :3]), 0, 60)
            al = np.clip(e[..., 3:4], 0, 1) if e.shape[2] > 3 else np.ones(a.shape[:2] + (1,), np.float32)
            h = a.shape[0]
            el = np.sin(np.pi / 2 - (np.arange(h) + .5) / h * np.pi)[:, None, None]
            lo = .28 if sector == 'flat' else .10
            sky = (lo + (1 - lo) * np.clip((el + .06) / .12, 0, 1)) if g == 'env' and sector != 'plant' else 0 * el
            full = oidn_lm.clean3((a + (1 - al) * sky).astype(np.float32))
            q = full if sector in ('town', 'outer') else oidn_lm.clean3(a)
            if sector not in ('town', 'outer'):          # panes and tubes are lamps of their own in the game
                w = np.sin((np.arange(h) + .5) / h * np.pi)[:, None]
                m = q.mean(2)
                t = 3.5 * float((np.minimum(m, np.percentile(m, 80)) * w).sum() / (w.sum() * m.shape[1])) + 1e-4
                q = q * np.minimum(1, t / np.maximum(m, 1e-6))[..., None]
            im.append(full)
            amb.append(q)
        for g, a in zip(('key', 'env', 'prac'), amb):
            L.append(f'sh {i} {g} ' + ' '.join('%.5g' % x for x in sh9(a).reshape(-1)))
        cube(im[0] + im[2], f'{A}/world/{sector}_{i}_l.ktex')
        cube(im[1], f'{A}/world/{sector}_{i}_s.ktex')
    open(f'{A}/{sector}.light', 'w').write('\n'.join(L) + '\n')
    print(sector, 'light top', top, 'probes', len(J['probes']))


def sky():
    import cv2
    from pack_scenes import sh9
    for n, f in (('day', 'kloofendal_43d_clear_puresky_2k'), ('dusk', 'belfast_sunset_puresky_2k'), ('night', 'qwantani_night_puresky_2k'), ('cloud', 'kloppenheim_06_puresky_2k')):
        a = cv2.imread(f'{SRC}/hdri/{f}.hdr', cv2.IMREAD_UNCHANGED)[..., ::-1].astype(np.float32)
        lum = a.mean(2)
        y, x = np.unravel_index(np.argmax(cv2.GaussianBlur(lum, (0, 0), 3)), lum.shape)
        h, w = lum.shape
        up = a[:h // 2]
        mean = (up * np.sin((np.arange(h // 2) + .5) / h * math.pi)[:, None, None]).mean((0, 1)) / np.sin((np.arange(h // 2) + .5) / h * math.pi).mean()
        # the sun is drawn and cast by itself: keep it out of the picture
        cap = np.percentile(lum, 99.7)
        k = np.minimum(1, cap / np.maximum(lum, 1e-6))[..., None]
        a = a * k
        w_ = np.sin((np.arange(h // 2) + .5) / h * math.pi)[:, None]
        a = a / float((a[:h // 2].mean(2) * w_).sum() / (w_.sum() * w))      # the sky as a whole is worth one: how bright it is says render/daylight.cpp
        texio.write_tex(f'{A}/sky_{n}.ktex', a, 'bc6h')
        print(n, 'sun at az %.3f el %.3f' % (x / w, .5 - y / h), 'mean', mean, 'cap', cap, a.shape)

    # nine photographs of clouds out of the user's own collection: sheets that drift over the sky
    import own
    for i in range(9):
        c, w = own.OWN[f'sky{i}']
        a = np.asarray(Image.open(f'{SRC}/own/{c}/diff.jpg').convert('RGB').resize((1024, 1024), Image.LANCZOS), np.float32) / 255
        texio.write_tex(f'{A}/world/clouds{i}.ktex', a, 'bc7_srgb')


if __name__ == '__main__':
    c = sys.argv[1]
    {'geo': lambda: geo(sys.argv[2]), 'light': lambda: light(sys.argv[2]), 'tex': tex, 'sky': sky}[c]()
