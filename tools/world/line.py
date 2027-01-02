"""The works, built anew as one line in which everything is joined to something (A-74, A-75): powder and softener -> mixer -> extruder -> hot tunnel ->
water -> haul-off -> cutter -> (from here on they have a will, and no belt is open any more) -> sleeves -> the cover beside the inspector's table -> his
table -> scanner -> boxing machine -> sealed cartons -> the dock. Coordinates as in the builders: x east, y north, z up, metres; the floor is Z."""
import math, numpy as np
from shape import Work, rot, unit, bend
Z = -3.695
def machine_feet(s, xs, ys, top, mat='pl_green', w=.07):
    for x in xs:
        for y in ys:
            s.box((x, y, top / 2 + .01), (w, w, top - .02), mat, .004); s.box((x, y, .008), (w + .07, w + .07, .016), 'pl_dark', .003)
            for a in (-1, 1): s.drum((x + a * (w / 2 + .018), y, .016), (x + a * (w / 2 + .018), y, .03), .008, 'pl_steel', 6, .001)
def buttons(s, c, w=.42, h=.56, yaw=0, lamp='pl_bulb', deep=.16, screen=True):
    """the box from which a machine is run; its face looks to -y"""
    R = rot(yaw); q = lambda x, y, z: np.array(c) + R @ np.array([x, y, z])
    s.box(c, (w, deep, h), 'ln_grey', .012, yaw); s.box(q(0, -deep / 2 - .002, 0), (w - .05, .006, h - .05), 'pl_white', .002, yaw)
    if screen: s.box(q(0, -deep / 2 - .007, h * .22), (w * .62, .008, h * .30), 'pl_black', .003, yaw); s.box(q(0, -deep / 2 - .012, h * .22), (w * .54, .002, h * .22), 'ln_screen', 0, yaw)
    for i in range(4): p = q((i - 1.5) * w * .19, -deep / 2 - .006, -h * .08); s.drum(p, p + R @ np.array([0, -.016, 0]), .014, ('ln_go', 'pl_piper', 'pl_black', lamp)[i], 14, .003)
    p = q(w * .25, -deep / 2 - .004, -h * .30); s.drum(p, p + R @ np.array([0, -.012, 0]), .036, 'pl_yellow', 18, .003); s.drum(p + R @ np.array([0, -.012, 0]), p + R @ np.array([0, -.045, 0]), .024, 'pl_piper', 18, .008)
    for i in range(2): p = q(-w * .25 + i * .075, -deep / 2 - .004, -h * .30); s.drum(p, p + R @ np.array([0, -.014, 0]), .018, 'pl_steel', 14, .002); s.box(p + R @ np.array([0, -.02, 0]), (.008, .014, .032), 'pl_black', .002, yaw)
def motor(s, c, L=.42, r=.13, axis='x', mat='pl_blue'):
    """an electric motor with cooling ribs, a cowl and a box for its cable; lies along x or y, or stands (z)"""
    d = np.eye(3)['xyz'.index(axis)]; c = np.array(c, float); a, b = c - d * L / 2, c + d * L / 2; s.drum(a + d * L * .2, b, r * .9, mat, 20, .006); s.drum(a, a + d * L * .22, r, 'pl_dark', 20, .01); s.drum(b, b + d * .09, r * .2, 'pl_steel', 12)
    up = np.array([0, 0, 1.0]) if axis != 'z' else np.array([0, -1.0, 0]); side = np.cross(up, d)
    for k in range(12):
        t = k * math.pi / 6; n = math.cos(t) * up + math.sin(t) * side; u = np.cross(d, n); M = np.stack([d, u, n], 1); _plate(s, c + d * L * .1 + n * r * .95, (L * .7, .006, r * .2), M, mat)
    _plate(s, c + d * L * .05 + up * (r * 1.12), (.12, .09, .07), np.stack([d, np.cross(up, d), up], 1), mat); return c + d * L * .05 + up * (r * 1.12 + .035)
def _plate(s, c, h, M, mat, bevel=.002):
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array(c, float) + T, R @ M; s.box((0, 0, 0), h, mat, bevel); s.T, s.R = T, R
def belt(s, pts, w=.30, top=.93, hood=True, legs=1.3, drive=True, ends=(True, True), name='pl_belt2', box_=True):
    """A belt between two points at the height `top`; hood: closed above and at the sides, so that nobody gets out and nobody sees in."""
    a, b = (np.array([*p[:2], 0.0]) for p in pts); L = np.linalg.norm(b - a); yaw = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])); T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ a + T, R @ rot(yaw); W = w / 2
    s.sheet([(0, -W, top), (L, -W, top), (L, W, top), (0, W, top)], name, uv=[(0, 0), (-L, 0), (-L, w), (0, w)]); s.box((L / 2, 0, top - .012), (L - .05, w, .016), 'pl_steel', .002); s.sheet([(0, W, top - .11), (L, W, top - .11), (L, -W, top - .11), (0, -W, top - .11)], name, uv=[(0, 0), (L, 0), (L, w), (0, w)])
    for x in (0, L): s.drum((x, -W - .012, top - .055), (x, W + .012, top - .055), .055, 'pl_dark', 18, .003)
    for y in (-1, 1):
        s.box((L / 2, y * (W + .028), top - .055), (L + .06, .03, .15), 'pl_green', .006); s.box((L / 2, y * (W + .018), top + .03), (L + .02, .012, .05), 'pl_steel', .002)
        for x in np.arange(.15, L, .30): s.drum((x, y * (W + .043), top - .055), (x, y * (W + .050), top - .055), .012, 'pl_steel', 8, .001)
    n = max(2, int(round(L / legs)) + 1); xs = np.linspace(.18, L - .18, n) if L > .8 else [L / 2]
    for x in xs:
        for y in (-1, 1): s.box((x, y * (W + .028), (top - .13) / 2 + .01), (.05, .05, top - .15), 'pl_green', .004); s.box((x, y * (W + .028), .008), (.11, .11, .016), 'pl_dark', .003)
        s.box((x, 0, .30), (.035, w + .03, .035), 'pl_green', .003)
    if hood:                                                # bent steel, an eye to look through is not wanted: a grating for the air
        pr = [(-W - .03, .0), (-W - .03, .13), (-W * .62, .215), (W * .62, .215), (W + .03, .13), (W + .03, .0)]; k = max(1, int(round(L / 1.1)))
        for i in range(k):
            x0, x1 = L * i / k + .003, L * (i + 1) / k - .003; G = np.array([[(x, y, top + .012 + z) for y, z in pr[::-1]] for x in (x0, x1)]); s.body += 1
            for j in range(5): s.grid(G[:, j:j + 2][:, ::-1], 'ln_hood', L / k, flat=True, flip=False); s.grid(G[:, j:j + 2][:, ::-1], 'ln_hood', L / k, flat=True, flip=True, lit=False)
            for x in (x0 + .012, x1 - .012): _rib(s, x, pr, top + .012)
            m = (x0 + x1) / 2
            for q in range(5): s.box((m - .10 + q * .05, 0, top + .2285), (.02, W, .003), 'pl_black', 0, lit=False)
            for y in (-1, 1): s.box((m, y * (W + .034), top + .05), (.10, .008, .03), 'pl_steel', .002)
    if drive: s.box((L - .22, -(W + .11), top - .10), (.20, .13, .18), 'pl_dark', .01); q = motor(s, (L - .55, -(W + .11), top - .10), .30, .075); drive = R.T @ (s.R @ np.array(q) + s.T - T)
    s.block((L / 2, 0, (top + (.24 if hood else .05)) / 2), (L + .05, w + .12, top + (.24 if hood else .05)), 5); s.T, s.R = T, R; return drive
def _rib(s, x, pr, z):
    for (a, b), (c, d) in zip(pr, pr[1:]): m = np.array([x, (a + c) / 2, z + (b + d) / 2]); l = math.hypot(c - a, d - b); s.box(m, (.022, l + .004, .006), 'pl_steel', .001, roll=math.degrees(math.atan2(d - b, c - a)), lit=False)
def corner(s, p, yaw=0, w=.50, top=.93):
    """where two closed belts meet"""
    s.box((*p, top + .02), (w, w, .46), 'pl_green', .015, yaw, solid=True); s.box((*p, top + .262), (w - .10, w - .10, .024), 'pl_steel', .006, yaw); R = rot(yaw)
    for a in (-1, 1):
        for b in (-1, 1): q = np.array([*p, 0]) + R @ np.array([a * (w / 2 - .045), b * (w / 2 - .045), 0]); s.box((q[0], q[1], (top - .2) / 2 + .01), (.05, .05, top - .22), 'pl_green', .004, yaw); s.box((q[0], q[1], .008), (.11, .11, .016), 'pl_dark', .003, yaw)
    q = np.array([*p, top + .28]); s.drum(q, q + [0, 0, .05], .012, 'pl_steel', 10)
def sack(s, c, yaw=0, L=.62, W=.40, H=.13):
    """a full sack of powder, lying"""
    u, v = np.meshgrid(np.linspace(-1, 1, 15), np.linspace(-1, 1, 11)); e = np.clip((1 - np.abs(u) ** 5), 0, 1) ** .5 * np.clip((1 - np.abs(v) ** 4), 0, 1) ** .5; r = np.random.RandomState(int(abs(c[0] * 971 + c[1] * 613 + c[2] * 317)) % 99991); k = r.uniform(-1, 1, 6); wob = .012 * np.sin(u * 5 + k[0] * 3) * np.sin(v * 4 + k[1] * 3) + .008 * np.sin(u * 9 + k[2] * 3 + v * 3); R = rot(yaw); s.body += 1
    for sg in (1, -1): G = np.stack([u * L / 2, v * W / 2, np.where(sg > 0, H * (.18 + .82 * e) + wob * e, H * (.18 - .18 * e))], -1) @ R.T + np.array(c, float); s.grid(G, 'ln_sack', L, flip=sg < 0, uv=np.stack([(u + 1) * L / 2, (v + 1) * W / 2], 2), lit=sg > 0)
    for a in (-1, 1): s.box(np.array(c) + R @ np.array([a * (L / 2 - .012), 0, H * .18]), (.03, W * .96, .012), 'ln_sack', .003, yaw)
def pallet(s, c, yaw=0):
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array(c, float) + T, R @ rot(yaw)
    for y in (-.37, 0, .37):
        for x in (-.52, 0, .52): s.box((x, y, .072), (.14, .09, .078), 'pl_plank', .003)
        s.box((0, y, .0165), (1.2, .09, .022), 'pl_plank', .002); s.box((0, y, .122), (1.2, .09, .022), 'pl_plank', .002) if False else None
    for x in np.linspace(-.55, .55, 8): s.box((x, 0, .122), (.10, .84, .022), 'pl_plank', .002, turn=True)
    s.block((0, 0, .067), (1.2, .84, .134), 3); s.T, s.R = T, R; return .134
def carton(s, c, h=(.38, .28, .26), yaw=0):
    """closed and taped; c: middle of its underside"""
    c = np.array(c, float); R = rot(yaw); s.box(c + [0, 0, h[2] / 2], h, 'pl_card', .003, yaw, solid=3); s.box(c + [0, 0, h[2] + .0006], (h[0] + .001, .05, .0012), 'pl_tape', 0, yaw)
    for a in (-1, 1): s.box(c + R @ np.array([a * (h[0] / 2 + .0006), 0, h[2] - .04]), (.0012, .05, .08), 'pl_tape', 0, yaw)
    s.box(c + R @ np.array([h[0] * .2, -h[1] / 2 - .0006, h[2] * .45]), (.11, .0012, .075), 'pl_white', 0, yaw)
def silo(s, x, y, r, h, leg=1.0):
    """a tall tin on four legs, ladder, filter on the roof; gives back where things are joined on"""
    s.turn((x, y, 0), [(.09, leg - .22), (.11, leg - .2), (r * .96, leg + .62), (r, leg + .70), (r, h - .25), (r * .97, h - .2), (.28, h), (0, h)], 'ln_tin', 40, size=h)
    for z in (leg + .70, leg + 1.55, leg + 2.4, h - .26): s.turn((x, y, 0), [(r, z - .02), (r + .025, z - .018), (r + .025, z + .018), (r, z + .02)], 'pl_steel', 40, size=.6, lit=False)
    for a in range(4):
        t = math.pi / 4 + a * math.pi / 2; q = (x + math.cos(t) * r * .9, y + math.sin(t) * r * .9); s.box((*q, (leg + .9) / 2), (.11, .11, leg + .9), 'pl_green', .004, math.degrees(t)); s.box((*q, .01), (.24, .24, .02), 'pl_dark', .004, math.degrees(t))
    for a in range(4):
        t, u = math.pi / 4 + a * math.pi / 2, math.pi / 4 + (a + 1) * math.pi / 2; s.tube([(x + math.cos(t) * r * .9, y + math.sin(t) * r * .9, .35), (x + math.cos(u) * r * .9, y + math.sin(u) * r * .9, leg + .35)], .016, 'pl_green', 8, .6)
    s.block((x, y, h / 2), (1.5 * r, 1.5 * r, h), 5); s.block((x, y, h / 2), (1.5 * r, 1.5 * r, h), 5, rot(45)); s.drum((x, y, leg - .36), (x, y, leg - .21), .13, 'pl_blue', 20); s.drum((x, y, leg - .22), (x, y, leg - .2), .16, 'pl_steel', 20)
    s.drum((x + .25, y, h - .06), (x + .25, y, h + .42), .17, 'ln_grey', 20, .02); s.drum((x + .25, y, h + .42), (x + .25, y, h + .46), .20, 'pl_steel', 20, .01); s.box((x - .25, y, h - .01), (.34, .34, .10), 'pl_steel', .01); return (x, y, leg - .36), (x - .25, y, h + .04)
def screw(s, a, b, r=.085):
    """a pipe with a worm in it that carries powder from a (under a silo) up to b"""
    a, b = np.array(a, float), np.array(b, float); d = unit(b - a); s.drum(a - d * .22, b + d * .10, r, 'pl_steel', 18, .004, size=3); u = d.copy(); M = motor_at(s, b + d * .10, d)
    for t in np.linspace(.15, .85, 4): p = a + (b - a) * t; s.drum(p - d * .012, p + d * .012, r + .022, 'pl_galv', 18, .002, .2)
    return M
def motor_at(s, p, d, L=.34, r=.095):
    """a motor whose axle runs on along d"""
    T, R = s.T.copy(), s.R.copy(); d = unit(d); y = unit(np.cross([0, 0, 1.0], d)); M = np.stack([d, y, np.cross(d, y)], 1); s.T, s.R = R @ np.array(p, float) + T, R @ M; s.drum((0, 0, 0), (.03, 0, 0), r * 1.15, 'pl_steel', 18); q = motor(s, (.03 + L / 2, 0, 0), L, r); q = s.R @ q + s.T; s.T, s.R = T, R; return R.T @ (q - T)
def cable(s, a, b, tray=(None, 50.52, 2.99), y=None, r=.016, mat='pl_galv', via=()):
    """from the tray along the wall out to above the machine and down into it, in a tin pipe"""
    a, b = np.array(a, float), np.array(b, float); pts = [a, *[np.array(v, float) for v in via], b]; X = bend(pts, .07, 6); s.tube(X, r, mat, 8, caps=False); s.drum(b - unit(b - pts[-2]) * .001, b + unit(pts[-2] - b) * .03, r * 1.7, 'pl_dark', 12, .002)
    for p, q in zip(pts, pts[1:]):
        L = np.linalg.norm(q - p)
        for t in np.arange(1.0, L - .3, 1.4): m = p + (q - p) * t / L; s.drum(m - unit(q - p) * .01, m + unit(q - p) * .01, r * 1.35, 'pl_dark', 10, .001)
def build(s):
    """everything between the walls; s: a Work whose z is measured from the floor of the hall"""
    s.put((0, 0, Z)); g = s.tint; PORT = []
    g('ln_grey', 'pl_white', (.36, .38, .38)); g('ln_tin', 'pl_white', (.60, .62, .62), _16=.32); g('ln_hood', 'pl_white', (.55, .60, .57), _16=.35); g('ln_sack', 'pl_card', (1.30, 1.24, 1.10)); g('ln_go', 'pl_white', (.03, .40, .12)); g('ln_rub', 'pl_rubber', (.90, .89, .86)); g('pl_belt2', 'pl_belt', None, _27=.25)
    g('ln_screen', 'pl_greenl', (0, 0, 0)); g('ln_hot', 'pl_white', (.66, .30, .10), _16=.4); g('ln_water', 'pl_black', (.05, .09, .10), _16=.03); g('ln_wool', 'pl_steel', (.80, .81, .80), _16=.28)
    # 1 ---- powder: sacks are tipped in, blown up into the silos
    A, B = silo(s, -102.25, 49.35, .80, 4.55), silo(s, -102.25, 47.25, .80, 4.55)
    TX, TY = -102.45, 44.3; s.box((TX, TY, .46), (1.1, 1.0, .80), 'ln_tin', .02, solid=True); s.box((TX, TY, .88), (1.14, 1.04, .05), 'pl_steel', .006)
    for i in range(9): s.box((TX - .44 + i * .11, TY, .915), (.02, .92, .03), 'pl_dark', .003)
    s.box((TX, TY + .44, 1.42), (1.1, .10, 1.0), 'ln_tin', .012, solid=True); s.box((TX, TY + .16, 1.94), (1.1, .66, .06), 'ln_tin', .012, solid=True)
    for a in (-1, 1): s.box((TX + a * .53, TY + .16, 1.42), (.04, .66, 1.0), 'ln_tin', .008, solid=True)
    machine_feet(s, (TX - .48, TX + .48), (TY - .43, TY + .43), .10); s.box((-103.0, 45.75, .28), (.62, .5, .36), 'pl_blue', .02, solid=True); s.box((-103.0, 45.75, .06), (.74, .6, .12), 'pl_dark', .01); m = motor(s, (-103.0, 45.45, .62), .36, .11, 'x'); PORT.append(m)
    s.pipe([(-103.0, 45.5, .30), (-103.0, 45.0, .30), (TX - .25, 45.0, .30), (TX - .25, TY + .5, .30)], .05, 'pl_galv')       # air from the blower into the foot of the tipping box
    top = 4.95; s.pipe([(TX + .30, TY + .5, .50), (TX + .30, TY + .78, .50), (TX + .30, TY + .78, top), (-102.5, TY + .78, top), (-102.5, 47.25, top), (-102.5, 47.25, B[1][2])], .055, 'pl_galv', .18); s.pipe([(-102.5, 47.2, top), (-102.5, 49.35, top), (-102.5, 49.35, A[1][2])], .055, 'pl_galv', .18, ends=(0, 1)); s.box((-102.5, 47.25, top), (.24, .20, .20), 'pl_blue', .01); PORT.append((-102.5, 47.35, top + .10))
    for z in (1.6, 3.0, 4.4): s.box((TX + .30 - .0, TY + .78, z), (.16, .16, .03), 'pl_steel', .003)
    # 2 ---- softener: a tank with a pump, its pipe runs to the mixer
    s.turn((-102.75, 41.9, 0), [(.0, .12), (.66, .12), (.70, .18), (.70, 1.95), (.60, 2.12), (.20, 2.2), (0, 2.2)], 'ln_wool', 40, size=2.2, solid=True); s.box((-102.75, 41.9, .06), (1.6, 1.6, .12), 'pl_conc', .01, solid=0); s.turn((-102.75, 41.9, 2.19), [(.0, 0), (.16, 0), (.16, .05), (0, .07)], 'pl_steel', 24)
    s.sheet([(-102.041, 41.72, 1.05), (-102.041, 42.08, 1.05), (-102.041, 42.08, 1.41), (-102.041, 41.72, 1.41)], 'pl_yellow'); s.pipe([(-102.05, 41.9, .30), (-101.55, 41.9, .30), (-101.55, 42.15, .30)], .04, 'pl_pipey'); m = motor(s, (-101.55, 42.60, .30), .32, .09, 'y'); PORT.append(m); s.drum((-101.55, 42.15, .30), (-101.55, 42.42, .30), .11, 'pl_iron', 20, .01); s.box((-101.55, 42.42, .10), (.30, .74, .08), 'pl_dark', .006); s.box((-101.55, 42.42, .03), (.34, .80, .06), 'pl_conc', .004); s.box((-101.55, 42.60, .175), (.14, .22, .07), 'pl_dark', .004)
    MX, MY, PL = -98.7, 48.25, 2.10; s.pipe([(-101.55, 42.28, .41), (-101.55, 42.28, 3.35), (-101.55, 47.9, 3.35), (MX - .30, 47.9, 3.35), (MX - .30, 47.9, PL + 1.12)], .03, 'pl_pipey', .14, clamps=()); s.turn((-101.55, 42.28, 1.25), [(.03, -.05), (.055, -.05), (.055, .05), (.03, .05)], 'pl_steel', 16); s.drum((-101.55, 42.28 - .05, 1.25), (-101.55, 42.28 - .09, 1.25), .07, 'pl_piper', 18, .004)
    for x, y in ((-101.55, 43.5), (-101.55, 45.35)): s.box((x, y, 1.66), (.06, .06, 3.28), 'pl_green', .004, solid=True); s.box((x, y, .008), (.18, .18, .016), 'pl_dark', .003); s.box((x, y, 3.305), (.12, .05, .02), 'pl_steel', .002)
    # 3 ---- the mixer on its stage; powder comes by worm, the dough falls through the floor into the extruder
    x0, x1, y0, y1 = -100.3, -97.35, 47.15, 49.75
    s.box(((x0 + x1) / 2, (y0 + y1) / 2, PL - .03), (x1 - x0, y1 - y0, .05), 'pl_walk', .002, solid=1)
    for x in (x0 + .07, x1 - .07):
        s.box((x, (y0 + y1) / 2, PL - .13), (.10, y1 - y0, .15), 'pl_green', .004)
        for y in (y0 + .07, y1 - .07): s.box((x, y, (PL - .05) / 2), (.11, .11, PL - .07), 'pl_green', .004, solid=True); s.box((x, y, .01), (.24, .24, .02), 'pl_dark', .004)
    for y in (y0 + .07, y1 - .07): s.box(((x0 + x1) / 2, y, PL - .13), (x1 - x0, .08, .15), 'pl_green', .004)
    SX0, SX1 = -97.55, -100.1; n = 10; run = (SX1 - SX0) / n                       # steps along the south side, a landing at the top
    s.box((SX1 - .42, 46.72, PL - .03), (.84, .86, .05), 'pl_walk', .002, solid=1)
    for y in (46.34, 47.1): s.box((SX1 - .80, y, (PL - .05) / 2), (.08, .08, PL - .07), 'pl_green', .004, solid=True); s.box((SX1 - .80, y, .008), (.2, .2, .016), 'pl_dark', .003)
    for i in range(n - 1): s.box((SX0 + run * (i + .5), 46.72, PL * (i + 1) / n - .02), (abs(run) + .02, .74, .035), 'pl_walk', .002, solid=1)
    for y in (46.33, 47.11): L = math.hypot(SX1 - SX0, PL); s.box(((SX0 + SX1) / 2, y, PL / 2 - .05), (L, .03, .20), 'pl_yellow', .003, pitch=math.degrees(math.atan2(PL, SX0 - SX1)))
    def rail(pts, up=1.05, both=True):
        for a, b in zip(pts, pts[1:]):
            a, b = np.array(a, float), np.array(b, float)
            for h in ((.55, up) if both else (up,)): s.tube([a + [0, 0, h], b + [0, 0, h]], .019, 'pl_yellow', 8, 1.5, lit=False)
            k = max(1, int(round(np.linalg.norm(b - a) / 1.1)))
            for i in range(k + 1): p = a + (b - a) * i / k; s.tube([p, p + [0, 0, up + .004]], .019, 'pl_yellow', 8, 1.5, lit=False)
            m = (a + b) / 2; d = b - a; fl = math.hypot(d[0], d[1]); s.block(m + [0, 0, .55], (np.linalg.norm(d), .04, 1.1), 7, rot(math.degrees(math.atan2(d[1], d[0])), -math.degrees(math.atan2(d[2], fl))))
    rail([(SX1 - .82, 47.12, PL), (SX1 - .82, 46.33, PL), (SX1, 46.33, PL)]); rail([(SX1, 46.33, PL), (SX0, 46.33, .05)]); rail([(SX1 + .04, 47.12, PL), (x1 - .03, 47.17, PL), (x1 - .03, y1 - .03, PL), (x0 + .03, y1 - .03, PL), (x0 + .03, 47.2, PL)]); rail([(SX1 + .04, 47.12, PL), (SX0, 47.12, .05)])
    s.turn((MX, MY, PL), [(0, .22), (.20, .22), (.55, .42), (.60, .52), (.60, 1.0), (.62, 1.0), (.62, 1.04), (.56, 1.06), (.30, 1.13), (0, 1.14)], 'pl_steel', 40, size=1.2, solid=True)
    for a in range(3): t = a * 2.094 + .5; s.box((MX + math.cos(t) * .50, MY + math.sin(t) * .50, PL + .22), (.07, .07, .46), 'pl_green', .004)
    m = motor(s, (MX, MY, PL + 1.44), .46, .15, 'z'); PORT.append((MX, MY - .19, PL + 1.47)); s.drum((MX, MY, PL + 1.10), (MX, MY, PL + 1.24), .20, 'pl_dark', 20, .01)
    for (q, _), dx, dy in ((A, -.22, .30), (B, -.36, -.06)): b = np.array([MX + dx, MY + dy, PL + 1.22]); PORT.append(screw(s, np.array(q) + [0, 0, -.03], b + [0, 0, .28])); s.drum(b + [0, 0, .28], b + [0, 0, -.13], .07, 'pl_steel', 16); s.drum(np.array(q) + [0, 0, -.15], np.array(q) + [0, 0, .01], .12, 'pl_steel', 18)
    s.drum((MX, MY, 1.56), (MX, MY, PL + .24), .13, 'pl_steel', 24, .004); s.drum((MX, MY, PL - .005), (MX, MY, PL + .02), .19, 'pl_dark', 24)
    # 4 ---- extruder: motor, gears, worm barrel with heating bands, the head with eight holes
    EY = MY; h = 1.08; s.box((-98.55, EY, .32), (3.4, .62, .56), 'pl_green', .02, solid=True); s.box((-98.55, EY, .02), (3.5, .74, .04), 'pl_dark', .006); s.box((-99.72, EY, .96), (.56, .54, .72), 'pl_green', .03, solid=True); m = motor(s, (-100.34, EY, .96), .62, .19); PORT.append(m); s.box((-100.34, EY, .69), (.44, .30, .18), 'pl_dark', .006)
    s.turn((MX, EY, h), [(.10, .06), (.10, .16), (.27, .48), (.28, .48), (.28, .50), (.0, .50)], 'pl_steel', 28); s.box((MX, EY, h), (.34, .36, .34), 'pl_steel', .01); s.drum((-99.45, EY, h), (-96.95, EY, h), .10, 'pl_steel', 24, size=2.2, solid=True)
    for i in range(4):
        x = -98.30 + i * .33; s.drum((x - .115, EY, h), (x + .115, EY, h), .145, 'ln_hot' if i % 2 else 'ln_wool', 24, .006); s.box((x, EY - .15, h + .05), (.10, .05, .07), 'pl_dark', .004); s.tube(bend([(x, EY - .175, h + .05), (x, EY - .24, h + .05), (x, EY - .24, .58)], .05), .010, 'pl_black', 6, .4); s.box((x, EY + .02, .74), (.22, .24, .20), 'pl_dark', .01); s.drum((x, EY, .83), (x, EY, h - .12), .06, 'pl_galv', 16)
    s.box((-97.0, EY, .74), (.12, .12, .3), 'pl_dark', .004); s.box((-96.87, EY, h), (.16, .46, .30), 'pl_steel', .012); s.box((-96.77, EY, h - .03), (.05, .52, .12), 'pl_dark', .006); buttons(s, (-98.0, EY - .42, 1.28), .46, .60); s.box((-98.0, EY - .42, .50), (.08, .08, .98), 'ln_grey', .004); s.box((-98.0, EY - .42, .01), (.24, .24, .02), 'pl_dark', .004); PORT.append((-98.0, EY - .42, 1.58))
    # the strands: eight of them, thirty by sixteen millimetres, the whole way to the knife
    KX = -87.05
    for i in range(8):
        y = EY + (i - 3.5) * .052
        for a, b, z in ((-96.76, -95.62, h - .03), (-92.70, -91.98, h - .03), (-88.97, -88.60, h - .03), (-87.75, KX, h - .03)): s.box(((a + b) / 2, y, z), (b - a, .030, .016), 'ln_rub', .002, lit=False, size=1)
    for x in (-96.3, -92.35, -87.55): s.drum((x, EY - .27, h - .074), (x, EY + .27, h - .074), .035, 'pl_steel', 16); [s.box((x, EY + a * .28, (h - .04) / 2), (.05, .04, h - .04), 'pl_green', .003) for a in (-1, 1)]
    # 5 ---- hot tunnel, its smoke goes up into the duct
    a, b = -95.65, -92.68; c = (a + b) / 2; s.box((c, EY, h - .02), (b - a, .86, .78), 'ln_wool', .02, solid=True); machine_feet(s, (a + .12, c, b - .12), (EY - .34, EY + .34), h - .41)
    for x in (a, b): s.box((x + (.008 if x == b else -.008), EY, h - .03), (.016, .50, .10), 'pl_black', .002); s.box((x + (.006 if x == b else -.006), EY, h + .13), (.02, .60, .18), 'pl_steel', .004)
    for i in range(3): x = a + .5 + i * .985; s.box((x, EY - .436, h), (.90, .02, .62), 'pl_steel', .006); s.box((x + .34, EY - .458, h), (.03, .03, .22), 'pl_dark', .006); s.drum((x - .30, EY - .446, h + .19), (x - .30, EY - .458, h + .19), .045, 'pl_white', 18, .002); s.box((x, EY - .447, h - .23), (.16, .004, .05), 'pl_yellow', 0)
    buttons(s, (a + .36, EY - .56, 1.62), .40, .46); s.box((a + .36, EY - .46, 1.38), (.06, .20, .06), 'ln_grey', .003); PORT.append((a + .36, EY - .56, 1.85))
    # 6 ---- water: a long trough, sprays, cold water comes and warm water goes
    a, b = -91.95, -88.95; c = (a + b) / 2
    for y in (-1, 1): s.box((c, EY + y * .33, h - .05), (b - a, .02, .30), 'pl_steel', .003)
    for x in (a, b): s.box((x, EY, h - .125), (.02, .66, .15), 'pl_steel', .003); s.box((x, EY + .30, h - .02), (.02, .08, .24), 'pl_steel', .003); s.box((x, EY - .30, h - .02), (.02, .08, .24), 'pl_steel', .003)
    s.box((c, EY, h - .205), (b - a, .66, .02), 'pl_steel', .003); s.sheet([(a + .01, EY - .32, h - .065), (b - .01, EY - .32, h - .065), (b - .01, EY + .32, h - .065), (a + .01, EY + .32, h - .065)], 'ln_water'); s.block((c, EY, (h + .1) / 2), (b - a, .70, h + .1), 5); machine_feet(s, (a + .12, c, b - .12), (EY - .27, EY + .27), h - .21, 'pl_steel', .05)
    for x in np.linspace(a + .3, b - .3, 6): s.drum((x, EY - .31, h - .010), (x, EY + .31, h - .010), .012, 'pl_steel', 10)
    CH = (-90.45, 50.22); s.box((*CH, .80), (1.5, .80, 1.40), 'ln_tin', .025, solid=True); s.box((*CH, .05), (1.56, .86, .10), 'pl_dark', .01)
    for i in range(14): s.box((CH[0] - .30, CH[1] - .405, .34 + i * .045), (.72, .016, .018), 'pl_dark', .003, roll=-25)
    for k in (-.36, .36): s.drum((CH[0] + k, CH[1], 1.50), (CH[0] + k, CH[1], 1.56), .31, 'pl_dark', 28, .01); [s.box((CH[0] + k, CH[1], 1.566), (.60, .012, .006), 'pl_steel', .001, 30 * j) for j in range(6)]
    buttons(s, (CH[0] + .46, CH[1] - .40, .98), .34, .44, deep=.06); PORT.append((CH[0] + .5, CH[1] + .30, 1.50))
    s.pipe([(CH[0] - .55, CH[1] - .40, .24), (CH[0] - .55, 49.35, .24), (CH[0] - .55, 49.35, h + .30), (CH[0] - .55, EY, h + .30), (c - 1.1, EY, h + .30)], .035, 'pl_pipeb', .12); s.pipe([(c - 1.1, EY, h + .30), (c + 1.1, EY, h + .30)], .03, 'pl_pipeb', ends=(1, 1))
    for x in np.linspace(c - .9, c + .9, 5): s.drum((x, EY, h + .28), (x, EY, h + .20), .012, 'pl_steel', 10); s.turn((x, EY, h + .15), [(.03, 0), (.012, .05), (0, .05)], 'pl_steel', 12)
    s.box((c + 1.1, EY, h + .15), (.03, .03, .30), 'pl_steel', .002) if False else None
    for x in (c - .75, c + .75): s.box((x, EY + .33, h + .20), (.03, .03, .28), 'pl_steel', .002); s.box((x, EY + .165, h + .335), (.03, .36, .03), 'pl_steel', .002)
    s.pipe([(c + .4, EY + .05, h - .21), (c + .4, EY + .05, .28), (c + .4, 49.5, .28), (CH[0] + .15, 49.5, .28), (CH[0] + .15, CH[1] - .40, .28)], .042, 'pl_pipeb', .12)
    # 7 ---- haul-off: two soft belts that draw the strands along; 8 the knife in its cage
    s.box((-88.18, EY, .52), (.80, .62, .76), 'pl_green', .02, solid=True); s.box((-88.18, EY, .07), (.9, .7, .14), 'pl_dark', .01); s.box((-88.18, EY + .30, h + .10), (.84, .05, .56), 'pl_green', .01, solid=True)
    for z0, sg in ((h - .04, -1), (h - .02, 1)):
        zc = z0 + sg * .085; q = [(-88.50 + .078 * math.cos(t) * -1, zc + .078 * math.sin(t)) for t in np.linspace(-math.pi / 2, math.pi / 2, 9)][::1] + [(-87.86 + .078 * math.cos(t), zc + .078 * math.sin(t)) for t in np.linspace(math.pi / 2, -math.pi / 2, 9)]; q.append(q[0]); G = np.array([[(x, y, z) for x, z in q] for y in (EY - .25, EY + .25)]); s.grid(G, 'pl_belt2', 1.0, flip=False, lit=False); s.grid(G, 'pl_belt2', 1.0, flip=True, lit=False)
        for x in (-88.50, -87.86): s.drum((x, EY - .262, zc), (x, EY + .275, zc), .070, 'pl_steel', 18)
    m = motor(s, (-88.18, EY - .46, .46), .30, .09); PORT.append(m); s.box((-88.18, EY - .40, .33), (.2, .22, .10), 'pl_dark', .006)
    s.box((KX, EY, .46), (.92, .84, .88), 'pl_green', .02, solid=True); s.box((KX, EY, .02), (1.0, .92, .04), 'pl_dark', .006); s.box((KX - .08, EY, h - .065), (.60, .52, .05), 'pl_steel', .004)
    for a in (-1, 1): s.box((KX, EY + a * .36, 1.42), (.16, .10, .98), 'pl_green', .01, solid=True); s.drum((KX + .0, EY + a * .25, 1.05), (KX, EY + a * .25, 1.78), .020, 'pl_steel', 12)
    s.box((KX, EY, 1.94), (.30, .90, .20), 'pl_green', .02, solid=True); s.box((KX, EY, 1.50), (.09, .62, .12), 'pl_dark', .006); s.box((KX, EY, 1.30), (.010, .50, .30), 'pl_saw', .002); s.drum((KX, EY, 1.55), (KX, EY, 1.86), .035, 'pl_steel', 14); s.drum((KX, EY, 2.03), (KX, EY, 2.36), .075, 'pl_dark', 18, .006); AIRK = (KX, EY, 2.36)
    for x in (KX - .44, KX + .44):
        for a in (-1, 1): s.box((x, EY + a * .40, 1.38), (.03, .03, .96), 'pl_yellow', .003)
        s.box((x, EY, 1.85), (.03, .83, .03), 'pl_yellow', .003)
    for a in (-1, 1):
        s.box((KX, EY + a * .40, 1.85), (.91, .03, .03), 'pl_yellow', .003)
        for i in range(7): s.box((KX - .375 + i * .125, EY + a * .40, 1.38), (.006, .006, .94), 'pl_yellow', 0, lit=False)
        for i in range(6): s.box((KX, EY + a * .40, .98 + i * .15), (.90, .006, .006), 'pl_yellow', 0, lit=False)
    s.block((KX, EY, 1.4), (.92, .84, 1.0), 5); buttons(s, (KX + .05, EY - .56, 1.20), .36, .46); s.box((KX + .05, EY - .45, .95), (.06, .16, .10), 'ln_grey', .003); PORT.append((KX + .05, EY - .56, 1.43)); s.box((KX + .52, EY, h - .01), (.14, .56, .36), 'pl_green', .01)
    # 9 ---- from here on they know: everything closed. East, south, west through the sleeve machine, to the cover beside the table
    CX = -84.75; SY = 45.0; PORT.append(belt(s, [(KX + .58, EY), (CX - .25, EY)], .42)); corner(s, (CX, EY), 0, .54); PORT.append(belt(s, [(CX, EY - .27), (CX, SY + .27)], .30)); corner(s, (CX, SY), 0, .54)
    x1, x0 = -85.35, -87.25; c = (x0 + x1) / 2; s.box((CX - .30 - .02, SY, .93), (.14, .34, .34), 'pl_green', .008); s.box((c, SY, .50), (x1 - x0, .92, .90), 'pl_green', .025, solid=True); s.box((c, SY, .03), (x1 - x0 + .08, 1.0, .06), 'pl_dark', .008); s.box((c, SY, 1.24), (x1 - x0 - .10, .84, .58), 'ln_hood', .04, solid=True)
    for i in range(2): x = x0 + .52 + i * .86; s.box((x, SY - .425, 1.24), (.72, .016, .44), 'pl_steel', .006); s.box((x + .28, SY - .44, 1.24), (.025, .025, .16), 'pl_dark', .005); s.box((x, SY - .466, .52), (.74, .016, .66), 'pl_steel', .006); s.box((x + .30, SY - .48, .62), (.025, .02, .12), 'pl_dark', .004)
    for i, x in enumerate((x0 + .42, x0 + 1.18)):                                    # two reels of printed card feed it from above
        for y in (-1, 1): s.box((x, SY + y * .20, 1.76), (.06, .03, .46), 'pl_green', .004)
        s.drum((x, SY - .23, 1.92), (x, SY + .23, 1.92), .018, 'pl_steel', 12); s.drum((x, SY - .075, 1.92), (x, SY + .075, 1.92), .23 - i * .05, 'pl_sleeve' if False else 'pl_card', 36, .004); s.drum((x, SY - .085, 1.92), (x, SY + .085, 1.92), .05, 'pl_dark', 18); s.sheet([(x - .23 + i * .05 - .001, SY + .07, 1.92), (x - .23 + i * .05 - .001, SY - .07, 1.92), (x - .15, SY - .07, 1.53), (x - .15, SY + .07, 1.53)], 'pl_card', two=True, lit=False); s.box((x - .15, SY, 1.535), (.05, .20, .012), 'pl_black', .002)
    buttons(s, (x0 + .30, SY - .56, 1.34), .40, .50); s.box((x0 + .30, SY - .45, 1.12), (.06, .10, .10), 'ln_grey', .003); PORT.append((x0 + .30, SY - .56, 1.59)); AIRS = (x1 - .22, SY + .25, 1.53); s.drum((x1 - .22, SY - .2, 1.53), (x1 - .22, SY - .2, 1.66), .02, 'pl_steel', 10); s.drum((x1 - .22, SY - .2, 1.66), (x1 - .22, SY - .2, 1.74), .035, 'ln_go', 14)
    TXc = -95.07; PORT.append(belt(s, [(x0 - .02, SY), (TXc + .25, SY)], .30, legs=1.6)); corner(s, (TXc, SY), 0, .54); e = np.array([-91.19, 42.09]); d = unit(e - np.array([TXc, SY])); PORT.append(belt(s, [np.array([TXc, SY]) + d * .31, e + d * .03], .30, legs=1.5))
    # the cover beside the table stood in the air: now it has a foot, and a hopper under it takes what is swept aside
    R = rot(math.degrees(math.atan2(d[1], d[0]))); q = np.array([-91.01, 41.96, 0])
    for a in (-.20, .20):
        for b in (-.14, .14): p = q + R @ np.array([a, b, 0]); s.box((p[0], p[1], .44), (.05, .05, .86), 'pl_green', .004, math.degrees(math.atan2(d[1], d[0]))); s.box((p[0], p[1], .008), (.11, .11, .016), 'pl_dark', .003, math.degrees(math.atan2(d[1], d[0])))
    s.block((q[0], q[1], .45), (.50, .38, .9), 5, R)
    # 10 ---- those who passed: through the scanner, to the machine that boxes them
    u = unit(np.array([.83, .56])); p0 = np.array([-88.25, 41.95]); p1 = p0 + u * 1.10; yaw = math.degrees(math.atan2(u[1], u[0])); R = rot(yaw); q = np.array([-88.37, 41.87, 0])
    for b in (-.13, .13): p = q + R @ np.array([.02, b, 0]); s.box((p[0], p[1], .41), (.05, .05, .80), 'pl_dark', .004, yaw); s.box((p[0], p[1], .008), (.20, .09, .016), 'pl_dark', .003, yaw)
    s.block((q[0], q[1], .6), (.20, .40, 1.2), 5, R); PORT.append(belt(s, [p0 - u * .02, p1], .30, .86, legs=.8)); c5 = p1 + u * .24; corner(s, c5, yaw * .5, .52, .86); BY = c5[1]; PORT.append(belt(s, [(c5[0] + .24, BY), (-83.72, BY)], .30, .86, legs=1.3))
    bx = -82.85; s.box((bx, BY, .48), (1.72, 1.0, .86), 'pl_green', .025, solid=True); s.box((bx, BY, .03), (1.8, 1.08, .06), 'pl_dark', .008); s.box((bx, BY, 1.34), (1.62, .92, .84), 'ln_hood', .04, solid=True)
    for i in range(2): x = bx - .40 + i * .80; s.box((x, BY - .465, 1.34), (.68, .016, .66), 'pl_steel', .006); s.box((x + .26, BY - .48, 1.34), (.025, .025, .18), 'pl_dark', .005); s.box((x, BY - .506, .50), (.70, .016, .62), 'pl_steel', .006)
    s.box((bx - .2, BY + .36, 1.95), (.50, .34, .40), 'pl_green', .01)                # flat cartons wait in the magazine on its back
    for i in range(14): s.box((bx - .2, BY + .36, 2.155 + i * .006), (.46, .30, .005), 'pl_card', 0, lit=False, yaw=(i * 37 % 5) - 2)
    buttons(s, (bx - .55, BY - .62, 1.40), .44, .56); s.box((bx - .55, BY - .52, 1.16), (.06, .10, .12), 'ln_grey', .003); PORT.append((bx - .55, BY - .62, 1.68)); AIRB = (bx + .55, BY + .25, 1.76); s.drum((bx + .6, BY - .3, 1.76), (bx + .6, BY - .3, 1.88), .02, 'pl_steel', 10); s.drum((bx + .6, BY - .3, 1.88), (bx + .6, BY - .3, 1.96), .035, 'ln_go', 14); s.box((bx + .87, BY, .97), (.03, .44, .40), 'pl_black', .003)
    # rollers, a little downhill, for the closed cartons
    ra, rb = bx + .88, -78.55; n = int((rb - ra) / .095); W = .24; hz = lambda x: .78 - (x - ra) * .018
    for y in (-1, 1): s.box(((ra + rb) / 2, BY + y * (W + .02), hz((ra + rb) / 2)), (rb - ra, .035, .11), 'pl_green', .005, pitch=math.degrees(math.atan(.018)))
    for i in range(n): x = ra + .06 + i * .095; s.drum((x, BY - W, hz(x) + .03), (x, BY + W, hz(x) + .03), .024, 'pl_steel', 12, size=.3, lit=False)
    for x in np.linspace(ra + .2, rb - .15, 4):
        for y in (-1, 1): s.box((x, BY + y * (W + .02), hz(x) / 2 - .02), (.05, .05, hz(x) - .05), 'pl_green', .004); s.box((x, BY + y * (W + .02), .008), (.11, .11, .016), 'pl_dark', .003)
    s.block(((ra + rb) / 2, BY, .42), (rb - ra, .56, .84), 5); s.box((rb + .01, BY, hz(rb) + .12), (.03, .56, .16), 'pl_yellow', .004)
    for x in (-81.35, -79.20, -78.80): carton(s, (x, BY, hz(x) + .055), yaw=0)
    # 11 ---- the dock: full pallets, a rack for the cartons that wait, a truck to move them
    for (x, y, k) in ((-79.25, 40.72, 3), (-77.95, 40.72, 2), (-77.55, 42.62, 1)):
        t = pallet(s, (x, y, 0), 90)
        for l in range(k):
            for i in range(3):
                for j in range(2): carton(s, (x - .20 + .40 * j, y - .40 + .40 * i, t + l * .262), (.28 if False else .38, .38, .26), 90 if (i + j + l) % 2 else 0)
    for b in range(2):
        yb = 32.55 + b * 2.35
        for y in (yb, yb + 2.3):
            for x in (-77.05, -76.35): s.box((x, y, 1.30), (.08, .08, 2.6), 'pl_blue', .004, solid=True); s.box((x, y, .008), (.15, .15, .016), 'pl_dark', .003)
            for i in range(5): s.tube([(-77.05, y, .25 + i * .5), (-76.35, y, .5 + i * .5 if i % 2 else .25 + i * .5)], .012, 'pl_blue', 6, .5, lit=False)
        for z in (.16, 1.0, 1.84):
            for x in (-77.05, -76.35): s.box((x, yb + 1.15, z), (.05, 2.24, .10), 'pl_yellow', .004)
            s.box((-76.70, yb + 1.15, z + .06), (.78, 2.24, .02), 'pl_plank', .002, solid=3, turn=True)
            for i in range(5):
                if (i * 7 + b * 3 + int(z * 10)) % 6 != 1: carton(s, (-76.70, yb + .28 + i * .44, z + .07), yaw=90 if False else 0); carton(s, (-76.70, yb + .28 + i * .44, z + .332), yaw=0) if (i + b + int(z * 10)) % 3 == 0 and z < 1.8 else None
    # 12 ---- what the line eats: sacks on pallets inside the yellow line, drums of softener beside the tank
    for i, (x, y, k) in enumerate(((-102.6, 33.2, 5), (-101.0, 33.2, 5), (-99.4, 33.2, 4), (-102.6, 35.3, 5), (-101.0, 35.3, 3), (-102.55, 39.2, 2))):
        t = pallet(s, (x, y, 0), 0)
        for l in range(k):
            for j in range(4): a = (l % 2) * 90; q = ((-.29 + .58 * (j % 2), -.20 + .40 * (j // 2)) if a == 0 else (-.40 + .40 * (j % 3), 0)) if a == 0 or j < 3 else (9, 9); sack(s, (x + q[0], y + q[1], t + l * .118), a + (j * 5 + l * 3) % 5 - 2, .56 if a == 0 else .74, .38) if q[0] < 9 else None
        s.block((x, y, t + k * .059), (1.15, .78, k * .118 + .02), 4)
    for x, y in ((-101.2, 40.6), (-101.2, 39.9), (-100.5, 40.3)):
        s.turn((x, y, 0), [(.0, .012), (.275, .012), (.29, .0), (.295, .012), (.288, .03), (.288, .29), (.297, .30), (.288, .31), (.288, .58), (.297, .59), (.288, .60), (.288, .86), (.295, .875), (.29, .885), (.275, .865), (0, .865)], 'pl_blue', 28, size=.9, solid=True); s.drum((x + .18, y, .864), (x + .18, y, .885), .032, 'pl_steel', 14)
    # 13 ---- power: a cupboard by the wall, its cables go up into the tray, and from the tray one pipe runs to every machine
    for i in range(3): x = -95.9 + i * .82; s.box((x, 50.60, 1.05), (.80, .44, 1.98), 'ln_grey', .012, solid=True); s.box((x, 50.60, .03), (.80, .46, .06), 'pl_dark', .004); s.box((x, 50.376, 1.06), (.72, .012, 1.84), 'ln_grey', .004); s.box((x + .30, 50.362, 1.05), (.025, .03, .16), 'pl_dark', .005); s.sheet([(x - .08, 50.3685, 1.55), (x + .08, 50.3685, 1.55), (x + .08, 50.3685, 1.71), (x - .08, 50.3685, 1.71)], 'pl_yellow'); [s.drum((x - .2 + .2 * k, 50.37, 1.35), (x - .2 + .2 * k, 50.355, 1.35), .016, ('pl_bulb', 'ln_go', 'pl_piper')[k], 12, .002) for k in range(3)]
    for i in range(3): x = -95.9 + i * .82; s.box((x, 50.62, 2.50), (.16, .10, .94), 'pl_galv', .004)
    TZ = 2.985
    for i, p in enumerate(PORT):
        p = np.array(p, float)
        if p[1] > 46.8: x = p[0] + .0; s_ = [(x, 50.40, TZ + .02), (x, p[1], TZ + .02 if p[2] < TZ - .1 else p[2] + .35), p] if p[2] < TZ - .1 else [(x, 50.40, TZ + .02), (x, 50.40, p[2] + .30), (x, p[1], p[2] + .30), p]; cable(s, s_[0], s_[-1], via=s_[1:-1])
    # a second tray leaves the first and hangs over the closed belts and the table; from it the rest gets its power
    TX2 = -84.0; lo = 41.75
    for a in (-1, 1): s.box((TX2 + a * .13, (50.42 + lo) / 2, TZ), (.012, 50.42 - lo, .05), 'pl_galv', .002)
    s.box((TX2, (50.42 + lo) / 2, TZ - .02), (.25, 50.42 - lo, .006), 'pl_galv', 0)
    for i, (o, r, m) in enumerate(((-.09, .016, 'pl_black'), (-.045, .013, 'pl_dark'), (0, .018, 'pl_black'), (.05, .014, 'pl_pipeb'), (.09, .012, 'pl_dark'))): s.tube([(TX2 + o, 50.45, TZ + r - .015), (TX2 + o, 46, TZ + r - .013), (TX2 + o, lo + .1 + .05 * i, TZ + r - .015)], r, m, 6, 8, lit=False)
    for y in (49.3, 47.6, 46.06, 44.3, 42.6):
        s.box((TX2, y, TZ - .04), (.34, .04, .03), 'pl_galv', .002)
        for a in (-1, 1): s.drum((TX2 + a * .155, y, TZ - .05), (TX2 + a * .155, y, 5.46), .005, 'pl_steel', 6, .0005, .4)
        s.box((TX2 + .2, y, 5.48), (1.3, .05, .05), "pl_beam", .002)
        s.box((TX2 + .74, y, 5.45), (.04, .04, .26), 'pl_beam', .002) if False else None
    XT = -95.4; PX = TZ + .30                                                     # and a third one west to the long belt and the table's cover
    for p in PORT:
        p = np.array(p, float)
        if p[1] <= 46.8 and p[0] > -96: y = p[1]; z = TZ + .03; cable(s, (TX2 + (.13 if p[0] > TX2 else -.13), y, z), p, via=[(p[0], y, z)])
        elif p[1] <= 46.8: z = 3.42; cable(s, (-95.9, 50.40, TZ + .02), p, via=[(-95.9, 50.40, z), (-95.9, 46.55, z), (p[0], 46.55, z), (p[0], p[1], z)] if p[0] < -100 else [(p[0], p[1], TZ)])
    for x, y in ((-90.6, 45.0 - .262), (-90.6, 42.0)): pass
    # 14 ---- air: compressor and its bottle, a yellow pipe along the wall, a hose down to everything that strikes
    C = (-79.3, 50.0); s.drum((C[0] - .85, C[1], .62), (C[0] + .85, C[1], .62), .34, 'pl_blue', 28, .05, solid=True); [s.box((C[0] + a * .55, C[1] + b * .2, .17), (.10, .06, .34), 'pl_dark', .004) for a in (-1, 1) for b in (-1, 1)]; s.box((C[0] + .1, C[1], .985), (1.1, .44, .05), 'pl_dark', .005); m = motor(s, (C[0] + .38, C[1], 1.20), .40, .14); s.box((C[0] - .22, C[1], 1.18), (.34, .32, .34), 'pl_iron', .02)
    for i in range(5): s.box((C[0] - .22, C[1], 1.12 + i * .06), (.38, .36, .012), 'pl_iron', .002)
    s.drum((C[0] - .38, C[1] - .22, 1.18), (C[0] + .05, C[1] - .22, 1.18), .03, 'pl_steel', 10) if False else None; cable(s, (m[0], 50.40, TZ + .02), m, via=[(m[0], m[1], TZ + .02)]); s.pipe([(C[0] - .22, C[1], 1.35), (C[0] - .22, C[1], 1.55), (C[0] - .62, C[1], 1.55), (C[0] - .62, C[1], .95)], .018, 'pl_steel', .06); AZ = 2.62; AY = 50.82
    s.pipe([(C[0] + .70, C[1], .95), (C[0] + .70, C[1], AZ), (C[0] + .70, AY, AZ), (KX, AY, AZ), (KX, EY, AZ), AIRK], .022, 'pl_pipey', .10); s.drum((C[0] + .70, C[1] - .04, 1.45), (C[0] + .70, C[1] - .09, 1.45), .05, 'pl_piper', 16, .003)
    for x in np.arange(-78.9, KX, -1.9): s.box((x, AY + .06, AZ - .03), (.04, .14, .02), 'pl_galv', .002)
    s.pipe([(-84.35, AY, AZ), (-84.35, SY + .25, AZ), (AIRS[0], SY + .25, AZ), AIRS], .016, 'pl_pipey', .08, ends=(1, 1)); s.pipe([(-84.35, SY + .25, AZ), (-84.35, BY + .25, AZ), (AIRB[0], BY + .25, AZ), AIRB], .016, 'pl_pipey', .08, ends=(1, 1))
    for y in (49.0, 47.0, 44.6, 43.0): s.box((-84.235, y, AZ + .02), (.26, .03, .012), 'pl_galv', .001); s.box((-84.13, y, (AZ + TZ) / 2), (.03, .012, TZ - AZ), 'pl_galv', .001)
    # 15 ---- bad air: hoods over the mixer, the head and the tunnel, one duct, a fan through the wall
    DZ = 4.0; DY = 49.22; s.tube([(MX, DY, DZ), (-86.6, DY, DZ)], .20, 'pl_galv', 20, 8); s.tube(bend([(-86.62, DY, DZ), (-86.1, DY, DZ), (-86.1, 50.55, DZ)], .35, 8), .20, 'pl_galv', 20, 2, caps=False); s.drum((-86.1, 50.30, DZ), (-86.1, 50.94, DZ), .30, 'pl_green', 24, .02); q = motor(s, (-86.1, 50.05, DZ + .36), .28, .09, 'y'); s.box((-86.1, 50.2, DZ + .25), (.2, .5, .06), 'pl_dark', .005); cable(s, (-86.35, 50.40, TZ + .03), q, via=[(-86.35, 50.40, DZ + .62), (-86.1, 50.05, DZ + .62)]); s.drum((MX - .01, DY, DZ), (MX + .02, DY, DZ), .215, 'pl_galv', 20)
    for x in np.arange(-97.6, -86.8, 1.15): s.drum((x - .012, DY, DZ), (x + .012, DY, DZ), .214, 'pl_galv', 20, .002, .3)
    for x in (-97.6, -94.0, -90.4, -87.6): [s.drum((x + a * .215, DY, DZ), (x + a * .06, DY, 6.66), .006, 'pl_steel', 6, .0005, .4) for a in (-1, 1)]; s.box((x, DY, DZ - .215), (.46, .03, .008), 'pl_steel', .001)
    for x, y, z, w in ((-96.55, EY, 1.55, .5), (-95.05, EY, h + .37, 0), (-93.3, EY, h + .37, 0)):
        if w: G = [(x - w / 2, y - .36, z), (x + w / 2, y - .36, z), (x + w / 2, y + .36, z), (x - w / 2, y + .36, z)]; T = [(x - .1, y - .1, z + .30), (x + .1, y - .1, z + .30), (x + .1, y + .1, z + .30), (x - .1, y + .1, z + .30)]; [s.sheet([G[i], G[(i + 1) % 4], T[(i + 1) % 4], T[i]], 'pl_galv', two=True) for i in range(4)]; z += .28
        s.tube(bend([(x, y, z), (x, y, 3.3), (x, DY, 3.75), (x, DY, DZ - .15)], .25), .10, 'pl_galv', 16, 2); s.drum((x, y, z), (x, y, z + .02), .135, 'pl_galv', 18); s.box((x, y, z + .45), (.24, .03, .05), 'pl_dark', .003)
    s.tube(bend([(MX + .28, MY + .30, PL + 1.05), (MX + .28, MY + .30, PL + 1.5), (MX + .28, DY, PL + 1.62), (MX + .28, DY, DZ - .15)], .15), .08, 'pl_galv', 14, 1.2)
    return PORT
