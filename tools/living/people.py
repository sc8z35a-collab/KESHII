"""People of the town and the inspector: bodies, clothes, hair and bones of MakeHuman (CC0), grown to the sizes of Japan.

A person is a list of surfaces (points, normals, picture coordinates, triangles, material, three bones and weights per point) and a skeleton.
Lengths in metres, y up, looking along +z; feet on 0.
"""
import gzip, json, os, re
import numpy as np

MH = os.environ.get('KESHII_MH', '/tmp/claude-0/s/409333587856/scratchpad/mh')
D, S = MH + '/mp/data', MH + '/sys'


def obj(path, groups=False):
    V, T, F, G, g = [], [], [], [], ''
    for l in open(path, errors='replace'):
        w = l.split()
        if not w: continue
        if w[0] == 'v': V.append([float(x) for x in w[1:4]])
        elif w[0] == 'vt': T.append([float(x) for x in w[1:3]])
        elif w[0] == 'g': g = w[1] if len(w) > 1 else ''
        elif w[0] == 'f':
            q = [tuple(int(x) - 1 if x else 0 for x in p.split('/')[:2]) for p in w[1:]]
            q = [p if len(p) > 1 else (p[0], 0) for p in q]
            for k in range(1, len(q) - 1): F.append((q[0], q[k], q[k + 1])); G.append(g)
    F = np.array(F)
    return np.array(V), np.array(T or [[0, 0]]), F[..., 0], F[..., 1], np.array(G)


BASE = obj(D + '/3dobjs/base.obj')
_t = {}


def target(name):
    if name not in _t:
        f = f'{D}/targets/{name}.target.gz'
        if not os.path.exists(f): _t[name] = None; print('no', name)
        else:
            R = np.array([[float(x) for x in l.split()] for l in gzip.open(f, 'rt') if l.strip() and l[0] != '#'])
            _t[name] = (R[:, 0].astype(int), R[:, 1:]) if len(R) else None
    return _t[name]


def grow(sex, years, race='asian', muscle=.5, weight=.5, height=.5, ideal=.5, extra=()):
    """The points of the base body, in decimetres, as MakeHuman mixes them."""
    V = BASE[0].copy()
    age = [('child', 1 - (years - 10) / 15), ('young', (years - 10) / 15)] if years < 25 else [('young', 1 - (years - 25) / 65), ('old', (years - 25) / 65)]
    third = lambda x, lo, mid, hi: [(n, w) for n, w in ((lo, max(0, 1 - 2 * x)), (mid, 1 - abs(2 * x - 1)), (hi, max(0, 2 * x - 1))) if w > 1e-3]
    M, W = third(muscle, 'minmuscle', 'averagemuscle', 'maxmuscle'), third(weight, 'minweight', 'averageweight', 'maxweight')
    H = [(n, w) for n, w in (('minheight', max(0, 1 - 2 * height)), ('maxheight', max(0, 2 * height - 1))) if w > 1e-3]
    I = [(n, w) for n, w in (('uncommonproportions', max(0, 1 - 2 * ideal)), ('idealproportions', max(0, 2 * ideal - 1))) if w > 1e-3]
    todo = []
    for a, wa in age:
        if wa < 1e-3: continue
        todo.append((f'macrodetails/{race}-{sex}-{a}', wa))
        for m, wm in M:
            for q, wq in W:
                todo.append((f'macrodetails/universal-{sex}-{a}-{m}-{q}', wa * wm * wq))
                for h, wh in H: todo.append((f'macrodetails/height/{sex}-{a}-{m}-{q}-{h}', wa * wm * wq * wh))
                for i, wi in I: todo.append((f'macrodetails/proportions/{sex}-{a}-{m}-{q}-{i}', wa * wm * wq * wi))
    for n, w in list(todo) + list(extra):
        t = target(n)
        if t is not None: V[t[0]] += t[1] * w
    return V


def cube(V, name, G=json.load(open(D + '/mesh_metadata/basemesh_vertex_groups.json'))):
    return np.concatenate([V[a:b + 1] for a, b in G[name]]).mean(0)


RIG = json.load(open(D + '/rigs/standard/rig.game_engine.json'))
RIG = RIG.get('bones', RIG)
NAMES = [n for n in RIG if n != 'Root']
def _order():
    out = []
    def go(p):
        for n in NAMES:
            if (RIG[n]['parent'] or '') == p: out.append(n); go(n)
    go('Root'); go('')
    return out
BONES = _order()


def skeleton(V):
    def at(q):
        if 'cube_name' in q and q.get('strategy') == 'CUBE': return cube(V, q['cube_name'])
        if q.get('strategy') == 'MEAN': return V[q['vertex_indices']].mean(0)
        if q.get('strategy') == 'VERTEX': return V[q['vertex_index']]
        raise SystemExit(q)
    return np.array([at(RIG[n]['head']) for n in BONES]), np.array([at(RIG[n]['tail']) for n in BONES]), [BONES.index(RIG[n]['parent']) if RIG[n]['parent'] in BONES else -1 for n in BONES]


def _weights():
    W = np.zeros((len(BASE[0]), len(BONES)), np.float32)
    for n, l in json.load(open(D + '/rigs/standard/weights.game_engine.json'))['weights'].items():
        if n in BONES:
            for i, w in l: W[i, BONES.index(n)] = w
    lost = W.sum(1) < 1e-6
    W[lost, BONES.index('head')] = 1
    return W / W.sum(1, keepdims=True)
WEIGHTS = _weights()


def fitted(path, V):
    """A piece of clothing drawn over this body: points, picture coordinates, triangles, weights, points of the body that it hides."""
    d = os.path.dirname(path)
    ref, w, off, hide, part, file, scale = [], [], [], set(), '', None, {}
    for l in open(path, errors='replace'):
        q = l.split()
        if not q or q[0][0] == '#': continue
        if q[0] == 'obj_file': file = q[1]
        elif q[0] in ('x_scale', 'y_scale', 'z_scale'): scale[q[0][0]] = (int(q[1]), int(q[2]), float(q[3]))
        elif q[0] == 'verts': part = 'v'
        elif q[0] == 'delete_verts': part = 'd'
        elif re.match(r'^-?\d', q[0]):
            if part == 'v':
                if len(q) == 1: ref.append([int(q[0])] * 3); w.append([1, 0, 0]); off.append([0, 0, 0])
                else: ref.append([int(x) for x in q[:3]]); w.append([float(x) for x in q[3:6]]); off.append([float(x) for x in q[6:9]])
            elif part == 'd':
                k = 0
                while k < len(q):
                    if k + 2 < len(q) and q[k + 1] == '-': hide.update(range(int(q[k]), int(q[k + 2]) + 1)); k += 3
                    else: hide.add(int(q[k])); k += 1
    ref, w, off = np.array(ref), np.array(w), np.array(off)
    s = np.array([abs(V[a][k] - V[b][k]) / c if c else 1 for k, (a, b, c) in enumerate(scale.get(x, (0, 0, 0)) for x in 'xyz')])
    P = (V[ref] * w[..., None]).sum(1) + off * s
    W = np.clip((WEIGHTS[ref] * np.abs(w)[..., None]).sum(1), 0, None)
    _, T, F, FT, _ = obj(f'{d}/{file}')
    return P, T, F, FT, W / W.sum(1, keepdims=True), hide


def smooth(P, F):
    n = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]])
    N = np.zeros_like(P)
    for k in range(3): np.add.at(N, F[:, k], n)
    return N / (np.linalg.norm(N, axis=1, keepdims=True) + 1e-12)


def person(sex, years, wear, hair, brow='eyebrow001', skin=None, tall=None, **form):
    """wear: names of clothes and shoes. The result: skeleton and surfaces, tall metres high."""
    V = grow(sex, years, **form)
    out, hide = [], set()
    def put(kind, P, T, F, FT, W, N=None):
        out.append(dict(kind=kind, P=P, N=smooth(P, F) if N is None else N, T=T, F=F, FT=FT, W=W))
    for c in wear:
        P, T, F, FT, W, h = fitted(f'{S}/clothes/{c}/{c}.mhclo', V)
        hide |= h
        put(c, P, T, F, FT, W)
    if hair:
        P, T, F, FT, W, h = fitted(f'{S}/hair/{hair}/{hair}.mhclo', V); put(hair, P, T, F, FT, W)
    P, T, F, FT, W, h = fitted(f'{S}/eyes/high-poly/high-poly.mhclo', V); put('eyes', P, T, F, FT, W)
    for q, k in ((f'{S}/eyebrows/{brow}/{brow}.mhclo', 'brow'), (f'{S}/eyelashes/eyelashes01/eyelashes01.mhclo', 'lash')):
        P, T, F, FT, W, h = fitted(q, V); put(k, P, T, F, FT, W)
    B, T, F, FT, G = BASE
    body = G == 'body'
    N = smooth(V, F[body])
    gone = np.zeros(len(V), bool); gone[list(hide)] = True
    keep = body & ~gone[F].all(1)
    put('skin', V, T, F[keep], FT[keep], WEIGHTS, N)
    H, E, up = skeleton(V)
    floor = min(q['P'][np.unique(q['F'])][:, 1].min() for q in out)
    top = V[:13380, 1].max()
    k = tall / (top - floor) if tall else .1
    f = lambda P: (P - [0, floor, 0]) * k
    for q in out: q['P'] = f(q['P'])
    return dict(parts=out, head=f(H), tail=f(E), up=up, tall=(top - floor) * k)


if __name__ == '__main__':
    p = person('male', 38, ['male_worksuit01', 'shoes02'], 'short02', height=.45)
    print(p['tall'], [(q['kind'], len(q['P']), len(q['F'])) for q in p['parts']], len(BONES))
    for n, h, u in zip(BONES, p['head'], p['up']): print(n, np.round(h, 3), u, end='; ')
