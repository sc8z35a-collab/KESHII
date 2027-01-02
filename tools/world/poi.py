"""Places worth a journey and the ways between them, from the hard parts of the world: <world>/{town,flat,plant}.json -> native/src/game/poi.h
usage: poi.py <dir with the json files> <out.h>"""
import heapq, json, math, sys
import numpy as np

W, OUT = sys.argv[1], sys.argv[2]
G, F = -3.845, -0.845
rng = np.random.default_rng(43)
S = {k: json.load(open(f'{W}/{k}.json'))['solids'] for k in ('town', 'flat', 'plant')}
SPOT = ['Favourite', 'Territory', 'Desk', 'Kitchen', 'Bed', 'Entrance', 'Floor', 'Memorable', 'Living', 'Bath', 'Balcony', 'Stairs', 'Road', 'Roadside', 'Asphalt', 'Grounds', 'Cars', 'Signs',
        'Buildings', 'Sky', 'Sun', 'Exhaust', 'CityAir', 'FirstRoof', 'Glass', 'People', 'Endless', 'Park', 'Shop', 'Drain', 'Belt', 'Inspection', 'InspectionWall', 'Board', 'BoxInside', 'HallFloor',
        'Server', 'PitWall', 'PitFloor']
WALK, CLIMB, SLIP = 0, 1, 2                 # on the level (or up a kerb); up or down something steep; under a door


def rect(s):
    """footprint of a solid: centre, two half axes, z range"""
    ax, h, c = np.array(s['ax']), s['h'], s['c']
    tall = sum(abs(ax[i][2]) * h[i] for i in range(3))
    return c, ax, h, c[2] - tall, c[2] + tall


class Layer:
    """One storey: how high the ground is in every cell, and where nobody gets through."""
    def __init__(s, solids, x0, x1, y0, y1, d, base, step, body, skip=()):
        s.x0, s.y0, s.d = x0, y0, d
        s.w, s.h = int((x1 - x0) / d) + 1, int((y1 - y0) / d) + 1
        s.top = np.full((s.h, s.w), -99.0)
        X, Y = np.meshgrid(x0 + np.arange(s.w) * d, y0 + np.arange(s.h) * d)
        low, wall = [], []
        for q in solids:
            c, ax, h, a, b = rect(q)
            if q['name'] in skip or a > base + step + 0.12 or b < base - 0.35:
                continue
            (low if b <= base + step else wall).append((c, ax, h, a, b))

        def mask(c, ax, h, grow):
            i0, i1 = [int(np.clip((c[0] + k * (sum(abs(ax[i][0]) * h[i] for i in range(3)) + grow + d) - x0) / d, 0, s.w)) for k in (-1, 1)]
            j0, j1 = [int(np.clip((c[1] + k * (sum(abs(ax[i][1]) * h[i] for i in range(3)) + grow + d) - y0) / d, 0, s.h)) for k in (-1, 1)]
            i1, j1 = i1 + 1, j1 + 1
            m = np.ones(X[j0:j1, i0:i1].shape, bool)
            for i in range(3):
                n = math.hypot(ax[i][0], ax[i][1])
                if n < 0.3:
                    continue
                e = sum(abs(ax[i][0] * ax[k][0] + ax[i][1] * ax[k][1]) * h[k] for k in range(3))
                m &= np.abs((X[j0:j1, i0:i1] - c[0]) * ax[i][0] + (Y[j0:j1, i0:i1] - c[1]) * ax[i][1]) <= e + grow * n
            return (slice(j0, j1), slice(i0, i1)), m
        for c, ax, h, a, b in low:
            k, m = mask(c, ax, h, 0)
            s.top[k] = np.where(m, np.maximum(s.top[k], b), s.top[k])
        s.shut = s.top < -50
        for c, ax, h, a, b in wall:
            k, m = mask(c, ax, h, body)
            s.shut[k] |= m & (a < s.top[k] + 0.085)
        s.dear = np.ones_like(s.top)

    def cell(s, x, y):
        return int(round((y - s.y0) / s.d)), int(round((x - s.x0) / s.d))

    def at(s, x, y):
        j, i = s.cell(x, y)
        return s.top[j, i]

    def free(s, x, y):
        j, i = s.cell(x, y)
        return 0 <= j < s.h and 0 <= i < s.w and not s.shut[j, i]

    def clear(s, a, b, rise=0.24):
        n = max(2, int(math.hypot(b[0] - a[0], b[1] - a[1]) / (0.5 * s.d)))
        was = None
        for k in range(n + 1):
            j, i = s.cell(a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n)
            if not (0 <= j < s.h and 0 <= i < s.w) or s.shut[j, i] or (was is not None and abs(s.top[j, i] - was) > rise):
                return False
            was = s.top[j, i]
        return True

    def near(s, x, y, r):
        if s.free(x, y):
            return x, y
        best = None
        for j in range(int(-r / s.d), int(r / s.d) + 1):
            for i in range(int(-r / s.d), int(r / s.d) + 1):
                p = (x + i * s.d, y + j * s.d)
                e = math.hypot(i, j) * s.d
                if e <= r and s.free(*p) and (best is None or e < best[0]):
                    best = e, p
        return best and best[1]


nodes, edges = [], []
def node(x, y, z): nodes.append((x, y, z)); return len(nodes) - 1
def edge(a, b, kind=WALK): edges.append((a, b, kind))


def mesh(L, step, reach):
    """nodes on a loose grid wherever one can stand, tied to those that can be reached in a straight line"""
    grid = {}
    for j in range(int(L.h * L.d / step) + 1):
        for i in range(int(L.w * L.d / step) + 1):
            p = L.near(L.x0 + (i + 0.5 * (j % 2)) * step, L.y0 + j * step, step * 0.35)
            if p and all(math.dist(p, nodes[k][:2]) > step * 0.45 for g in ((-1, -1), (0, -1), (1, -1), (-1, 0)) for k in grid.get((i + g[0], j + g[1]), ())):
                grid.setdefault((i, j), []).append(node(p[0], p[1], L.at(*p)))
    for (i, j), ks in grid.items():
        for dj in range(0, 2):
            for di in range(-1, 2):
                if dj == 0 and di < 0:
                    continue
                for a in ks:
                    for b in grid.get((i + di, j + dj), ()):
                        if a != b and math.dist(nodes[a][:2], nodes[b][:2]) < reach and L.clear(nodes[a], nodes[b]):
                            edge(a, b)
    return [k for v in grid.values() for k in v]


town = Layer([q for q in S['town']] + [q for q in S['plant'] if -q['c'][1] > -30.5], -111.5, 45.0, -47.5, 61.5, 0.2, G, 0.33, 0.06, skip=('gate',))
flat = Layer(S['flat'], -4.9, 2.8, -4.4, 6.5, 0.05, F, 0.20, 0.03)
outer = mesh(town, 3.4, 5.6)
inner = mesh(flat, 0.55, 0.95)


def closest(ks, p, L=None, k=3, far=9.0):
    r = sorted(ks, key=lambda n: math.dist(nodes[n][:2], p[:2]))
    out = [n for n in r[:24] if math.dist(nodes[n][:2], p[:2]) < far and (L is None or L.clear(nodes[n], p))][:k]
    return out


# ---- the stairs of the house: from the ground to the gallery before the door, one step after the other
treads = sorted((rect(q) for q in S['town'] if q['name'] in ('st_t', 'st_l') and rect(q)[4] < -0.90), key=lambda r: r[4])
last = None
chain = []
for c, ax, h, a, b in treads:
    chain.append(node(c[0], c[1], b))
for a, b in zip(chain, chain[1:]):
    edge(a, b)
foot = (treads[0][0][0] + 0.55, treads[0][0][1])
foot = town.near(foot[0], foot[1], 1.5)
n0 = node(foot[0], foot[1], town.at(*foot))
edge(n0, chain[0])
for k in closest(outer, foot, None, 3):
    edge(n0, k)
gallery = [node(x, 7.05, -0.94) for x in (-4.4, -2.9, -1.36, 0.6, 3.5, 7.0, 11.0, 15.0)]
edge(chain[-1], gallery[0])
for a, b in zip(gallery, gallery[1:]):
    edge(a, b)
door_in = flat.near(-1.36, 5.95, 0.5)
n1 = node(door_in[0], door_in[1], flat.at(*door_in))
edge(gallery[2], n1, SLIP)
for k in closest(inner, door_in, flat, 3, 2.0):
    edge(n1, k)

# ---- things one can climb up: name -> where it stands before it, where on top
def climb(L, ks, base, top, z):
    b = L.near(base[0], base[1], 0.6 if L is flat else 1.4)
    if not b:
        return None
    n = node(b[0], b[1], L.at(*b))
    t = node(top[0], top[1], z)
    for k in closest(ks, b, L, 3, 2.0 if L is flat else 7.0) or closest(ks, b, None, 1, 7.0):
        edge(n, k)
    edge(n, t, CLIMB)
    return t


TABLE = -0.125
table = climb(flat, inner, (0.80, -0.40), (0.62, -0.38), TABLE)
t2 = climb(flat, inner, (-0.80, 0.41), (-0.62, 0.37), TABLE)
mid = node(0.0, -0.32, TABLE)
edge(table, mid), edge(mid, t2)
tops = {}
for name, base, top, z in (('kitchen', (0.3, 1.85), (0.25, 2.12), 0.0), ('sofa', (0.15, -1.2), (-0.05, -1.45), -0.35), ('low', (0.55, -1.5), (0.78, -1.5), -0.49), ('bed', (-2.55, 3.7), (-2.95, 3.95), -0.24),
                           ('desk', (-2.0, 5.95), (-2.2, 5.95), -0.11), ('side', (-4.1, 5.05), (-4.3, 5.02), -0.45), ('kotatsu', (-2.75, -1.6), (-3.0, -1.5), -0.42), ('chair', (0.75, 0.9), (0.5, 0.9), -0.36),
                           ('tub', (1.85, 4.3), (1.965, 4.3), -0.28)):
    tops[name] = climb(flat, inner, base, top, z)
bal = Layer(S['flat'], -4.9, 2.8, -4.4, -3.05, 0.05, -0.94, 0.12, 0.03)
balc = mesh(bal, 0.55, 0.95)
bi, bo = flat.near(1.3, -2.8, 0.4), bal.near(1.3, -3.2, 0.4)
if bi and bo:
    a, b = node(bi[0], bi[1], flat.at(*bi)), node(bo[0], bo[1], bal.at(*bo))
    edge(a, b, SLIP)
    for k in closest(inner, bi, flat, 3, 2): edge(a, k)
    for k in closest(balc, bo, bal, 3, 2): edge(b, k)

pois = []
def poi(spot, site, p, look): pois.append((SPOT.index(spot), site, tuple(p), tuple(look)))
HOME, FACTORY, PIT = 'HOME', 'FACTORY', 'PIT'

roofs = []
for q in S['town']:
    c, ax, h, a, b = rect(q)
    if q['name'] in ('shd', 'cl_s', 'ss', 'bench', 'vbin', 'cooler', 'cf_t', 'slide', 'car', 'cu_c', 'guard', 'pallet', 'planter_pot_clay', 'wt', 'booth', 'gg_tb', 'pk_post', 'cartons') and 0.3 < b - G < 2.7 and h[0] > 0.12 and h[1] > 0.12 and abs(ax[2][2]) > 0.95:
        out = max(((sx * (h[0] + 0.2), sy * (h[1] + 0.2)) for sx, sy in ((0, -1), (0, 1), (1, 0), (-1, 0))), key=lambda o: town.free(c[0] + ax[0][0] * o[0] + ax[1][0] * o[1], c[1] + ax[0][1] * o[0] + ax[1][1] * o[1]))
        n = math.hypot(*out)
        g = lambda k: (c[0] + (ax[0][0] * out[0] + ax[1][0] * out[1]) * k, c[1] + (ax[0][1] * out[0] + ax[1][1] * out[1]) * k)
        if town.free(*g(1)) and len(roofs) < 26 and all(math.dist(c[:2], r[:2]) > 3 for r in roofs):
            t = climb(town, outer, g(1), g((n - 0.32) / n), b)
            if t is not None:
                roofs.append((c[0], c[1], t, b))
drains = []
for i in range(18):
    x = -108 + i * 9.0
    if not -66 < x < -50 and x < 45:
        for y in (11.24, 16.76):
            p = town.near(x, y, 0.8)
            if p:
                n = node(p[0], p[1], town.at(*p))
                for k in closest(outer, p, town, 3, 7): edge(n, k)
                drains.append(n)

# only what hangs together
def component(start):
    nb = {}
    for a, b, _ in edges:
        nb.setdefault(a, []).append(b), nb.setdefault(b, []).append(a)
    seen, todo = {start}, [start]
    while todo:
        for k in nb.get(todo.pop(), ()):
            if k not in seen:
                seen.add(k), todo.append(k)
    return seen
alive = component(mid)
print('nodes', len(nodes), 'joined to the table', len(alive), 'edges', len(edges), 'roofs', len(roofs), 'drains', len(drains))

# ---------------------------------------------------------------------------------------------- places
def spot_near(x, y, r=2.2, L=town):
    """where one stands to look at (x, y): a cell in the open next to it"""
    best = None
    for k in range(48):
        a, e = k * 2.399, 0.25 + r * k / 48
        p = (x + math.cos(a) * e, y + math.sin(a) * e)
        if L.free(*p):
            best = p
            break
    return best
def out(spot, c, z=None, r=2.2):
    p = spot_near(c[0], c[1], r)
    if p and all(math.dist(p, q[2][:2]) > 0.8 for q in pois if q[1] == HOME and q[2][2] < -2):
        poi(spot, HOME, (p[0], p[1], town.at(*p)), (c[0], c[1], c[2] if z is None else z))

names = {}
for q in S['town']:
    names.setdefault(q['name'], []).append(q)
def take(spot, kinds, most=999, r=2.2, apart=2.5):
    got = []
    for n in kinds.split():
        for q in names.get(n, []):
            if len(got) < most and all(math.dist(q['c'][:2], g[:2]) > apart for g in got) and -111 < q['c'][0] < 45 and -47 < q['c'][1] < 61:
                got.append(q['c']), out(spot, q['c'], None, r + max(q['h'][:2]))
take('Cars', 'car covered_car tr_cab bike', 34)
take('Signs', 'sign_p sg_p bs_p gp nb pole sm_r stand', 30)
take('Shop', 'vending cooler cf_t vg_f magazines cp vbin shd', 14)
take('Park', 'slide swing sand_k bench wt football tree planter_pot_clay', 52)
take('Buildings', 'body ap_s cl hall_s of chim booth sh_e bk_w tank', 40, 3.5, 6)
take('Glass', 'sh_s steelwin sh_n ap_n', 14, 3.0, 5)
take('People', 'step cu_c gg_tb dock pb_p', 30, 1.6, 4)
take('Grounds', 'lot lot_g bay', 34, 1.5, 6)
for c in ((-111, 13), (44.5, 13), (-58, 60.5), (-58, -46.5), (41.5, -10), (-18.5, 28.6), (-88, 24), (-30, 30)):
    out('Endless', c, 6.0, 4)
for x in range(-104, 44, 12):
    out('Roadside', (x, 10.6, G)), out('Exhaust', (x + 5, 17.4, G + 0.4))
for x in range(-100, 40, 16):
    out('Road', (x, 13.0, G)), out('Asphalt', (x + 6, 15.2, G))
for y in range(-44, 60, 13):
    if not 8 < y < 20:
        out('Road', (-59.5, y, G)), out('Roadside', (-53.0, y + 5, G))
for x in range(-46, 40, 17):
    out('CityAir', (x, 18.0, 2.0)), out('Sky', (x + 7, 10.0, 60.0)), out('Sun', (x + 3, -9.0, 60.0))
for c in ((-62, 24), (-54, 30), (-84, 22), (-98, 25), (-20, 34), (10, 38), (-3, 9)):
    out('CityAir', (*c, 2.0)), out('Sky', (c[0] + 3, c[1] + 2, 60.0)), out('Sun', (c[0] - 4, c[1], 60.0))
for x, y, t, b in roofs:
    if t in alive: poi('FirstRoof', HOME, nodes[t], (x, y - 20, 10))
for n in drains[::2]:
    poi('Drain', HOME, nodes[n], nodes[n])
outside = [p for p in pois]
tries = 0
while len(outside) < 350 and tries < 9000:                    # further on along the ways
    tries += 1
    n = nodes[outer[rng.integers(len(outer))]]
    spot = 'Asphalt' if 11 < n[1] < 17 or -62 < n[0] < -54 else 'Roadside' if 9 < n[1] < 19 or -64 < n[0] < -52 else 'Grounds'
    k = len(pois)
    out(spot, (n[0], n[1], G + 1.0))
    if len(pois) > k: outside.append(pois[-1])
pois = outside[:350]

room = lambda x, y: flat.near(x, y, 0.5)
def home(spot, x, y, look=None, z=None):
    if z is None:
        p = room(x, y)
        if not p: print('no room at', x, y); return
        p = (*p, flat.at(*p))
    else: p = (x, y, z)
    poi(spot, HOME, p, look or (p[0], p[1], p[2] + 0.3))
k0 = len(pois)
for x, y in ((-0.40, -0.25), (0.35, -0.30), (0.0, -0.38), (0.60, 0.1), (-0.62, 0.1), (0.3, 0.36), (-0.3, 0.36)): home('Desk', x, y, (0, -5, 0), TABLE)
for n, spot, look in (('kitchen', 'Kitchen', (0.6, 2.3, 0.2)), ('sofa', 'Living', (2.5, -1.3, 0.2)), ('low', 'Living', (2.5, -1.3, 0.2)), ('bed', 'Bed', (-4.4, 4.1, -0.3)), ('desk', 'Desk', (-2.6, 5.95, 0.1)),
                      ('side', 'Bed', (-4.36, 4.94, -0.36)), ('kotatsu', 'Living', (-3.3, -1.5, -0.4)), ('chair', 'Living', (0.4, 0.9, 0)), ('tub', 'Bath', (2.3, 4.6, -0.7))):
    if tops[n] in alive: poi(spot, HOME, nodes[tops[n]], look)
for x, y, look in ((0.5, 1.7, (0.6, 2.3, 0)), (1.6, 1.8, (2.4, 2.2, 0)), (1.9, 1.5, (2.4, 2.2, 0.4)), (-0.6, 2.2, (0, 2.3, 0))): home('Kitchen', x, y, look)
for x, y, look in ((-2.5, 3.6, (-3.6, 4.1, -0.3)), (-2.4, 4.9, (-3.6, 4.1, -0.3)), (-3.8, 3.0, (-4.8, 3.0, 0.6)), (-4.2, 5.6, (-3.5, 6.4, 0.6))): home('Bed', x, y, look)
for x, y, look in ((-1.3, 5.4, (-1.36, 6.4, 0.2)), (-1.0, 5.9, (-1.36, 6.4, 0.2)), (-1.5, 6.1, (-1.36, 6.4, 0.2)), (-1.2, 4.7, (-1.36, 6.4, 0.2))): home('Entrance', x, y, look)
for x, y in ((1.5, 0.5), (-1.2, -0.6), (1.2, -0.6), (0.2, 1.4), (-1.3, 3.4), (-1.4, 1.9), (1.6, -2.4), (-0.2, -2.6), (-2.6, -0.6), (-2.6, 1.3), (-1.0, -1.6)): home('Floor', x, y)
for x, y in ((0.2, 4.4), (0.5, 4.6), (1.4, 4.3), (0.0, 3.2)): home('Bath', x, y)
for n in balc[::max(1, len(balc) // 4)][:4]: poi('Balcony', HOME, nodes[n], (0, -30, 4))
for n in (chain[-1], gallery[1], gallery[4]): poi('Stairs', HOME, nodes[n], (0, 30, 2))
homes = pois[k0:]
i = 0
while len(homes) < 50:
    n = nodes[inner[(i * 37 + 11) % len(inner)]]; i += 1
    if all(math.dist(n[:2], p[2][:2]) > 0.35 for p in homes): poi('Floor', HOME, n, (n[0], n[1], n[2] + 0.4)); homes = pois[k0:]
pois = pois[:k0] + homes[:50]
# the works and the cellar in the coordinates of their own stages (x, up, -y): written the other way round here like everything else
for spot, x, up, z, lx, lu, lz in (('Belt', -0.13, 0.0402, -0.10, -0.3, 0.05, -0.23), ('Belt', -0.20, 0.0402, -0.15, -0.4, 0.05, -0.3), ('Inspection', 0.0, 0.0, 0.05, 0.0, 0.3, 0.3), ('Inspection', -0.06, 0.0, 0.10, 0.0, 0.3, 0.3),
                                   ('InspectionWall', 0.05, 0.0, -0.20, 0.05, 0.2, -0.4), ('Board', -0.02, 0.0, -0.16, -0.02, 0.1, -0.3), ('BoxInside', 0.42, 0.0, 0.05, 0.42, 0.05, 0.05), ('BoxInside', 0.33, 0.0, 0.10, 0.42, 0.05, 0.05),
                                   ('Server', 0.250, 0.007, -0.10, 0.300, 0.05, -0.134), ('HallFloor', 0.10, 0.0, 0.16, 0.1, 0.3, 0.4), ('HallFloor', -0.30, 0.0, 0.10, -0.232, 0, -0.004), ('HallFloor', 0.55, 0.0, -0.05, 0.6, 0.2, -0.4)):
    poi(spot, FACTORY, (x, -z, up), (lx, -lz, lu))
for spot, x, up, z, lx, lu, lz in (('PitWall', -0.40, 0.0, -0.40, -0.6, 0.2, -0.6), ('PitWall', 0.40, 0.0, -0.40, 0.6, 0.2, -0.6), ('PitFloor', 0.0, 0.0, -0.10, 0, 0.4, 0), ('PitFloor', 0.20, 0.0, 0.0, 0.3, 0.2, 0.0)):
    poi(spot, PIT, (x, -z, up), (lx, -lz, lu))

# every place hangs on the net
for n, (spot, site, p, look) in enumerate(pois):
    if site != HOME or any(math.dist(p, nodes[k]) < 0.02 for k in range(len(nodes))):
        continue
    k = node(*p)
    if p[2] > -2:
        L, ks = flat, inner
        if abs(p[2] - TABLE) < 0.01:
            edge(k, mid), edge(k, table), edge(k, t2); continue
    else: L, ks = town, outer
    for q in closest([a for a in ks if a in alive], p, L, 3, 2.0 if L is flat else 8.0) or closest([a for a in ks if a in alive], p, None, 1, 30): edge(k, q)
alive = component(mid)
lost = [SPOT[p[0]] for p in pois if p[1] == HOME and not any(math.dist(p[2], nodes[k]) < 0.02 for k in alive)]
print('places', len(pois), 'not reachable', lost)

keep = sorted(alive)
at = {k: i for i, k in enumerate(keep)}
E = sorted({(min(at[a], at[b]), max(at[a], at[b]), k) for a, b, k in edges if a in at and b in at and a != b})
v = lambda p: '{%.3ff,%.3ff,%.3ff}' % (p[0], p[2], -p[1])
with open(OUT, 'w') as f:
    f.write('// Written by tools/world/poi.py: places worth a journey, and the net of ways that ties them together. x right, y up, z towards the viewer; metres.\n#pragma once\n#include <cstdint>\n\n#include "core/math.h"\n\nnamespace poi {\n')
    f.write('struct Poi { uint8_t spot, site; vec3 p, look; };      // life::Spot; where one stands, and what there is to see\nenum Way : uint8_t { WALK, CLIMB, SLIP };\nstruct Edge { uint16_t a, b; uint8_t way; };\n')
    f.write('constexpr int OUTSIDE = 350, INSIDE = 50, WORKS = 12, CELLAR = 4, COUNT = %d, NODES = %d, EDGES = %d, DRAINS = %d, TABLE_NODE = %d, DOOR_NODE = %d;\n' % (len(pois), len(keep), len(E), len([d for d in drains if d in at]), at[mid], at[n1]))
    f.write('extern const Poi ALL[COUNT];\nextern const vec3 NODE[NODES];\nextern const Edge EDGE[EDGES];\nextern const uint16_t DRAIN[DRAINS];\n}  // namespace poi\n')
site = {HOME: 2, FACTORY: 0, PIT: 1}
with open(OUT.replace('.h', '.cpp'), 'w') as f:
    f.write('// Written by tools/world/poi.py.\n#include "game/poi.h"\n\nnamespace poi {\nconst Poi ALL[COUNT] = {\n')
    rows = ['{%d,%s,%s,%s}' % (s, site[w], v(p), v(l)) for s, w, p, l in pois]
    f.write(',\n'.join(','.join(rows[i:i + 4]) for i in range(0, len(rows), 4)) + '};\nconst vec3 NODE[NODES] = {\n')
    rows = [v(nodes[k]) for k in keep]
    f.write(',\n'.join(','.join(rows[i:i + 8]) for i in range(0, len(rows), 8)) + '};\nconst Edge EDGE[EDGES] = {\n')
    rows = ['{%d,%d,%d}' % e for e in E]
    f.write(',\n'.join(','.join(rows[i:i + 16]) for i in range(0, len(rows), 16)) + '};\nconst uint16_t DRAIN[DRAINS] = {' + ','.join(str(at[d]) for d in drains if d in at) + '};\n}  // namespace poi\n')
from collections import Counter
print(Counter(SPOT[p[0]] for p in pois))
print('nodes', len(keep), 'edges', len(E))
