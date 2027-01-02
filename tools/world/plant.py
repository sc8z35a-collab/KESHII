"""The eraser works from inside: the hall with its line, the inspection bench, and the basement with the pit."""
from kit import *
import town
from town import HALL, G, At, box, pallet
from detail import *
from own import *
from town import box, pile

Z = HALL['z']                                   # hall floor
BENCH = (-90.0, 41.2, Z + 0.86)                 # origin of the inspection scene (middle of the turntable)
PIT = (BENCH[0] - .232, BENCH[1] - .62, BENCH[2] - 2.84)   # origin of the disposal pit; the chute falls into it
PF = PIT[2] - .62                               # basement floor
CEIL = Z - .14                                  # underside of the hall floor
BX0, BX1, BY0, BY1 = -94.6, -86.4, 38.2, 43.4   # basement room
ST = (-94.5, -89.9, 35.4, 36.7)                 # stair well: x0 x1 y0 y1


def mats():
    M = {}
    M['floor'] = mat('pl_floor', 'worn_concrete_floor', 'ph', .35, (.86, .90, .92), 1.0, rm=.80, sat=.22, wear=dict(grime=.8, stain=.4, dust=.5, mold=.2, rust=0, seed=3, base=0))
    M['paint'] = mat('pl_paint', 'concrete_floor_painted', 'ph', .5, (.62, .80, .70), 1.05, rm=.8, wear=dict(grime=.8, stain=.3, dust=.5, mold=.2, rust=0, seed=5, base=0))
    M['yellow'] = plain('pl_yellow', (.72, .46, .03), .45)
    M['black'] = plain('pl_black', (.012, .012, .013), .4)
    M['dark'] = plain('pl_dark', (.03, .03, .032), .5)
    M['white'] = plain('pl_white', (.76, .77, .75), .38)
    M['green'] = mat('pl_green', 'green_metal_rust', 'ph', 1.2, (.62, .80, .68), 1.25, sat=.75, wear=dict(rust=.9, grime=.8, dust=.6, mold=.2, stain=0, seed=5, base=0))
    M['blue'] = mat('pl_blue', 'blue_metal_plate', 'ph', 1.0, (.60, .70, .80), 1.0, sat=.7, wear=dict(rust=.8, grime=.8, dust=.6, mold=.2, stain=0, seed=6, base=0))
    M['steel'] = mat('pl_steel', 'Metal032', scale=1.4, tint=(.76, .78, .80), metal=1.0, ra=.08, nstr=.5, wear=dict(rust=.7, grime=.8, dust=.6, mold=.1, stain=0, seed=2, base=0))
    M['galv'] = mat('pl_galv', 'Metal012', scale=1.0, tint=(.80, .82, .84), metal=.9, ra=.12, nstr=.4, wear=dict(rust=.7, grime=.6, dust=.6, mold=.1, stain=0, seed=8, base=0))
    M['beam'] = plain('pl_beam', (.30, .36, .33), .55)
    M['wall'] = mat('pl_wall', 'concrete_wall_008', 'ph', .4, (.98, 1.0, 1.02), 1.05, sat=.4, wear=dict(grime=.7, stain=.3, dust=.3, mold=.8, rust=0, seed=9, base=0))
    M['dado'] = mat('pl_dado', 'painted_plaster_wall', 'ph', .5, (.42, .56, .50), 1.05, sat=.5, wear=dict(grime=.8, stain=.3, dust=.3, mold=.7, rust=0, seed=10, base=0))
    M['corr'] = mat('pl_corr', 'corrugated_iron_03', 'ph', .4, (1.0, 1.05, 1.08), 1.2, wear=dict(rust=.9, grime=.6, dust=.3, mold=.2, stain=0, seed=11, base=0))
    M['belt'] = mat('pl_belt', 'Rubber004', scale=2.2, tint=(.55, .56, .58), metal=0.0, ra=.05, scroll=.05, wear=dict(grime=.7, dust=.8, mold=.2, stain=.2, rust=0, seed=7, base=0))
    M['walk'] = mat('pl_walk', 'MetalWalkway010', scale=.8, tint=(1.4, 1.4, 1.45), metal=.8)
    M['plank'] = mat('pl_plank', 'Planks021', scale=.7, tint=(1.0, .95, .88))
    M['card'] = mat('pl_card', 'Cardboard004', scale=1.6, tint=(.92, .90, .92), bright=.82, sat=.62)
    M['rub'] = plain('pl_rubber', (.86, .85, .82), .42)
    M['sleeve'] = mat('pl_sleeve', img=sleeve_picture(), ra=.5, res=256)
    M['tube'] = glow('pl_tube', (.93, .98, 1.0), 9.0, 'key')
    M['bulb'] = glow('pl_bulb', (1.0, .80, .52), 7.0, 'prac')
    M['redl'] = glow('pl_redl', (1.0, .06, .02), 6.0, 'prac')
    M['greenl'] = glow('pl_greenl', (.05, 1.0, .2), 4.0, 'prac')
    M['glass'] = pane('pl_glass', (.88, .94, .92))
    M['pipey'] = plain('pl_pipey', (.62, .44, .06), .45)
    M['pipeb'] = plain('pl_pipeb', (.08, .22, .42), .45)
    M['piper'] = plain('pl_piper', (.50, .05, .04), .42)
    M['vat'] = mat('pl_vat', None, tint=(.92, .90, .86), ra=.18)
    M['conc'] = mat('pl_conc', 'cracked_concrete_wall', 'ph', .55, (.80, .82, .80), .95, wear=dict(grime=.8, stain=.5, dust=.3, mold=1.0, rust=0, seed=12, base=.3))
    M['concf'] = mat('pl_concf', 'dirty_concrete', 'ph', .5, (.85, .85, .83), 1.0, wear=dict(grime=.9, stain=.8, dust=.5, mold=.5, rust=0, seed=13, base=.3))
    M['iron'] = mat('pl_iron', 'rusty_metal_02', 'ph', 1.0, (.78, .72, .70), .8, metal=.5, wear=dict(rust=.9, grime=.8, dust=.4, mold=.1, stain=0, seed=14, base=.3))
    M['boot'] = plain('pl_shoe', (.05, .05, .06), .5)
    return M


def sleeve_picture():
    """The paper sleeve of the product: bands of colour, no words."""
    def f(d, im):
        d.rectangle((0, 0, 256, 128), (28, 88, 168))
        d.rectangle((0, 26, 256, 48), (246, 246, 242))
        d.rectangle((0, 82, 256, 104), (30, 34, 40))
        d.ellipse((104, 36, 152, 92), (246, 246, 242))
        d.rounded_rectangle((114, 52, 142, 76), 5, (30, 34, 40))
    return picture(OUT + '/sleeve.png', 256, 128, f)


def eraser(p, yaw, M, dressed=True, s=1.0):
    """A finished product: 43 x 17 x 11 mm."""
    box('er', (.043 * s, .017 * s, .011 * s), (p[0], p[1], p[2] + .0055 * s), M['rub'], .0018 * s, (0, 0, yaw), solid=False)
    if dressed:
        a = math.radians(yaw)
        c = (p[0] + math.cos(a) * .004 * s, p[1] + math.sin(a) * .004 * s)
        o = quad('er_s', .030 * s, .0175 * s, (c[0], c[1], p[2] + .01125 * s), M['sleeve'], (0, 0, yaw), uv=(0, 0, 1, 1))
        for k in (-1, 1):
            quad('er_s', .030 * s, .011 * s, (c[0] - math.sin(a) * k * .00875 * s, c[1] + math.cos(a) * k * .00875 * s, p[2] + .0055 * s), M['sleeve'], (90, 0, yaw + (180 if k > 0 else 0)), uv=(0, 0, 1, .4))


def shell(M):
    """Inside of the hall: floor with the stair well, walls, roof steel."""
    H_ = HALL
    x0, x1, y0, y1, h = H_['x0'], H_['x1'], H_['y0'], H_['y1'], H_['h']
    t = Z + h
    ROOM[0] = 'hall'
    # floor in pieces round the stair well and the chute
    ch = (BENCH[0] - .232, BENCH[1] + .004, .059, .056)
    xs = sorted({x0, ST[0], ch[0] - ch[2], ch[0] + ch[2], ST[1], x1})
    ys = sorted({y0, ST[2], ST[3], ch[1] - ch[3], ch[1] + ch[3], y1})
    for a, b in zip(xs, xs[1:]):
        for c, d in zip(ys, ys[1:]):
            m = ((a + b) / 2, (c + d) / 2)
            if ST[0] < m[0] < ST[1] and ST[2] < m[1] < ST[3] or abs(m[0] - ch[0]) < ch[2] and abs(m[1] - ch[1]) < ch[3]:
                continue
            box('floor', (b - a, d - c, .14), (*m, Z - .07), M['floor'], 0, solid=True, kind='floor', dens=.8, uvoff=(0, 0))
    q = lambda n, a, b, c, d, m, z=.004: quad(n, b - a, d - c, ((a + b) / 2, (c + d) / 2, Z + z), m)
    q('lane', -91.7, -88.7, y0, 39.3, M['paint'], .003)
    q('lane', x0 + 1.2, x1 - 1.2, 37.3, 39.3, M['paint'], .0032)
    for a, b, c, d in ((-91.78, -91.70, y0, 37.3), (-88.70, -88.62, y0, 37.3), (x0 + 1.2, -91.7, 37.22, 37.30), (-88.7, x1 - 1.2, 37.22, 37.30), (x0 + 1.2, -92.2, 39.3, 39.38), (-87.8, x1 - 1.2, 39.3, 39.38)):
        q('lane_l', a, b, c, d, M['yellow'], .005)
    # walls: painted below, sheet above; openings as outside
    g, dr, dk = H_['gate'], H_['door'], H_['dock']
    hs = [(g[0] - x0, g[1] - x0, Z, Z + g[2]), (dr[0] - x0, dr[1] - x0, Z, Z + dr[2])] + [(a, a + 2.4, Z + 2.4, Z + 4.2) for a in (1.4, 4.6, 7.8, 20.0, 23.2)]
    es = [(dk[0] - y0, dk[1] - y0, Z + dk[2] - .95, Z + dk[3] - .4)] + [(a, a + 2.4, Z + 2.6, Z + 4.2) for a in (1.6, 13.0, 16.4)]
    ws = [(a, a + 2.4, Z + 2.6, Z + 4.2) for a in (2.0, 8.0, 14.0)]
    lo = lambda hh: [(a, b, c, min(d, Z + 1.4)) for a, b, c, d in hh if c < Z + 1.4]
    hi = lambda hh: [(a, b, max(c, Z + 1.4), d) for a, b, c, d in hh if d > Z + 1.4]
    for n, a, b, hh in (('s', (x1 - .03, y0 + .03), (x0 + .03, y0 + .03), [(x1 - x0 - .03 - f, x1 - x0 - .03 - e, c, d) for e, f, c, d in hs]), ('e', (x1 - .03, y1 - .03), (x1 - .03, y0 + .03), [(y1 - y0 - .03 - f, y1 - y0 - .03 - e, c, d) for e, f, c, d in es]),
                        ('n', (x0 + .03, y1 - .03), (x1 - .03, y1 - .03), []), ('w', (x0 + .03, y0 + .03), (x0 + .03, y1 - .03), [(y1 - y0 - .03 - f, y1 - y0 - .03 - e, c, d) for e, f, c, d in ws])):
        wall('in_' + n, a, b, Z, Z + 1.4, .06, M['dado'], M['dado'], lo(hh))
        wall('in_' + n + '2', a, b, Z + 1.4, t, .06, M['wall'], M['wall'], hi(hh))
    # steel: columns, girders, purlins, the inside of the saw-tooth roof
    n, w = 4, (y1 - y0 + .24) / 4
    cx = [x0 + .35, -97.0, -83.4, x1 - .35]
    for x in cx:
        for i in range(n + 1):
            y = y0 - .12 + i * w
            if 0 < i < n or x in (cx[0], cx[-1]):
                y = min(max(y, y0 + .35), y1 - .35)
                if x in (cx[0], cx[-1]) or i in (1, 2, 3):
                    hbeam((x, y, Z), h + .05, M['beam'])
                    if x in (cx[1], cx[2]):
                        box('col_g', (.36, .36, 1.1), (x, y, Z + .55), M['yellow'], .01)
    for i in range(n):
        a, b = y0 - .12 + i * w, y0 - .12 + (i + 1) * w
        r = 2.0
        mesh('roof_i', [(x0, a, t - .02), (x0, b, t + r - .02), (x1, b, t + r - .02), (x1, a, t - .02)], [(0, 1, 2, 3)], M['corr'], [(0, 0), (0, 5.4), (28, 5.4), (28, 0)])
        for x in (x0 + .02, x1 - .02):
            p = [(x, a, t - .05), (x, b, t - .05), (x, b, t + r)]
            mesh('roof_e', p if x < -90 else [p[1], p[0], p[2]], [(0, 1, 2)], M['wall'], [(0, 0), (w, 0), (w, r)])
        box('gird', (x1 - x0, .16, .30), ((x0 + x1) / 2, min(max(b, y0 + .3), y1 - .3), t - .15), M['beam'], 0, solid=False)
        for x in cx:
            truss((x, a, t), (x, b, t + r), M['beam'])
        for k in range(4):
            f = (k + .5) / 4
            box('purl', (x1 - x0, .06, .10), ((x0 + x1) / 2, a + w * f, t + r * f - .10), M['beam'], 0, solid=False)
        for k in range(14):
            u = x0 + (k + .5) * (x1 - x0) / 14
            quad('sky_g', (x1 - x0) / 14 - .08, r - .25, (u, b - .03, t + r / 2 - .02), M['skylight'], (90, 0, 0))
            box('sky_m', (.06, .06, r), (x0 + k * (x1 - x0) / 14, b - .03, t + r / 2), M['beam'], 0, solid=False)
        LIGHTS.append(dict(kind='window', name='sky%d' % i, c=((x0 + x1) / 2, b - .06, t + r / 2), ux=((x1 - x0) / 2, 0, 0), uz=(0, 0, r / 2 - .15), n=(0, -1, -.35), group='env', sector='plant', probe='hall'))
    for a, b, zz, yy, nrm in ((x0 + 1.4, x0 + 10.2, Z + 3.3, y0, (0, 1, 0)), (x0 + 20.0, x0 + 25.6, Z + 3.3, y0, (0, 1, 0))):
        LIGHTS.append(dict(kind='window', name='win_s', c=((a + b) / 2, yy, zz), ux=((b - a) / 2, 0, 0), uz=(0, 0, .85), n=nrm, group='env', sector='plant', probe='hall'))
    LIGHTS.append(dict(kind='window', name='gate', c=((g[0] + g[1]) / 2, y0, Z + g[2] / 2), ux=((g[1] - g[0]) / 2, 0, 0), uz=(0, 0, g[2] / 2), n=(0, 1, 0), group='env', sector='plant', probe='hall'))


def hbeam(p, h, m, w=.20):
    for s in (-1, 1):
        box('col', (w, .018, h), (p[0], p[1] + s * w / 2, p[2] + h / 2), m, 0, solid=False)
    box('col', (.014, w, h), (p[0], p[1], p[2] + h / 2), m, 0, solid=False)
    box('col_b', (w + .12, w + .12, .02), (p[0], p[1], p[2] + .01), m, 0, solid=False)
    block((p[0], p[1], p[2] + h / 2), (w, w, h), 'metal', 0, 'column')


def truss(a, b, m):
    """Open web girder under a roof slope (a low, b high end)."""
    a, b = Vector(a), Vector(b)
    lo = Vector((a.x, a.y, a.z - .05)), Vector((b.x, b.y, a.z - .05))
    for p, q, r in ((a - Vector((0, 0, .12)), b - Vector((0, 0, .12)), .05), (lo[0], lo[1], .05)):
        tube('truss', [p, q], r, m, 4, bez=False)
    n = 6
    for i in range(1, n + 1):
        f = i / n
        p = a.lerp(b, f) - Vector((0, 0, .12))
        q = lo[0].lerp(lo[1], f)
        tube('truss', [p, q], .025, m, 4, bez=False)
        tube('truss', [lo[0].lerp(lo[1], (i - 1) / n), p], .025, m, 4, bez=False)


def tubes(M):
    """Fluorescent lamps in rows, pipes and ducts under the roof."""
    t = Z + HALL['h']
    for y in (33.5, 38.4, 43.4, 48.2):
        for x in (-101.0, -96.4, -91.8, -87.2, -82.6, -78.4):
            for s in (-.09, .09):
                box('lt', (1.25, .035, .035), (x, y + s, t - .62), M['tube'], 0, solid=False)
            box('lt_h', (1.35, .30, .06), (x, y, t - .575), M['white'], .004, solid=False)
            for u in (-.5, .5):
                tube('lt_c', [(x + u, y, t - .55), (x + u, y, t - .02)], .004, M['dark'], 4, bez=False)
        lamp('tubes%d' % int(y), 25.0, .30, (-89.7, y, t - .66), (-89.7, y, Z), 760.0, (.93, .98, 1.0), 'key', False)
    lamp('near', 1.6, .30, (-90.0, 41.0, Z + 3.05), (-90.0, 41.2, Z), 26.0, (1.0, .965, .90), 'key')
    box('nl', (1.5, .30, .07), (-90.0, 41.0, Z + 3.10), M['white'], .01, solid=False)
    for s in (-.08, .08):
        box('nl_t', (1.35, .035, .03), (-90.0, 41.0 + s, Z + 3.055), M['tube'], 0, solid=False)
    for u in (-.6, .6):
        tube('nl_c', [(-90.0 + u, 41.0, Z + 3.13), (-90.0 + u, 41.0, t - .3)], .005, M['dark'], 4, bez=False)
    # ducts and pipes
    for i, (m, r, y, z) in enumerate(((M['galv'], .22, 36.2, t - .55), (M['pipey'], .06, 35.7, t - .45), (M['pipeb'], .06, 35.5, t - .45), (M['piper'], .045, 35.32, t - .45))):
        tube('duct', [(-103.6, y, z), (-76.4, y, z)], r, m, 14 if r > .1 else 8, bez=False)
        for x in range(-102, -77, 3):
            box('duct_h', (.03, .02, .55), (x, y, z + .25), M['galv'], 0, solid=False)
        if r > .1:
            for x in range(-103, -77, 2):
                cyl('duct_r', r + .012, .03, (x, y, z), m, (0, 90, 0), 16, 0)
    for x in (-99.5, -93.0, -85.5, -80.0):
        tube('drop', [(x, 36.2, t - .55), (x, 36.2, t - .95), (x, 36.6, t - 1.2)], .12, M['galv'], 12)
    for i, x in enumerate((-103.7, -103.55, -103.4)):
        tube('wallp', [(x + .02, 50.7, Z + .1), (x + .02, 50.7, t - .4), (x + .02, 32, t - .4)], .035, (M['pipeb'], M['piper'], M['pipey'])[i], 8, bez=False)


# ------------------------------------------------------------------------------------------------ machines
def panel(A, M, u, v, w, rot=0):
    """Control box with knobs, a meter and lamps, looking to -v."""
    A.box('pn', (.60, .22, .80), (u, v, w), M['white'], .012, rot=(0, 0, rot))
    A.box('pn_d', (.52, .006, .70), (u, v - .113, w), M['galv'], .004, solid=False)
    for i in range(3):
        A.cyl('pn_m', .055, .02, (u - .15 + i * .15, v - .122, w + .20), M['black'], (90, 0, 0), 20, bevel=.004)
        A.cyl('pn_f', .046, .022, (u - .15 + i * .15, v - .122, w + .20), M['white'], (90, 0, 0), 20)
        A.box('pn_n', (.003, .002, .04), (u - .15 + i * .15, v - .134, w + .215), M['black'], rot=(0, 25 * (i - 1), 0), solid=False)
    for i in range(4):
        A.cyl('pn_b', .022, .02, (u - .17 + i * .113, v - .124, w + .02), (M['greenl'], M['redl'], M['yellow'], M['black'])[i], (90, 0, 0), 14, bevel=.003)
    for i in range(3):
        A.box('pn_s', (.03, .02, .06), (u - .14 + i * .14, v - .122, w - .16), M['dark'], .004, solid=False)


def conveyor(a, b, w, z, M, load=None, legs=True, seed=1):
    """Belt from a to b with rails, rollers and legs; load(p, i, r) puts things on it."""
    a, b = Vector((*a, Z + z)), Vector((*b, Z + z))
    d = b - a
    L = d.length
    d.normalize()
    n = Vector((-d.y, d.x, 0))
    yaw = math.degrees(math.atan2(d.y, d.x))
    c = (a + b) / 2
    quad('belt', L, w, (c.x, c.y, c.z), M['belt'], (0, 0, yaw))
    box('belt_u', (L, w, .01), (c.x, c.y, c.z - .12), M['belt'], 0, (0, 0, yaw), solid=False)
    block((c.x, c.y, c.z - .06), (L, w + .1, .12), 'metal', yaw, 'conveyor')
    for s in (-1, 1):
        q = c + n * (s * (w / 2 + .03))
        box('cv_r', (L + .1, .04, .16), (q.x, q.y, q.z - .05), M['green'], .003, (0, 0, yaw), solid=False)
    for e in (a, b):
        cyl('cv_e', .058, w, (e.x, e.y, e.z - .06), M['belt'], (90, 0, yaw), 16, 0)
    k = max(2, int(L / 1.6))
    if legs:
        for i in range(k + 1):
            p = a + d * (L * i / k)
            for s in (-1, 1):
                q = p + n * (s * (w / 2 + .03))
                box('cv_l', (.05, .05, z - .1), (q.x, q.y, Z + (z - .1) / 2), M['green'], 0, solid=False)
            box('cv_x', (.03, w, .03), (p.x, p.y, Z + .18), M['green'], 0, (0, 0, yaw), solid=False)
            block((p.x, p.y, Z + z / 2), (.06, w + .1, z), 'metal', yaw, 'cv_leg')
    if load:
        r = random.Random(seed)
        i, s = 0, .12
        while s < L - .1:
            p = a + d * s + n * r.uniform(-.3, .3) * w
            s += load((p.x, p.y, p.z), i, r, yaw)
            i += 1


def works(M):
    """The line: mixing, calender, press, cutting, sleeve machine, packing."""
    ROOM[0] = 'hall'
    # mixing vats with stairs and a platform along the west side
    for i, y in enumerate((33.6, 36.9)):
        A = At(-101.4, y, Z)
        lathe('vat', [(0, .55), (.55, .55), (1.02, .95), (1.05, 1.0), (1.05, 2.3), (1.09, 2.32), (1.09, 2.38), (1.0, 2.38), (1.0, 1.05), (.5, .62), (0, .62)], A.p(0, 0), M['steel'], 36, 40, True)
        cyl('vat_m', .985, .02, A.p(0, 0, 2.10), M['vat'], seg=36, bevel=0)
        for k in range(4):
            a = k * 1.571 + .785
            A.box('vat_l', (.10, .10, .95), (math.cos(a) * .85, math.sin(a) * .85, .47), M['green'], 0, solid=False)
        A.box('vat_b', (2.3, .22, .16), (0, 0, 2.62), M['green'], .01, solid=False)
        A.cyl('vat_mo', .20, .55, (0, 0, 2.95), M['blue'], bevel=.02, seg=20)
        A.cyl('vat_s', .035, 1.4, (0, 0, 1.95), M['steel'], seg=12)
        for k in range(3):
            A.box('vat_p', (1.5, .12, .02), (0, 0, 2.13), M['steel'], .002, (20, 0, 60 * k), solid=False)
        tube('vat_o', [A.p(.55, 0, .75), A.p(1.0, 0, .55), A.p(1.35, 0, .50), A.p(1.9, 0, .80)], .07, M['steel'], 12)
        A.cyl('vat_v', .10, .03, (1.2, 0, .74), M['piper'], seg=16, bevel=.008)
        A.tube('vat_f', [(-.4, .5, 2.4), (-.4, .5, 3.6), (-.4, 2.0 - 4.0 * i, 3.9)], .05, M['pipeb'], 8)
    box('plat', (1.3, 6.4, .05), (-103.0, 35.2, Z + 1.55), M['walk'], 0, kind='floor', solid=True)
    for y in (32.1, 35.2, 38.3):
        for x in (-103.6, -102.4):
            box('pl_l', (.07, .07, 1.53), (x, y, Z + .77), M['yellow'], 0, solid=False)
    for w in (.55, 1.05):
        tube('pl_h', [(-102.38, 32.0, Z + 1.55 + w), (-102.38, 38.4, Z + 1.55 + w)], .02, M['yellow'], 6, bez=False)
    for i in range(6):
        tube('pl_h', [(-102.38, 32.0 + i * 1.28, Z + 1.55), (-102.38, 32.0 + i * 1.28, Z + 2.6)], .018, M['yellow'], 6, bez=False)
    block((-102.38, 35.2, Z + 2.1), (.05, 6.4, 1.1), 'rail', 0, 'platform')
    for i in range(7):
        box('pl_s', (1.1, .26, .04), (-103.0, 38.6 + i * .25, Z + 1.36 - i * .205), M['walk'], 0, kind='floor', solid=True)
    for x in (-103.58, -102.42):
        tube('pl_sr', [(x, 38.4, Z + 2.55), (x, 40.2, Z + 1.05)], .02, M['yellow'], 6, bez=False)
        box('pl_ss', (.04, 2.4, .18), (x, 39.35, Z + .74), M['yellow'], 0, (-39.4, 0, 0), solid=False)
    # calender: two big rollers with a white sheet between them
    A = At(-97.8, 34.2, Z)
    for s in (-1, 1):
        A.box('cal', (1.5, .30, 2.0), (0, s * 1.05, 1.0), M['green'], .03)
        A.cyl('cal_g', .42, .16, (0, s * 1.30, 1.15), M['yellow'], (90, 0, 0), 28, bevel=.02)
    for z_, r in ((.78, .27), (1.36, .27)):
        A.cyl('cal_r', r, 1.80, (0, 0, z_), M['steel'], (90, 0, 0), 40, bevel=.004)
    A.box('cal_t', (.5, 2.4, .20), (0, 0, 2.08), M['green'], .02, solid=False)
    A.box('sheet', (3.4, 1.35, .012), (1.75, 0, 1.066), M['rub'], 0, solid=False)
    A.block((0, 0, 1.0), (.9, 1.9, 2.0), 'metal', 'calender')
    panel(A, M, -.4, -1.32, 1.35)
    conveyor((-97.2, 34.2), (-93.9, 34.2), 1.5, 1.05, M)
    # hydraulic press line and cutting along the back wall
    for i, x in enumerate((-101.2, -98.3)):
        press(At(x, 47.6, Z), M, i)
    conveyor((-96.4, 47.2), (-90.6, 47.2), .60, .85, M, lambda p, i, r, y: (box('bar', (.52, .30, .018), (p[0], p[1], p[2] + .009), M['rub'], .003, (0, 0, y + r.uniform(-4, 4)), solid=False), .62)[1], seed=3)
    cutter(At(-89.6, 47.2, Z), M)

    def blocks(p, i, r, y):
        for k in range(3):
            eraser((p[0] + r.uniform(-.03, .03), p[1] + (k - 1) * .11 + r.uniform(-.02, .02), p[2]), y + r.uniform(-24, 24), M, False)
        return .11
    conveyor((-88.7, 47.2), (-84.0, 47.2), .42, .85, M, blocks, seed=4)
    sleever(At(-83.0, 47.2, Z), M)

    def dressed(p, i, r, y):
        for k in range(2):
            eraser((p[0] + r.uniform(-.02, .02), p[1] + (k - .5) * .10 + r.uniform(-.015, .015), p[2]), y + 90 + r.uniform(-10, 10), M)
        return .095
    conveyor((-82.1, 47.2), (-78.6, 47.2), .36, .85, M, dressed, seed=5)
    conveyor((-78.2, 47.4), (-78.2, 43.0), .36, .85, M, dressed, seed=6)
    # packing tables, shelves with cartons by the dock
    for y in (33.6, 35.6):
        A = At(-81.0, y, Z)
        A.box('pt', (2.4, .9, .05), (0, 0, .86), M['plank'], .004, kind='wood', solid=True)
        for u in (-1.1, 1.1):
            for v in (-.38, .38):
                A.box('pt_l', (.05, .05, .84), (u, v, .42), M['green'], 0, solid=False)
        for i in range(3):
            c = A.p(-.8 + i * .62, .1 * (i % 2), .885)
            carton(c, (.36, .26, .20), M, 8 * i, i == 1)
        for i in range(26):
            r = random.Random(int(y * 10) + i)
            eraser(A.p(.95 + r.uniform(-.14, .14), r.uniform(-.25, .25), .885 + (.011 if i % 5 == 0 else 0)), r.uniform(0, 180), M)
    for i in range(3):
        rack(At(-77.2, 32.6 + i * 1.95, Z, 90), M, i)
    for i, (x, y) in enumerate(((-79.6, 38.6), (-78.2, 39.0), (-79.4, 40.6), (-83.6, 32.2))):
        P = At(x, y, Z, 6 * i - 8)
        pallet(P, dict(plank=M['plank']))
        for k in range(8 if i < 3 else 4):
            carton(P.p(-.27 + .54 * (k % 2), -.27 + .54 * ((k // 2) % 2), .14 + .40 * (k // 4)), (.50, .50, .38), M, 0)
    model('hand_truck', (-80.8, 38.2, Z), (0, 0, 35), 1.0, 1800)
    model('industrial_storage_cart', (-95.0, 44.6, Z), (0, 0, 88), 1.0, 3500, boxes=[(0, 0, 0, 1, 1, .5)])
    model('tool_cart', (-86.4, 44.9, Z), (0, 0, 10), 1.0, 4000)
    model('overhead_crane', (-90.0, 48.8, Z + 4.3), (0, 0, 0), 1.0, 9000, solid=False, skip=['rails'])
    for y in (47.05, 50.3):
        box('cr_r', (27.0, .20, .24), (-90.0, y, Z + 4.82), M['yellow'], 0, solid=False)
    # stock of rubber: sacks, drums, bales
    for i in range(12):
        model('cement_bag', (-103.0 + .55 * (i % 4), 44.4 + .02 * (i // 4), Z + .15 + .17 * (i // 4)), (0, 0, 90 + 3 * (i % 3)), 1.0, 300, solid=i < 4)
    P = At(-102.2, 44.4, Z)
    pallet(P, dict(plank=M['plank']))
    pallet(At(-103.2, 44.4, Z), dict(plank=M['plank']))
    for i, (x, y, n) in enumerate(((-103.2, 42.6, 'Barrel_01'), (-102.5, 42.5, 'barrel_03'), (-103.1, 41.9, 'Barrel_02'), (-101.8, 42.7, 'Barrel_01'))):
        model(n, (x, y, Z), (0, 0, i * 70), 1.0, 900)
    # things on the walls: extinguishers, power boxes, clock, ladder, broom, boards, first aid
    for x, y, r in ((-92.6, 31.25, 0), (-76.3, 42.8, -90), (-103.75, 40.9, 90)):
        model('korean_fire_extinguisher_01', (x, y, Z + .02), (0, 0, r), 1.0, 2200)
    model('wall_clock', (-90.2, 31.09, Z + 4.1), (0, 0, 180), 1.6, 1800, solid=False)
    model('ladder_sectioned_01', (-95.2, 50.6, Z), (0, 0, 0), 1.0, 5000, pick=0)
    model('plastic_broom', (-85.0, 31.22, Z), (0, 0, 0), 1.0, 2500, solid=False)
    model('dustpan', (-84.6, 31.3, Z), (0, 0, 200), 1.0, 900, solid=False)
    model('metal_trash_can', (-84.0, 31.6, Z), (0, 0, 0), 1.0, 2200, skip=['rust'])
    for x in (-93.4, -84.6):
        model('power_box_01', (x, 31.12, Z + 1.2), (0, 0, 180), 1.3, 1500, solid=False)
    for x in (-93.4, -84.6):
        tube('conduit', [(x, 31.10, Z + 1.85), (x, 31.10, Z + 5.4)], .018, M['galv'], 6, bez=False)
    for i in range(6):          # lockers by the staff door
        A = At(-79.2 + i * .42, 31.35, Z, 180)
        A.box('lock', (.40, .45, 1.8), (0, 0, .92), M['blue'], .006)
        A.box('lock_v', (.22, .01, .10), (0, -.228, 1.55), M['dark'], 0, solid=False)
        A.box('lock_h', (.02, .02, .10), (.13, -.232, .95), M['galv'], .003, solid=False)
    model('WetFloorSign_01', (-93.2, 38.2, Z), (0, 0, 40), 1.0, 228)
    model('metal_tool_chest', (-86.1, 44.8, Z + .72), (0, 0, 14), .8, 3000, solid=False)
    model('old_drill_press', (-82.2, 41.6, Z + .84), (0, 0, -90), 1.0, 3500)
    A = At(-82.2, 41.6, Z)
    A.box('wb', (.8, 1.8, .06), (0, 0, .81), M['plank'], .004, kind='wood', solid=True)
    for u in (-.34, .34):
        for v in (-.82, .82):
            A.box('wb_l', (.07, .07, .78), (u, v, .39), M['green'], 0, solid=False)
    model('bench_vice_01', (-82.3, 42.2, Z + .84), (0, 0, 90), 1.0, 2000)
    probe('hall', (-90.0, 38.0, Z + 1.7), (HALL['x0'], HALL['y0'], Z), (HALL['x1'], HALL['y1'], Z + HALL['h'] + .6))
    probe('hall_w', (-99.5, 40.0, Z + 1.8), (HALL['x0'], HALL['y0'], Z), (HALL['x1'], HALL['y1'], Z + HALL['h'] + .6))
    probe('hall_e', (-81.0, 38.0, Z + 1.8), (HALL['x0'], HALL['y0'], Z), (HALL['x1'], HALL['y1'], Z + HALL['h'] + .6))


def carton(p, s, M, yaw=0, open_=False):
    c = (p[0], p[1], p[2] + s[2] / 2)
    box('ctn', s, c, M['card'], .004, (0, 0, yaw))
    a = math.radians(yaw)
    if open_:
        for k in (-1, 1):
            o = (c[0] - math.sin(a) * k * (s[1] / 2 + .05), c[1] + math.cos(a) * k * (s[1] / 2 + .05), p[2] + s[2] + .03)
            box('ctn_f', (s[0], .12, .004), o, M['card'], 0, (k * 34, 0, yaw), solid=False)
        r = random.Random(3)
        for i in range(12):
            eraser((c[0] + r.uniform(-.35, .35) * s[0], c[1] + r.uniform(-.35, .35) * s[1], p[2] + s[2]), r.uniform(0, 180), M)
    else:
        box('ctn_t', (s[0] + .002, .05, .001), (c[0], c[1], p[2] + s[2] + .001), plain('pl_tape', (.46, .33, .17), .22), 0, (0, 0, yaw), solid=False)
        for k in (-1, 1):
            box('ctn_l', (.12, .001, .07), (c[0] - math.sin(a) * k * (s[1] / 2 + .001), c[1] + math.cos(a) * k * (s[1] / 2 + .001), c[2]), M['sleeve'], 0, (0, 0, yaw), solid=False)


def rack(A, M, k):
    for u in (-.92, .92):
        for v in (-.28, .28):
            A.box('rk', (.05, .05, 2.4), (u, v, 1.2), M['blue'], 0, solid=False)
    for w in (.15, .90, 1.65, 2.35):
        A.box('rk_s', (1.86, .60, .04), (0, 0, w), M['galv'], 0, kind='metal', solid=True)
    r = random.Random(k)
    for w in (.17, .92, 1.67):
        for i in range(4):
            if r.random() < .85:
                carton(A.p(-.68 + i * .455, r.uniform(-.03, .03), w), (.40, .46, r.uniform(.26, .42)), M, A.yaw + r.uniform(-4, 4))


def press(A, M, i):
    """A column press with a plate mould."""
    A.box('ps_b', (1.5, 1.2, .75), (0, 0, .38), M['green'], .03)
    A.box('ps_t', (1.5, 1.2, .60), (0, 0, 2.45), M['green'], .04)
    for u in (-.62, .62):
        for v in (-.45, .45):
            A.cyl('ps_c', .06, 1.45, (u, v, 1.45), M['steel'], seg=18)
    A.box('ps_p', (1.15, .95, .12), (0, 0, 1.55 - .12 * i), M['steel'], .008)
    A.cyl('ps_r', .16, .75, (0, 0, 1.95), M['steel'], seg=24)
    A.box('ps_m', (1.05, .90, .10), (0, 0, .81), M['steel'], .006)
    for r in range(3):
        for c in range(6):
            A.box('ps_e', (.14, .24, .01), (-.42 + c * .168, -.29 + r * .29, .862), M['rub'], .003, solid=False)
    A.box('ps_y', (1.52, .04, .10), (0, -.60, .70), M['yellow'], 0, solid=False)
    for k in range(3):
        A.tube('ps_h', [(.45 - .12 * k, .60, 2.5), (.5 - .12 * k, .82, 2.2), (.5 - .12 * k, .84, .8), (.45 - .12 * k, .62, .5)], .025, M['dark'], 7)
    panel(A, M, -1.10, -.35, 1.30)
    A.box('pn_p', (.10, .10, .90), (-1.10, -.30, .45), M['dark'], 0, solid=False)
    A.cyl('ps_l', .04, .10, (.6, -.45, 2.80), M['redl'] if i else M['greenl'], seg=14)


def cutter(A, M):
    A.box('ct', (1.3, 1.1, .80), (0, 0, .40), M['blue'], .02)
    A.box('ct_h', (1.0, .9, .75), (0, 0, 1.38), M['blue'], .03)
    A.box('ct_g', (.95, .02, .40), (0, -.46, 1.16), M['glass'], 0, solid=False)
    A.box('ct_m', (1.32, .62, .20), (0, 0, .95), M['dark'], 0, solid=False)
    for i in range(12):
        A.box('ct_k', (.004, .55, .14), (-.40 + i * .072, 0, 1.0), M['steel'], 0, solid=False)
    panel(A, M, .05, -.62, 1.62)
    A.cyl('ct_l', .04, .10, (.4, 0, 1.80), M['greenl'], seg=14)


def sleever(A, M):
    A.box('sl', (1.5, .95, .80), (0, 0, .40), M['white'], .02)
    A.box('sl_h', (1.1, .80, .60), (0, .05, 1.32), M['glass'], 0, solid=False)
    for u in (-.55, .55):
        for v in (-.35, .45):
            A.box('sl_p', (.03, .03, .60), (u, v, 1.32), M['galv'], 0, solid=False)
    A.box('sl_t', (1.16, .86, .04), (0, .05, 1.63), M['white'], .004, solid=False)
    A.cyl('sl_r', .26, .10, (-.30, .55, 1.95), M['sleeve'], (90, 0, 0), 32)
    A.cyl('sl_c', .05, .12, (-.30, .55, 1.95), M['card'], (90, 0, 0), 16)
    A.cyl('sl_w', .30, .05, (.25, .10, 1.15), M['steel'], (90, 0, 0), 28)
    for i in range(8):
        a = i * .785
        A.box('sl_g', (.05, .06, .02), (.25 + math.cos(a) * .26, .06, 1.15 + math.sin(a) * .26), M['yellow'], 0, solid=False)
    panel(A, M, .45, -.56, 1.05)
    A.block((0, 0, .85), (1.5, .95, 1.7), 'metal', 'sleever')


# ------------------------------------------------------------------------------------------------ the inspection bench and the pit, from their own scripts
SKIP_BENCH = ('ink',)


def place(fn, age, at, probe_name, drop, lights):
    """Runs one of the older scene scripts and moves what it made to its place in the world."""
    before = set(bpy.data.objects)
    C.AREAS.clear()
    C.POINTS.clear()
    keep = C.world_hdri
    C.world_hdri = lambda *a, **k: None
    fn(age)
    C.world_hdri = keep
    bpy.context.view_layer.update()
    new = [o for o in bpy.data.objects if o not in before]
    off = Vector(at)
    for o in list(new):
        if o.name.split('.')[0] in drop:
            new.remove(o)
            bpy.data.objects.remove(o, do_unlink=True)
    for o in new:
        if o.parent is None:
            o.location = o.location + off
    bpy.context.view_layer.update()
    for o in new:
        if o.type in ('MESH', 'CURVE'):
            o['sector'], o['probe'], o['order'], o['dens'] = 'plant', probe_name, len(bpy.data.objects), 6.0
            for s in o.material_slots:
                if s.material and s.material.name not in REG and s.material.users:
                    fallback(s.material)
        elif o.type == 'LIGHT':
            g = o.lightgroup or 'key'
            k = next((v for n, v in lights.items() if o.name.startswith(n)), None)
            col = tuple(o.data.color)
            o.data.color = (1, 1, 1)
            o['sector'] = 'plant'
            LIGHTS.append(dict(kind='rect' if o.data.type == 'AREA' else 'point', name=o.name, o=o, group=g, col=col, sector='plant', probe=probe_name))
    return new


def fallback(m):
    """A material made by hand in the older scripts: flat colour of its node."""
    b = next((n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'), None) if m.node_tree else None
    c = tuple(b.inputs['Base Color'].default_value[:3]) if b and not b.inputs['Base Color'].is_linked else (.5, .5, .5)
    REG[m.name] = dict(name=m.name, scale=1.0, rot=0.0, tint=list(c), sat=1.0, rm=1.0, ra=b.inputs['Roughness'].default_value if b else .5, nstr=1.0, metal=0.0, emit=[0, 0, 0], es=0.0, group='key', wear={}, cut=False, two=False,
                       glass=None, res=512, coat=0.0, lit=True, alb=None, nor=None, rgh=None, met=None, opa=None, emap=None, scroll=0.0, blink=[0, 0, 0])


def bench(M):
    ROOM[0] = 'bench'
    patch_common()
    import importlib, factory
    for k in ('surf', 'textured', 'plain', 'emissive'):
        setattr(factory, k, getattr(C, k))
    factory.hazard = lambda name, age, sc=28.0, ang=45: mat(name, img=town.hazard_picture(), scale=6.0, ra=.42, res=256, wear=dict(rust=.8, grime=.9, dust=.6, mold=.2, stain=0, seed=3, base=0))
    factory.target_wall = lambda age: target(M)
    old = C.Mat
    place(factory.build, 0.0, BENCH, 'bench', ('floor', 'hall_floor', 'hall_back', 'tick', 'tick_base'), {})
    x, y, z = BENCH
    # the bench stands on the hall floor: colliders of its big parts come from the game itself; round it a mat, a stool, lockers for tools
    block((x + .30, y + .13, z - .44), (2.4, 1.05, .86), 'metal', 0, 'bench')
    block((x + .05, y + .55, z + .24), (.75, .10, .50), 'metal', 0, 'throw_wall')
    box('b_mat', (1.5, .75, .018), (x + .05, y - .82, Z + .009), mat('pl_mat', 'Rubber002', scale=1.6, tint=(.5, .5, .52), metal=0.0), .004, solid=False)
    model('metal_stool_01', (x + .95, y - .78, Z), (0, 0, 20), 1.0, 2200)
    box('b_under', (2.2, .8, .03), (x + .30, y + .15, Z + .22), M['galv'], .003, solid=False)
    for i in range(3):
        carton((x - .35 + i * .55, y + .18, Z + .235), (.42, .40, .28), M, 3 * i)
    panel(At(x - 1.35, y + .55, Z), M, 0, 0, 1.15)
    box('b_pnp', (.10, .10, .80), (x - 1.35, y + .58, Z + .40), M['dark'], 0, solid=False)
    probe('bench', (x, y - .05, z + .25), (x - 1.2, y - .7, z - .02), (x + 1.8, y + .9, z + 2.2))


def target(M):
    """The wall for the throwing test with its red rings."""
    def f(d, im):
        from PIL import Image
        t = Image.open(ph('concrete_wall_007', 'diff')).convert('RGB').resize((1024, 1024))
        im.paste(t, (0, 0))
        r = random.Random(4)
        c = (512, 768)          # 0.6 m per picture; the middle of the rings is (0.05, 0.115) on the wall
        s = 1024 / .60
        for a, b in ((.062, .074), (.030, .042), (0, .012)):
            for k in range(1400):
                g = r.uniform(0, 6.283)
                q = r.uniform(a, b) * s
                x, y = c[0] + math.cos(g) * q, c[1] + math.sin(g) * q
                if r.random() < .82:
                    w = r.uniform(3, 9)
                    d.ellipse((x - w, y - w, x + w, y + w), (118 + r.randint(-14, 14), 34, 26))
        for k in range(160):
            g, q = r.uniform(0, 6.283), abs(r.gauss(0, .10)) * s
            x, y = c[0] + math.cos(g) * q, c[1] + math.sin(g) * q
            w = r.uniform(1, 6)
            d.ellipse((x - w, y - w * .7, x + w, y + w * .7), (66, 62, 58))
    p = picture(OUT + '/target.png', 1024, 1024, f)
    m = mat('throw_wall', img=p, scale=1 / .60, ra=.75, res=1024, wear=dict(mold=.9, stain=1.0, grime=.7, dust=.2, rust=0, seed=1, base=0))
    REG['throw_wall']['shift'] = [.3934, -.1412]        # the unwrapped wall starts somewhere else than the bench: worked out from its corners
    return m


def basement(M):
    ROOM[0] = 'pit'
    patch_common()
    import pit
    for k in ('surf', 'textured', 'plain', 'emissive'):
        setattr(pit, k, getattr(C, k))
    pit.puddle = lambda *a, **k: None
    place(pit.build, 1.0, PIT, 'pit', ('room_back', 'room_floor', 'room_pipe0', 'room_pipe1', 'room_pipe2', 'Barrel_01_root', 'barrel_03_root', 'trashbag_root', 'Barrel_01', 'barrel_03', 'trashbag'), {})
    x, y, z = PIT
    h = CEIL - PF
    # the room: floor, walls, ceiling with the chute coming down
    box('bs_f', (BX1 - BX0, BY1 - BY0, .12), ((BX0 + BX1) / 2, (BY0 + BY1) / 2, PF - .06), M['concf'], 0, kind='floor', solid=True, dens=1.2)
    wall('bs_n', (BX0, BY1), (BX1, BY1), PF, CEIL, .16, M['conc'], M['conc'])          # left side of the direction looks into the room or not: both are drawn
    wall('bs_s', (BX1, BY0), (BX0, BY0), PF, CEIL, .16, M['conc'], M['conc'], [(BX1 - ST[0] - 1.25, BX1 - ST[0] - .10, PF, PF + 2.1)])
    wall('bs_e', (BX1, BY1), (BX1, BY0), PF, CEIL, .16, M['conc'], M['conc'])
    wall('bs_w', (BX0, BY0), (BX0, BY1), PF, CEIL, .16, M['conc'], M['conc'])
    box('bs_c', (BX1 - BX0, BY1 - BY0, .02), ((BX0 + BX1) / 2, (BY0 + BY1) / 2, CEIL - .01), M['conc'], 0, kind='ceiling', solid=True)
    # the basin on a brick plinth, the drop pipe from the bench above
    box('bs_pl', (1.36, .90, .58), (x, y + .22, PF + .29), M['conc'], .01, solid=True)
    cx, cy = BENCH[0] - .232, BENCH[1] + .004
    box('bs_ch', (.17, .17, 1.1), (cx, cy, CEIL - .55), M['iron'], .004)
    V = Vector
    a, b = V((cx, cy, CEIL - 1.05)), V((x, y + .66, z + .30))
    d = (b - a)
    box('bs_ch2', (.17, .17, d.length + .1), tuple((a + b) / 2), M['iron'], .004, (math.degrees(math.atan2(-d.y, -d.z)), 0, 0) if abs(d.y) > 1e-3 else (0, 0, 0), solid=False)
    for zz in (CEIL - .10, CEIL - .55, CEIL - 1.0):
        box('bs_fl', (.21, .21, .03), (cx, cy, zz), M['iron'], .002, solid=False)
    # lamp in a cage, drain pipes, barrels, bags, shelf, wash basin, grate with daylight
    model('industrial_caged_sconce', (x - .9, BY1 - .12, PF + 1.75), (0, 0, 180), 1.0, 5000, solid=False, only='sconce_c')
    bulb('cage', (x - .9, BY1 - .32, PF + 1.85), 14, (1.0, .74, .44), 'key', .05)
    cyl('bs_b', .035, .10, (x + 1.4, y - .4, CEIL - .25), M['bulb'], seg=16, bevel=.02)
    tube('bs_w', [(x + 1.4, y - .4, CEIL - .2), (x + 1.4, y - .4, CEIL)], .006, M['dark'], 5, bez=False)
    bulb('bare', (x + 1.4, y - .4, CEIL - .27), 17, (1.0, .78, .50), 'key', .04)
    for i, (zz, r, m) in enumerate(((2.02, .075, M['iron']), (1.84, .045, M['pipeb']), (1.72, .035, M['piper']))):
        tube('bs_p', [(BX0 + .1, BY1 - .20, PF + zz), (BX1 - .1, BY1 - .20, PF + zz)], r, m, 10, bez=False)
    tube('bs_dr', [(x + .02, y + .24, PF + .55), (x + .02, y + .24, PF + .02), (x + 1.2, y + .24, PF + .05)], .05, M['iron'], 10, bez=False)
    for i, (bx, by, n) in enumerate(((BX1 - .5, BY1 - .55, 'Barrel_01'), (BX1 - 1.15, BY1 - .5, 'barrel_03'), (BX1 - .55, BY1 - 1.25, 'Barrel_01'))):
        model(n, (bx, by, PF), (0, 0, 60 * i), 1.0, 900)
    for i, (bx, by) in enumerate(((BX0 + .5, BY1 - .6), (BX0 + .95, BY1 - .45), (BX0 + .55, BY1 - 1.15))):
        model('trashbag', (bx, by, PF), (0, 0, 70 * i), 1.0, 900)
    model('worn_metal_rack', (BX0 + .42, BY0 + 1.9, PF), (0, 0, 90), 1.0, 2500, boxes=[(0, 0, 0, 1, 1, 1)])
    model('wooden_crate_01', (BX1 - .7, BY0 + .7, PF), (0, 0, 12), 1.0, 900, pick=0)
    model('hand_truck', (BX1 - .35, BY0 + 1.6, PF), (0, 0, 100), 1.0, 1800)
    model('plastic_broom', (BX0 + .18, BY0 + .9, PF), (0, 0, 90), 1.0, 2000, solid=False)
    r = random.Random(5)
    for i in range(70):
        eraser((x + r.uniform(-1.6, 1.8), y + r.uniform(-1.3, -.35) if i % 3 else y + r.uniform(1.0, 1.5), PF), r.uniform(0, 360), M, i % 4 == 0, r.uniform(.5, 1))
    probe('pit', (x, y - .1, z + .35), (BX0, BY0, PF), (BX1, BY1, CEIL))
    # stair well from the hall
    ROOM[0] = 'stairs'
    sx0, sx1, sy0, sy1 = ST
    rise = Z - PF
    n = 14
    top = sx1
    for i in range(n):
        zz = Z - rise * (i + 1) / n
        box('bs_t', (.27, sy1 - sy0, .06), (top - .30 - i * .235, (sy0 + sy1) / 2, zz - .03), M['concf'], 0, kind='floor', solid=True)
        box('bs_r', (.03, sy1 - sy0, rise / n), (top - .30 + .12 - i * .235, (sy0 + sy1) / 2, zz + rise / n / 2 - .02), M['concf'], 0, solid=False)
        box('bs_n', (.03, sy1 - sy0, .004), (top - .30 - .11 - i * .235, (sy0 + sy1) / 2, zz + .002), M['yellow'], 0, solid=False)
    for yy in (sy0 - .05, sy1 + .05):
        box('bs_sw', (sx1 - sx0 + .1, .10, Z - PF), ((sx0 + sx1) / 2, yy, (Z + PF) / 2 - .001), M['conc'], 0) if yy < sy0 else None
    wall('bs_sn', (sx1, sy1 + .05), (sx0, sy1 + .05), PF, Z - .001, .10, M['conc'], M['conc'], [(sx1 - sx0 - 1.25, sx1 - sx0 - .10, PF, PF + 2.1)])
    box('bs_se', (.10, sy1 - sy0, Z - PF), (sx1 + .05, (sy0 + sy1) / 2, (Z + PF) / 2), M['conc'], 0)
    box('bs_sew', (.10, sy1 - sy0, Z - PF), (sx0 - .05, (sy0 + sy1) / 2, (Z + PF) / 2), M['conc'], 0)
    # passage from the foot of the stairs to the basement room
    px0, px1 = sx0 + .10, sx0 + 1.25
    box('ps_f', (px1 - px0 + .3, BY0 - sy0, .12), ((px0 + px1) / 2, (BY0 + sy0) / 2, PF - .06), M['concf'], 0, kind='floor', solid=True)
    box('ps_f2', (sx1 - sx0, sy1 - sy0, .12), ((sx0 + sx1) / 2, (sy0 + sy1) / 2, PF - .062), M['concf'], 0, kind='floor', solid=True)
    for xx in (px0 - .05, px1 + .05):
        box('ps_w', (.10, BY0 - sy1 - .02, 2.2), (xx, (BY0 + sy1) / 2 + .01, PF + 1.1), M['conc'], 0)
    box('ps_c', (px1 - px0 + .2, BY0 - sy1, .10), ((px0 + px1) / 2, (BY0 + sy1) / 2, PF + 2.15), M['conc'], 0, kind='ceiling', solid=True)
    cyl('ps_b', .04, .09, (sx0 + .7, sy1 + .8, PF + 2.03), M['bulb'], seg=14, bevel=.02)
    bulb('passage', (sx0 + .7, sy1 + .8, PF + 1.95), 9, (1.0, .74, .46), 'key', .04, False)
    # railing round the well
    pts = [(sx1 - .05, sy0 - .05), (sx0 - .05, sy0 - .05), (sx0 - .05, sy1 + .05), (sx1 - .05, sy1 + .05)]
    for p, q in zip(pts, pts[1:]):
        for w in (.55, 1.05):
            tube('wl_r', [(*p, Z + w), (*q, Z + w)], .02, M['yellow'], 6, bez=False)
        L = math.hypot(q[0] - p[0], q[1] - p[1])
        for i in range(int(L / 1.1) + 1):
            t = i / max(1, int(L / 1.1))
            tube('wl_p', [(p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, Z), (p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, Z + 1.07)], .02, M['yellow'], 6, bez=False)
        block(((p[0] + q[0]) / 2, (p[1] + q[1]) / 2, Z + .55), (L, .05, 1.1), 'rail', math.degrees(math.atan2(q[1] - p[1], q[0] - p[0])), 'well')
    tube('st_h', [(sx1 - .2, sy1 + .02 - .08, Z + .95), (sx1 - .30 - n * .235, sy1 + .02 - .08, PF + 1.05)], .02, M['yellow'], 6, bez=False)
    probe('stairs', ((sx0 + sx1) / 2, (sy0 + sy1) / 2, Z - .4), (sx0, sy0, PF), (sx1, sy1, Z + 1))


def shutter_door(M):
    """The big roller shutter; it goes up when the works open."""
    g = HALL['gate']
    w = g[1] - g[0]
    m = mat('pl_shut', 'corrugated_iron_02', 'ph', .9, (.95, 1.05, 1.1), 1.0, rot=90)
    o = box('door_plant', (w, .05, g[2]), ((g[0] + g[1]) / 2, HALL['y0'] - .015, Z + g[2] / 2), m, 0, solid=False)
    o2 = box('door_plant', (w, .09, .10), ((g[0] + g[1]) / 2, HALL['y0'] - .015, Z + .05), M['galv'], 0, solid=False)
    for q in (o, o2):
        q['part'] = 'door_plant'
    box('dp_b', (w + .3, .50, .50), ((g[0] + g[1]) / 2, HALL['y0'] + .30, Z + g[2] + .28), M['galv'], .02, solid=False)
    # staff door, always open against the wall
    d = HALL['door']
    box('staff', (.95, .045, 2.06), (d[1] + .03 + .02, HALL['y0'] + .55, Z + 1.04), M['green'], .003, (0, 0, 88))
    box('staff_c', (.05, .20, 2.1), (d[0] - .02, HALL['y0'] - .03, Z + 1.05), M['galv'], 0, solid=False)
    box('staff_c', (.05, .20, 2.1), (d[1] + .02, HALL['y0'] - .03, Z + 1.05), M['galv'], 0, solid=False)


def schedule_picture():
    """A white board: a grid, numbers, coloured magnets."""
    def f(d, im):
        from PIL import ImageFont
        r = random.Random(5)
        d.rectangle((0, 0, 1024, 640), (232, 234, 232))
        for i in range(13):
            d.line((40 + i * 78, 40, 40 + i * 78, 600), (60, 90, 170), 3)
        for j in range(9):
            d.line((40, 40 + j * 70, 976, 40 + j * 70), (60, 90, 170), 3)
        ft = ImageFont.load_default(38)
        for i in range(12):
            for j in range(8):
                if j == 0 or i == 0:
                    d.text((79 + i * 78, 58 + j * 70), str(i if j == 0 else j), (30, 30, 34), font=ft, anchor='mt')
                elif r.random() < .55:
                    d.text((79 + i * 78 + r.randint(-6, 6), 60 + j * 70), str(r.randint(10, 990)), ((30, 30, 34), (170, 30, 26), (24, 60, 150))[r.randrange(3)], font=ft, anchor='mt')
                elif r.random() < .4:
                    d.ellipse((66 + i * 78, 62 + j * 70, 92 + i * 78, 88 + j * 70), ((190, 40, 34), (40, 110, 180), (210, 160, 30), (50, 140, 70))[r.randrange(4)])
        for _ in range(30):
            x, y = r.randint(40, 900), r.randint(60, 580)
            d.line((x, y, x + r.randint(30, 160), y + r.randint(-8, 8)), (214, 218, 218), r.randint(6, 18))
    return picture(OUT + '/schedule.png', 1024, 640, f)


def tray(a, b, z, M, w=.22, n=5, seed=1):
    """A cable tray with cables between two points on a wall or under the roof."""
    r = random.Random(seed)
    a, b = Vector((*a, z)), Vector((*b, z))
    d = b - a
    L = d.length
    yaw = math.degrees(math.atan2(d.y, d.x))
    c = (a + b) / 2
    s = Vector((-d.y, d.x, 0)).normalized()
    box('tr_b', (L, w, .008), tuple(c), own('perforated', tag='_t', size=.12, tint=(2.2, 2.2, 2.3), sat=.1), 0, (0, 0, yaw), solid=False)
    for q in (-1, 1):
        p = c + s * (q * w / 2)
        box('tr_s', (L, .006, .05), (p.x, p.y, p.z + .025), M['galv'], 0, (0, 0, yaw), solid=False)
    for i in range(n):
        o = (i - (n - 1) / 2) * w / (n + 1)
        rr = r.uniform(.008, .016)
        P = [a + d * t + s * (o + r.uniform(-.012, .012)) + Vector((0, 0, .008 + rr)) for t in np.linspace(0, 1, max(3, int(L / 1.6)))]
        tube('tr_c', [tuple(p) for p in P], rr, (M['black'], M['dark'], M['pipeb'], M['piper'], M['green'])[(i + seed) % 5], 6)


def toolwall(A, M):
    """A perforated board with tools on hooks."""
    A.box('tw', (2.0, .03, 1.1), (0, 0, 0), own('perforated', tag='_w', size=.16, tint=(1.7, 1.9, 1.8), sat=.2), .004, solid=False)
    st, wd, rd = M['steel'], own('beech', tag='_h', size=.3), M['piper']
    for i in range(7):                           # spanners by size
        L = .13 + .022 * i
        A.box('sp', (.014 + .001 * i, .006, L), (-.90 + i * .068, -.024, .36 - L / 2), st, .002, solid=False)
        for z in (.36, .36 - L):
            A.cyl('sp_h', .014 + .0014 * i, .008, (-.90 + i * .068, -.024, z), st, (90, 0, 0), 12)
    for i in range(5):                           # screwdrivers
        A.cyl('sd', .012, .09, (-.34 + i * .06, -.03, .33), (rd, M['yellow'], M['blue'], rd, M['green'])[i], seg=10, bevel=.003)
        A.cyl('sd_b', .0032, .11, (-.34 + i * .06, -.03, .235), st, seg=6)
    for i in range(3):                           # hammers
        A.cyl('hm', .012, .27, (.10 + i * .13, -.03, .24), wd, seg=8)
        A.box('hm_h', (.105 - .012 * i, .03, .032), (.10 + i * .13, -.03, .385), M['dark'], .004, solid=False)
    for i in range(2):                           # saws
        A.mesh('saw', [(.52 + i * .20, -.024, .42), (.60 + i * .20, -.024, .42), (.585 + i * .20, -.024, .02), (.535 + i * .20, -.024, .02)], [(0, 3, 2, 1)], plain('pl_saw', (.62, .63, .64), .25, 1.0, two=True))
        A.box('saw_h', (.09, .024, .10), (.56 + i * .20, -.028, .46), wd, .012, solid=False)
    for i in range(4):                           # rolls, cans, gloves on the ledge
        A.cyl('tw_r', .05, .045, (-.80 + i * .16, -.10, -.31), (M['yellow'], M['black'], M['piper'], M['galv'])[i], (0, 0, 0), 18)
    A.box('tw_l', (2.0, .20, .02), (0, -.10, -.345), M['galv'], .002, solid=False)
    for i in range(6):
        A.box('tw_b', (.13, .15, .09), (.02 + i * .16, -.10, -.29), (M['blue'], M['piper'], M['yellow'])[i % 3], .006, solid=False)
    for i in range(3):                           # coils of cable and hose
        for k in range(4):
            a0 = np.linspace(0, 6.283, 19)[:-1]
            A.tube('coil', [(-.70 + i * .42 + (.13 - .008 * k) * math.cos(a), -.03 - .012 * k, -.08 + (.13 - .008 * k) * math.sin(a)) for a in a0], .0065, (M['black'], M['piper'], M['pipeb'])[i], 5, cyclic=True, bez=False)


def fan(p, yaw, M, r=.42):
    """A big fan on the wall."""
    A = At(*p, yaw)
    A.cyl('fn_h', r + .05, .10, (0, -.12, 0), M['galv'], (90, 0, 0), 28)
    A.cyl('fn_i', r, .104, (0, -.12, 0), M['black'], (90, 0, 0), 28)
    for i in range(4):
        A.box('fn_b', (.16, .012, r * .9), (math.sin(i * 1.571 + .4) * r * .5, -.178, math.cos(i * 1.571 + .4) * r * .5), M['green'], .002, (0, math.degrees(i * 1.571 + .4), 0), solid=False)
    A.cyl('fn_c', .07, .06, (0, -.18, 0), M['dark'], (90, 0, 0), 16)
    for i in range(5):
        a0 = np.linspace(0, 6.283, 25)[:-1]
        A.tube('fn_g', [(r * (i + 1) / 5 * math.cos(a), -.215, r * (i + 1) / 5 * math.sin(a)) for a in a0], .004, M['galv'], 4, cyclic=True, bez=False)
    for i in range(6):
        A.tube('fn_g', [(0, -.215, 0), (r * math.cos(i * 1.047), -.215, r * math.sin(i * 1.047))], .004, M['galv'], 4, bez=False)


def crumbs(area, n, z, seed, m):
    """Offcuts and rubber dust as the machines drop them."""
    r = random.Random(seed)
    pile('crumb', [((k := r.uniform(.004, .016), k * r.uniform(.5, 1.6), k * r.uniform(.4, .9)), (r.gauss((area[0] + area[1]) / 2, (area[1] - area[0]) / 4), r.gauss((area[2] + area[3]) / 2, (area[3] - area[2]) / 4), z + .003)) for _ in range(n)], m, nolm=True)


def clutter(M):
    """Forty years of work: patched floor, hoses, boards, cabinets, spare parts, dust; most surfaces from the owner's pictures."""
    ROOM[0] = 'hall'
    H_ = HALL
    x0, x1, y0, y1, h = H_['x0'], H_['x1'], H_['y0'], H_['y1'], H_['h']
    r = random.Random(33)
    P = lambda n, a, b, c, d, z=.0022, **k: quad('fl_p', b - a, d - c, ((a + b) / 2, (c + d) / 2, Z + z), own(n, tag='_i', **k))
    P('concpatch', -96.5, -94.0, 40.6, 42.4)
    P('concgravel', -86.6, -83.8, 39.9, 42.0, .0023)
    P('diamond', -99.0, -96.2, 31.2, 33.4, .0060, size=.5)      # steel plates over ducts in the floor
    P('diamondworn', -102.9, -96.6, 45.6, 46.4, .0060, size=.6)
    P('concblotch', -101.8, -99.0, 40.0, 42.4, .0024)
    P('concpock', -80.6, -77.4, 41.6, 45.6, .0025)
    P('greysmooth', -88.6, -82.6, 46.2, 48.4, .0021)
    for x, y, c, s in ((-101.2, 46.0, OIL, 1.6), (-98.3, 46.1, OIL, 1.3), (-97.6, 35.6, OIL, 1.8), (-89.6, 46.2, OIL, 1.2), (-83.0, 46.2, SPOTS, 1.4), (-90.6, 33.6, TYRE, 3.4), (-90.0, 36.6, TYRE, 3.0), (-95.4, 38.3, TYRE, 3.2), (-84.6, 38.2, TYRE, 3.2), (-78.6, 38.0, TYRE, 2.6),
                       (-92.8, 42.6, CRACK, 2.6), (-87.6, 43.4, CRACK, 2.4), (-94.6, 33.4, WEB, 1.8), (-82.6, 35.4, CRACK, 2.6), (-99.6, 38.9, SPOTS, 1.6), (-91.4, 40.2, SPOTS, 1.2), (-88.6, 40.0, SCUFF, 1.3), (-90.0, 39.9, SCUFF, 1.2), (-80.0, 32.6, SCUFF, 1.4), (-86.4, 33.2, BLOTCH, 2.4), (-102.4, 48.8, BLOTCH, 2.6), (-85.6, 48.8, OIL, 1.0), (-92.4, 48.6, BLOTCH, 2.2)):
        mark(c, s, s, (x, y, Z + .0065), (0, 0, 90 if c == TYRE and abs(y - 38.2) < .5 else 0 if c == TYRE else r.uniform(0, 360)))
    crumbs((-91.0, -88.2, 46.4, 48.0), 340, Z, 1, M['rub'])
    crumbs((-84.0, -82.0, 46.4, 48.0), 200, Z, 2, M['rub'])
    crumbs((-91.2, -88.8, 40.0, 41.4), 160, Z, 3, M['rub'])
    crumbs((-82.4, -79.6, 32.8, 36.4), 180, Z, 4, M['rub'])
    # walls: streaks below windows and along the roof, scuffed dado, cabinets, hatches, boards
    for A, a, b, sd in ((At(0, y0 + .062, Z, 180), -x1, -x0, 1), (At(x1 - .062, 0, Z, -90), -y1, -y0, 2), (At(0, y1 - .062, Z, 0), x0, x1, 3), (At(x0 + .062, 0, Z, 90), y0, y1, 4)):
        for i in range(int((b - a) * .8)):
            u = r.uniform(a + .5, b - .5)
            g = H_['gate']
            if sd == 1 and (g[0] - .4 < -u < g[1] + .4 or H_['door'][0] - .3 < -u < H_['door'][1] + .3):
                continue
            leak(r.uniform(.15, .8), r.uniform(.8, 2.6), A.p(u, -.003, r.choice((h - .1, h - .1, 2.5, 4.2))), A.yaw, r.random() < .35, i)
        p, q = A.p(a, -.002), A.p(b, -.002)
        foot(p[:2], q[:2], .55, Z, False, .003, sd)
    N = At(0, y1 - .065, Z, 0)
    n = lambda nm, u, w, sx, sz: N.quad('wp_' + nm, sx, sz, (u, -.035, w), own(nm, tag='_w'), (90, 0, 0), uv=(0, 0, own_w(nm), own_w(nm)))
    for nm, u, w, sx, sz in (('hatch', -99.8, 1.5, .8, .8), ('louver', -94.2, 3.6, 1.1, 1.1), ('louver', -87.0, 3.6, 1.1, 1.1), ('oldhatch', -92.6, 1.35, 1.3, 1.3), ('bluedoor', -80.4, 1.2, 1.6, 1.6), ('hatch', -84.6, 1.45, .7, .7)):
        N.box('wp_b', (sx + .06, .05, sz + .06), (u, -.005, w), M['galv'], .003, solid=False)
        n(nm, u, w, sx, sz)
        leak(sx, .8, N.p(u, -.004, w - sz / 2), 0, True, int(u))
    for i, (u, w) in enumerate(((-97.0, 4.5), (-90.2, 4.5), (-83.6, 4.5))):
        fan(N.p(u, 0, w), 0, M)
    tray((-103.6, 50.55), (-76.6, 50.55), Z + 3.0, M, .26, 6, 2)
    tray((-103.5, 31.35), (-93.0, 31.35), Z + 4.55, M, .22, 5, 3)
    tray((-87.6, 31.35), (-76.6, 31.35), Z + 4.55, M, .22, 5, 4)
    tray((-76.4, 32.0), (-76.4, 50.0), Z + 4.5, M, .22, 4, 5)
    for x in np.arange(-103, -77, 2.6):
        box('tr_h', (.05, .34, .03), (x, 50.66, Z + 2.98), M['galv'], 0, solid=False)
    for u in (-101.2, -98.3, -89.6, -83.0):          # cables drop from the tray to the machines
        tube('drp', [(u, 50.5, Z + 3.0), (u, 50.35, Z + 2.4), (u + .1, 49.6, Z + 2.2), (u + .1, 48.6, Z + 1.9)], .018, M['black'], 7)
    S = At(0, y0 + .065, Z, 180)                       # front wall seen from inside
    sch = mat('pl_sched', img=schedule_picture(), ra=.25, res=1024)
    S.box('wbf', (1.96, .03, 1.26), (95.6, -.02, 1.75), M['alu'] if 'alu' in M else M['galv'], .004, solid=False)
    S.quad('wb', 1.9, 1.19, (95.6, -.038, 1.75), sch, (90, 0, 0), uv=(0, 0, 1, 1))
    S.box('wb_l', (1.9, .07, .02), (95.6, -.06, 1.13), M['galv'], 0, solid=False)
    S.box('crk', (1.5, .02, 1.0), (84.0, -.02, 1.75), own('cork', tag='_b'), .003, solid=False)
    for i in range(9):
        S.quad('crk_p', .21, .297, (84.0 - .58 + (i % 5) * .29, -.032, 2.02 - (i // 5) * .40), (M['white'], own('oldpaper', tag='_p'), M['white'], own('washi', tag='_p'))[i % 4], (90, 0, r.uniform(-3, 3)))
    for i in range(5):                               # pictogram plates
        town.plate(S, dict(signs_c=mat('tn_signs_c', img=town.sign_pictures(), ra=.35, res=1024), galv=M['galv'], white=M['white']), (4, 6, 1, 2, 7)[i], .42, 97.9 + .55 * i if i < 3 else 81.4 - .55 * i, -.03, 2.35)
    T = At(-88.2 + .9, y1 - .09, Z + 1.75, 0)
    toolwall(At(-82.2, 41.6 + 0.98, Z + 1.55, 180) if False else At(-86.6, y1 - .09, Z + 1.75, 0), M)
    box('tw_t', (2.4, .62, .05), (-86.6, y1 - .42, Z + .86), own('boards2', tag='_t'), .006, kind='wood', solid=True)
    for u in (-1.1, 1.1):
        box('tw_f', (.06, .56, .84), (-86.6 + u, y1 - .42, Z + .42), M['green'], .004, solid=False)
    for i in range(5):                               # jars, tins and parts on that bench
        lathe('tin', [(0, 0), (.04, 0), (.04, .11), (.036, .11), (.036, .01), (0, .01)], (-87.5 + i * .12, y1 - .30, Z + .885), (own('brass', tag='_t'), own('patina', tag='_t'), M['galv'], own('rustbrown', tag='_t'), M['blue'])[i], 18, 50)
    # first aid, exit light, hose box, mirror, emergency lamps
    F_ = At(-85.35, y0 + .07, Z, 180)
    S.box('ex', (.72, .10, .32), (86.2, -.05, 2.52), glow('pl_exit', (.05, .75, .30), 1.6, 'prac'), .01, solid=False)
    for x_ in (-103.86, -76.14):
        A = At(x_, 36.4, Z, 90 if x_ < -90 else -90)
        A.box('hb', (.72, .22, .92), (0, -.11, 1.1), M['piper'], .01, solid=False)
        A.box('hb_d', (.62, .012, .80), (0, -.226, 1.1), plain('pl_red2', (.40, .035, .03), .35), .008, solid=False)
        A.cyl('hb_g', .13, .008, (0, -.234, 1.22), M['screen'] if 'screen' in M else M['black'], (90, 0, 0), 22)
    A = At(-76.12, 41.0, Z, -90)
    A.box('fa', (.42, .16, .42), (0, -.08, 1.6), M['white'], .012, solid=False)
    for a, b in ((.20, .065), (.065, .20)):
        A.box('fa_x', (a, .006, b), (0, -.163, 1.6), plain('pl_grn', (.03, .42, .14), .4), .002, solid=False)
    # hoses and leads on the floor, buckets, brushes, crates, jack, bins with offcuts
    for i, (a, b, m) in enumerate((((-96.4, 45.9), (-93.2, 43.6), M['piper']), ((-85.4, 45.7), (-84.4, 43.0), M['pipeb']), ((-99.6, 36.8), (-96.4, 39.6), M['black']), ((-88.6, 42.6), (-86.0, 41.0), M['black']))):
        n_ = 9
        pts = [(a[0] + (b[0] - a[0]) * t + .25 * math.sin(t * 9 + i), a[1] + (b[1] - a[1]) * t + .25 * math.cos(t * 7 + i * 2), Z + .013) for t in np.linspace(0, 1, n_)]
        tube('hose', pts, .011, m, 7)
    for i, (x, y, c) in enumerate(((-93.6, 46.0, (.05, .16, .42)), (-84.9, 45.9, (.55, .10, .06)), (-79.0, 41.4, (.62, .60, .55)), (-94.2, 34.6, (.05, .16, .42)))):
        lathe('pail', [(0, .004), (.11, .0), (.145, .28), (.152, .285), (.138, .28), (.105, .012), (0, .012)], (x, y, Z), plain('pl_pail%d' % i, c, .4), 24, 50, True)
        tube('pail_h', [(x - .146, y, Z + .27), (x - .09, y + .10, Z + .16), (x + .09, y + .10, Z + .16), (x + .146, y, Z + .27)], .004, M['galv'], 5)
    lathe('rag', [(0, .28), (.10, .30), (.12, .26), (0, .24)], (-93.6, 46.0, Z), own('burlap', tag='_r', size=.3), 9, 80)
    for i in range(8):                               # blue crates with finished goods and rejects
        x, y = -87.4 + (i % 2) * .62, 43.75 + (i // 4) * .46
        z = Z + (i % 4 // 2) * .24
        c = plain('pl_crate%d' % (i % 2), ((.06, .20, .46), (.50, .12, .05))[i % 2], .45)
        A = At(x, y, z, r.uniform(-3, 3))
        A.box('crt', (.56, .38, .012), (0, 0, .008), c, 0, solid=False)
        for s in (-1, 1):
            A.box('crt', (.56, .012, .22), (0, s * .184, .115), c, .003, solid=False)
            A.box('crt', (.012, .38, .22), (s * .274, 0, .115), c, .003, solid=False)
        A.block((0, 0, .115), (.56, .38, .23), 'wood', 'crate')
        if i % 4 > 1:
            for k in range(46):
                q = A.p(r.uniform(-.23, .23), r.uniform(-.15, .15), .11 + r.uniform(0, .07))
                eraser(q, r.uniform(0, 180), M, k % 3 > 0)
    for i in range(3):                               # spare rollers, a coil of belt, tins of paint
        cyl('spare', .07, 1.5, (-103.2 + i * .17, 47.9, Z + .75), M['steel'], (6, 0, 0), 18)
    for k in range(7):
        a0 = np.linspace(0, 6.283, 29)[:-1]
        tube('coilb', [(-94.9 + (.42 - .03 * k) * math.cos(a), 47.6 + (.42 - .03 * k) * math.sin(a), Z + .10) for a in a0], .014, M['belt'], 4, cyclic=True, bez=False)
    for i in range(6):
        q = (-104 + .42 + (i % 3) * .26, 39.9 + (i // 3) * .27, Z)
        lathe('paint', [(0, 0), (.11, 0), (.11, .24), (.115, .245), (.115, .26), (.09, .262), (0, .258)], q, (M['galv'], own('galvanised', tag='_p', size=.4), own('peelyellow', tag='_p', size=.5))[i % 3], 20, 50, True)
        leak(.09, .16, (q[0], q[1] - .1115, Z + .22), 0, i % 2 == 0, i)
    # panels of the machines: warning stripes, plates, guards of expanded metal
    hz = own('hazard', tag='_m', size=.35)
    for x in (-101.2, -98.3):
        box('hz', (1.7, .012, .12), (x, 46.62, Z + .30), hz, 0, solid=False)
    box('hz', (1.9, .012, .10), (-89.6, 46.62, Z + .25), hz, 0, solid=False)
    ex = mat('tn_mesh', 'Fence007A', scale=1.6, tint=(.8, .82, .84), cut=True, two=True, lit=False, metal=.8)
    for a, b in (((-102.6, 46.2), (-99.9, 46.2)),):
        L = b[0] - a[0]
        for i in range(3):
            cyl('gd_p', .025, 1.3, (a[0] + i * L / 2, a[1], Z + .65), M['yellow'], seg=10, bevel=0)
        for z in (.12, .70, 1.28):
            box('gd_r', (L, .03, .03), ((a[0] + b[0]) / 2, a[1], Z + z), M['yellow'], 0, solid=False)
        quad('gd_m', L, 1.14, ((a[0] + b[0]) / 2, a[1], Z + .70), ex, (90, 0, 0))
        block(((a[0] + b[0]) / 2, a[1], Z + .65), (L, .05, 1.3), 'rail', 0, 'guard')


def own_w(n):
    return OWN[n][1]


def rot_room(M):
    """The basement: burst plaster, bare reinforcement, mould, puddles, rusted hatches."""
    ROOM[0] = 'pit'
    r = random.Random(3)
    W = At(0, BY1 - .083, PF, 0)
    w3 = lambda A, nm, u, w, sx, sz, d=.004: A.quad('bw_' + nm, sx, sz, (u, -d, w), own(nm, tag='_b'), (90, 0, 0))
    h = CEIL - PF
    w3(W, 'mouldconc', (BX0 + BX1) / 2, h / 2, BX1 - BX0, h, .002)
    w3(W, 'rebar', BX0 + 1.6, 1.35, 1.5, 1.5, .006)
    w3(W, 'peelgreen', BX1 - 2.6, 1.0, 2.6, 1.9, .005)
    E = At(BX1 - .083, 0, PF, -90)
    w3(E, 'mossgrey', -(BY0 + BY1) / 2, h / 2, BY1 - BY0, h, .002)
    w3(E, 'posters', -(BY0 + 1.5), 1.4, 1.5, 1.5, .006)
    O = At(BX0 + .083, 0, PF, 90)
    w3(O, 'mossconc2', (BY0 + BY1) / 2, h / 2, BY1 - BY0, h, .002)
    for A, nm, u, w, s in ((E, 'hatch', -(BY1 - 1.0), 1.3, .7), (O, 'louver', BY1 - 1.2, 1.7, .7)):
        A.box('bh', (s + .06, .05, s + .06), (u, -.02, w), own('rustbrown', tag='_f'), .003, solid=False)
        A.quad('bh_p', s, s, (u, -.047, w), own(nm, tag='_w'), (90, 0, 0), uv=(0, 0, own_w(nm), own_w(nm)))
        leak(s, .9, A.p(u, -.008, w - s / 2), A.yaw, True, 2)
    for A, a, b in ((W, BX0, BX1), (E, -BY1, -BY0), (O, BY0, BY1)):
        for i in range(9):
            leak(r.uniform(.15, .8), r.uniform(.7, 2.1), A.p(r.uniform(a + .3, b - .3), -.0075, h - .03), A.yaw, i % 2 == 0, i)
        p, q = A.p(a, -.007), A.p(b, -.007)
        foot(p[:2], q[:2], .5, PF, True, .002, 5)
    wet = plain('pl_wet', (.012, .013, .012), .03)
    for i in range(7):                               # standing water
        x, y, s = r.uniform(BX0 + .6, BX1 - .6), r.uniform(BY0 + .4, BY1 - .5), r.uniform(.25, .65)
        n = 22
        V = [(x + s * (1 + .28 * math.sin(3 * a + i) + .16 * math.sin(5 * a + i * 2)) * math.cos(a), y + .7 * s * (1 + .25 * math.sin(2 * a + i)) * math.sin(a), PF + .0016) for a in np.linspace(0, 6.283, n + 1)[:-1]]
        mesh('puddle', V, [tuple(range(n))], wet)
        mark(BLOTCH, s * 3, s * 2.4, (x, y, PF + .0012), (0, 0, r.uniform(0, 360)))
    for x, y, c, s in ((-91.0, 39.2, CRACK, 2.2), (-93.4, 40.2, WEB, 1.6), (-88.0, 40.6, CRACK, 2.0), (-90.4, 38.8, SPOTS, 1.4), (-87.4, 39.0, OIL, 1.2)):
        mark(c, s, s, (x, y, PF + .0014), (0, 0, r.uniform(0, 360)))
    tray((BX0 + .1, BY0 + .28), (BX1 - .1, BY0 + .28), CEIL - .35, M, .18, 4, 9)
    for i in range(5):                               # planks, sacks, broken tiles in the corners
        box('plk', (.16, 1.9, .03), (BX1 - .25 - .02 * i, BY0 + 2.3, PF + .92), own('plankdark', tag='_b'), .003, (62 + i, 0, 90 + 3 * i), solid=False) if False else box('plk', (1.7, .15, .03), (BX0 + 1.4, BY1 - .22 - .035 * i, PF + .03 + .031 * i), own(('plankdark', 'rotwood', 'wetplank')[i % 3], tag='_b'), .003, (0, 0, 2 * i - 4), solid=False)
    for i in range(3):
        soft('sackb', (.55, .36, .16), (BX0 + .7 + .12 * i, BY0 + .45 + .2 * (i % 2), PF + .08 + .13 * i), own('sack', tag='_b'), .06, .02, (0, 0, 20 * i), 3, i == 0, 'soft', .014, 90 + i)
    for i in range(26):
        s = r.uniform(.02, .09)
        box('rub', (s, s * r.uniform(.5, 1), s * .5), (r.choice((BX0 + r.uniform(.15, .6), BX1 - r.uniform(.15, .6))), r.uniform(BY0 + .2, BY1 - .2), PF + s * .22), own(('crumble', 'brickburnt', 'tilecrack')[i % 3], tag='_r', size=.4), .002, (r.uniform(-15, 15), r.uniform(-15, 15), r.uniform(0, 360)), solid=False)


def build(part=None):
    SECTOR[0] = 'plant'
    ROOM[0] = 'hall'
    M = mats()
    M['skylight'] = mat('pl_skylight', None, tint=(.75, .80, .80), ra=.3, emit=(1, 1, 1), es=1.1, group='env')
    for n, f in dict(shell=shell, tubes=tubes, works=works, bench=bench, basement=basement, door=shutter_door, clutter=clutter, rot=rot_room).items():
        if part is None or n in part:
            f(M)
    return M


if __name__ == '__main__':
    C.reset(int(sys.argv[2]) if len(sys.argv) > 2 else 12, 960, 540)
    x, y, z = BENCH
    views = dict(gate=((-90.2, 31.6, Z + 1.7), -4, 0), west=((-92, 38.4, Z + 1.7), -3, 60), east=((-88.5, 38.4, Z + 1.7), -3, -62), bench=((x - .05, y - .95, Z + 1.55), -34, 0), bench2=((x + 1.7, y - 1.1, Z + 1.6), -24, 50), back=((-90, 45.4, Z + 1.7), -5, -50), back2=((-90, 45.4, Z + 1.7), -5, 62),
                 up=((-98, 40, Z + 1.6), 24, -60), well=((-89.0, 35.0, Z + 1.7), -24, 82), pit=((PIT[0], PIT[1] - .75, PF + 1.45), -30, 0), room=((BX0 + .8, BY0 + .5, PF + 1.6), -14, -42), passage=((ST[0] + .7, 36.0, PF + 1.6), -8, 0))
    build(set(sys.argv[3].split(',')) if len(sys.argv) > 3 else None)
    n = sum(len(o.data.polygons) for o in bpy.data.objects if o.type == 'MESH')
    print('POLYS', n, 'OBJECTS', len(bpy.data.objects), 'MATS', len(REG), 'SOLID', len(SOLID), 'LIGHTS', len(LIGHTS))
    C.world_hdri(f'{SRC}/hdri/kloofendal_43d_clear_puresky_2k.hdr', .5, 60)
    for v in sys.argv[1].split(','):
        p, pitch, yaw = views[v]
        C.camera('cam', p, pitch, yaw, 80)
        C.render_png(f'{OUT}/prev_p_{v}.png', 800, 450, exposure=0.2)
