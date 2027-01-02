"""The works made over (A-74..A-76): what stood in the hall goes, line.py builds the line, the cellar gets a basin that fills the room, and the page of
the light map is laid out anew. again.py <folder with the sector as it was> -> assets/plant.kwld; --bake <folder>: plant.npz and plant.json for bake.py."""
import json, math, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kw, line, cellar
from shape import Work
SCALE = dict(pl_green=1.2, pl_steel=1.4, pl_galv=1.0, pl_belt=2.2, pl_card=1.6, pl_plank=.7, pl_walk=.8, pl_iron=1.0, pl_blue=1.0, pl_conc=.55, pl_concf=.5, pl_dado=.5, pl_mat=1.6, pl_floor=.35, pl_paint=.5, pl_corr=.4, pl_shut=.9)
NAMES = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'plant_names.json')))      # which record is which material
SHELL = {'pl_beam', 'pl_wall', 'pl_dado', 'pl_corr', 'pl_skylight', 'pl_floor', 'pl_tube'}
def strip(w):
    """out with everything in the hall that was only there to look busy"""
    name = {int(k): v for k, v in NAMES['names'].items()}; b = w.bodies(); n = b.max() + 1; lo = np.full((n, 3), 9e9); hi = -lo
    for k in range(3): np.minimum.at(lo, b, w.P[:, k]); np.maximum.at(hi, b, w.P[:, k])
    M = np.zeros(n, int); M[b] = w.M; part = np.zeros(n, int); part[b] = w.part; c, s = (lo + hi) / 2, hi - lo; x, y, z = c.T; m = np.array([name.get(i, '') for i in M]); isin = lambda *q: np.isin(m, q)
    under = hi[:, 1] < -3.72; keep = under | (part > 0) | np.isin(m, list(SHELL))
    near = (np.abs(x + 90) < 2.3) & (z < -39.5) & (z > -42.7) & (y > -3.72) & (y < -.3); gone = np.isin(np.arange(n), NAMES['bench_gone']); keep |= near & ~gone
    keep |= isin('pl_white') & (y > .9); keep |= isin('pl_dark') & (s[:, 0] < .02) & (s[:, 2] < .02) & (s[:, 1] > .3) & (y > -.7)              # lamps and what they hang on
    keep |= isin('pl_paint', 'pl_yellow') & (s[:, 1] < .01) & (y < -3.6)                                                                            # lines on the floor
    keep |= isin('pl_yellow') & (np.abs(y + 3.14) < .06) & (s[:, 1] > 1)                                                                            # feet of the columns
    keep |= (x > -94.7) & (x < -89.7) & (z < -35.2) & (z > -36.9) & (y < -2.4)                                                                       # the stairs and their rail
    south = (z > -31.5) & (y > -3.72); keep |= south & ~isin('pl_black', 'pl_dark', 'pl_galv', 'pl_green', 'pl_piper', 'pl_pipeb', 'pl_pipey', 'sack') | south & (s.max(1) < 2.2); keep &= ~(south & (x > -84.9) & (x < -83.5) & (y < -3.3) & False)
    wall = ((x < -103.5) | (x > -76.5)) & (y > -3.72) & (s.max(1) < 1.0); keep |= wall & (z > -43.2) & (y < -1.2)                                      # extinguishers, hoses, first aid
    keep |= (np.abs(z + 50.55) < .25) & (np.abs(y + .68) < .12) & (s[:, 0] > 20); keep |= (z < -50.4) & (np.abs(y + .78) < .3) & (s.max(1) < .5) & (x > -104)   # the tray along the back wall with its brackets
    keep |= (z < -50.2) & (x > -88.0) & (x < -85.2) & (y < -1.1) & (y > -3.72)                                                                       # the workbench and the tools over it
    keep &= ~(isin('pl_rubber', 'pl_sleeve') & (y > -3.72) & ~near); keep &= ~(under & isin('pl_rubber', 'pl_sleeve') & (s.max(1) < .1))                # no eraser anywhere that is not alive
    keep &= ~np.isin(np.arange(n), NAMES['also_gone']); keep &= ~cellar.clear(w, lo, hi, c, s, m)
    keep |= isin('pl_floor') | (M == 97) & (hi[:, 1] < -3.6) & (lo[:, 1] > -3.72); t = keep[b] & ~((m[b] == 'pl_floor') & (w.P[:, :, 1].min(1) < -3.95))          # the floor they all stand on, with its stains
    w.keep(t); return b[t]
def solids(w):
    S = w.solids; c = S['c']; R = S['r'].reshape(-1, 3, 3); e = (np.abs(R) * S['h'][:, :, None]).sum(1); i = np.arange(len(S)); top = c[:, 1] + e[:, 1]
    keep = (i < 93) | (top < -3.70) | (np.abs(c[:, 0] + 90) < 1.95) & (c[:, 2] < -39.5) & (c[:, 2] > -42.7); keep |= (c[:, 0] > -94.7) & (c[:, 0] < -89.7) & (c[:, 2] < -35.2) & (c[:, 2] > -36.9); keep |= (c[:, 2] > -31.9) & (e.max(1) < 1.1); keep |= ((c[:, 0] < -103.5) | (c[:, 0] > -76.5)) & (c[:, 2] > -43.2) & (e.max(1) < .5); keep |= (c[:, 2] < -50.2) & (c[:, 0] > -88) & (c[:, 0] < -85.2)
    p = c - [-90.232, -5.675, -40.58]; keep &= ~((np.abs(p[:, 0]) < .8) & (p[:, 2] > -.75) & (p[:, 2] < .35) & (p[:, 1] < .7) & (p[:, 1] > -.6) & (e.max(1) < 1.0)); w.solids = S[keep]
def charts(w):
    """the pieces of the light map as they lie: triangles that share a place in it belong together"""
    has = w.L[..., 0].min(1) >= 0; idx = np.where(has)[0]
    if not len(idx): return np.full(len(w.P), -1)
    q = np.round(w.L[idx].reshape(-1, 2) * 65535).astype(np.int64); _, v = np.unique(q, axis=0, return_inverse=True); v = v.ravel().reshape(-1, 3); up = np.arange(v.max() + 1)
    while True:
        lo = np.minimum(np.minimum(up[v[:, 0]], up[v[:, 1]]), up[v[:, 2]]); new = up.copy(); [np.minimum.at(new, v[:, k], lo) for k in range(3)]; new = new[new]
        if (new == up).all(): break
        up = new
    _, c = np.unique(up[v[:, 0]], return_inverse=True); out = np.full(len(w.P), -1); out[idx] = c.ravel(); return out
def thin(w, size=4096):
    """a twig narrower than a texel finds only the dark between the pieces there: it takes its light from the room instead"""
    c = charts(w); on = c >= 0; n = c.max() + 1; lo = np.full((n, 2), 9e9); hi = -lo
    for k in range(3): np.minimum.at(lo, c[on], w.L[on, k]); np.maximum.at(hi, c[on], w.L[on, k])
    bad = on.copy(); bad[on] = ((hi - lo).min(1) * size < 1.7)[c[on]]; A = np.linalg.norm(np.cross(w.P[:, 1] - w.P[:, 0], w.P[:, 2] - w.P[:, 0]), axis=1); b = w.bodies(); m = b.max() + 1
    most = np.bincount(b, A * bad, m) > .4 * np.bincount(b, A * on, m); bad |= on & most[b]; w.L[bad] = -1; print('without a place in the light map: %d of %d triangles' % (bad.sum(), on.sum()))
def page(w, first, card, Q, size=4096, old=1.25, dens=None):
    """every piece a rectangle, all rectangles on shelves; the old ones keep their shape, the new ones get `dens` texels to the metre"""
    c = charts(w); nold = c.max() + 1; c[first:] = np.where(card >= 0, card + nold, -1); used = np.unique(c[c >= 0]); place = np.zeros(c.max() + 1, int); place[used] = np.arange(len(used)); c = np.where(c >= 0, place[c], -1); N = len(used); isnew = used >= nold
    T = np.zeros((len(w.P), 3, 2)); T[:first] = w.L[:first] * size; T[first:] = Q; on = c >= 0; lo = np.full((N, 2), 9e9); hi = -lo
    for k in range(3): np.minimum.at(lo, c[on], T[on, k]); np.maximum.at(hi, c[on], T[on, k])
    dens = dens or 84.0
    for _ in range(60):
        f = np.where(isnew, dens, old); wh = np.maximum((hi - lo) * f[:, None], 1.0); small = isnew & (wh.min(1) < 2); turn = wh[:, 1] > wh[:, 0]; W, H = np.where(turn, wh[:, 1], wh[:, 0]), np.where(turn, wh[:, 0], wh[:, 1]); W, H = np.ceil(W) + 2, np.ceil(H) + 2; o = np.lexsort((-W, -H)); x = y = sh = 0; at = np.zeros((N, 2)); ok = W.max() <= size
        for i in o:
            if x + W[i] > size: x, y, sh = 0, y + sh, 0
            at[i] = x + 1, y + 1; x += W[i]; sh = max(sh, H[i])
        if ok and y + sh <= size: break
        g = math.sqrt(size / (y + sh)) * .995; dens *= g; old *= g
    L = np.full_like(T, -1.0); d = (T[on] - lo[c[on]][:, None]) * f[c[on]][:, None, None]; t = turn[c[on]]; d = np.where(t[:, None, None], d[..., ::-1], d); L[on] = (d + at[c[on]][:, None]) / size; w.L = L; thin(w, size); print('light map:', N, 'pieces, new', int(isnew.sum()), 'texels/m %.1f' % dens, 'old x %.2f' % old, 'filled %.2f' % ((y + sh) / size)); return dens
# lamps that only the light map knows (plant.py: tubes(), stairs): what the game itself has is in the sector
TUBES = [dict(kind='rect', c=(-89.7, y, -3.695 + 5.6 - .66), ux=(12.5, 0, 0), uz=(0, .15, 0), n=(0, 0, -1), power=760.0, group='key', name='tubes%d' % y) for y in (33.5, 38.4, 43.4, 48.2)]
def for_bake(w, d):
    """the sector as bake.py wants it: arrays and a list of materials, lamps, rooms"""
    os.makedirs(d, exist_ok=True); b = lambda a: np.stack([a[..., 0], -a[..., 2], a[..., 1]], -1); GR = ('key', 'env', 'prac'); np.savez(f'{d}/{w.name}.npz', p=b(w.P).reshape(-1, 3).astype(np.float32), n=b(w.N).reshape(-1, 3).astype(np.float32), uv=w.U.reshape(-1, 2).astype(np.float32), luv=w.L.reshape(-1, 2).astype(np.float32), m=w.M, part=w.part, probe=w.room); mats, avg = [], []
    for i, r in enumerate(w.mats):
        t = kw.tex(r); k = ((w.cls[w.M == i][:1].tolist() or [0])[0]); g = int(r[7]) if r[7] >= 0 else -1; e = r[4:7]; tint = np.clip(r[:3] * (r[28] if t[0] >= 0 and r[28] > 0 else 1), 0, .9) * (1 - .35 * r[17])
        mats.append(dict(name=str(i), es=float(e.max()) if g >= 0 else 0, emit=[float(v / max(e.max(), 1e-6)) for v in e], group=GR[max(g, 0)], glass=[.85, .9, .88] if k == 2 else None, cut=k == 1, mul=k == 3, alb=None, tint=[1, 1, 1], scale=1, rot=0, blink=[float(v) for v in r[24:27]])); avg.append([[float(v) for v in tint], .5 if k == 1 else 1.0])
    L = list(TUBES) if w.name == 'plant' else []; ba = lambda v: [float(v[0]), float(-v[2]), float(v[1])]
    for i, l in enumerate(w.lights):
        k = int(l['kind']); q = dict(kind=('rect', 'point', 'window')[k], name='l%d' % i, c=ba(l['c']), group=GR[int(l['group'])], n=ba(l['n']))
        if k == 1: q.update(radius=float(l['hx']), power=float(l['rad'] * 4 * math.pi ** 2))
        else: q.update(ux=[v * float(l['hx']) for v in ba(l['ux'])], uz=[v * float(l['hy']) for v in ba(l['uz'])], power=float(l['rad'] * math.pi * 4 * l['hx'] * l['hy']))
        L.append(q)
    if w.name == 'plant': L.append(dict(kind='point', name='passage', c=[-93.8, 37.5, -6.295 + 1.95], radius=.04, power=9.0, group='key'))
    json.dump(dict(mats=mats, avg=avg, lights=L, atlas=4096, part_names=w.parts, probes=[dict(at=ba(p['at']), name=p['name'].decode(), sector=w.name) for p in w.probes]), open(f'{d}/{w.name}.json', 'w')); print('for baking:', len(w.P), 'triangles', len(L), 'lamps')
def make(src):
    w = kw.World('plant', src + '/plant.kwld'); strip(w); solids(w); at = {v: int(k) for k, v in NAMES['names'].items()}; s = Work(w, at, dict(SCALE)); port = line.build(s); cellar.build(s, w); cellar.lamps(w); first, card, Q, body = s.done(); page(w, first, card, Q); import scars; scars.mark(w, {**{n: [i for i in range(len(w.mats)) if NAMES['names'].get(str(i)) == n] for n in scars.HOW}, **{n: i for n, i in at.items() if n not in NAMES['names'].values()}}); return w, first, body
if __name__ == '__main__':
    if sys.argv[1] == 'for_bake': for_bake(kw.World(sys.argv[2]), sys.argv[3]); sys.exit()
    w, first, body = make(sys.argv[1]); used = np.unique(w.M); w.save(os.environ.get('OUT'))
    if '--bake' in sys.argv: for_bake(w, sys.argv[sys.argv.index('--bake') + 1])
