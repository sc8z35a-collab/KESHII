"""The place where they are thrown (A-76): the basin was a tub of a metre and a quarter in a room of eight. Now it is three metres and a quarter wide and
one and a half deep, and all of it is ground to live on: cartons to crawl into, bricks, pipes, boards. Places are measured from the origin of the pit
scene, x right, y to the back, z up; press, lift, drain, chute and the back wall stay where the rules of the game have them."""
import math, numpy as np
import kw
from shape import rot, bend, unit
from line import motor, buttons, carton
O = np.array([-90.232, 40.58, -5.675]); F = -.62                     # the floor of the room
X0, X1, Y0, Y1 = -1.60, 1.60, -.92, .625                             # the ground inside the walls
GONE = [3470, 3471, 3459, 4420, 3458, 3481, 3495, 3919, 3758, 3759]
def clear(w, lo, hi, c, s, m):
    """which of the old pieces go: the tub itself and what would now lie under the new one"""
    p = c - [-90.232, -5.675, -40.58]; inside = (p[:, 0] > X0 - .1) & (p[:, 0] < X1 + .1) & (-p[:, 2] > Y0 - .1) & (-p[:, 2] < Y1 + .1); gone = np.isin(np.arange(len(c)), GONE) | inside & (p[:, 1] < -.55) & (s[:, 1] < .02) & (s.max(1) < 2)
    return gone | (np.isin(m, ['pl_wet']) & (c[:, 1] < -6) & inside)
def build(s, w):
    T, R = s.T.copy(), s.R.copy(); s.put(O); room = s.room; s.room = [p['name'].decode() for p in w.probes].index('pit'); g = s.tint; s.at.update(pit_wall=3, pit_floor=73, pit_cap=57); s.scale.update(pit_wall=1.256, pit_floor=1.5, pit_cap=2.0)
    W = X1 - X0 + .16; cx = (X0 + X1) / 2; s.box((cx, (Y0 - .07 + Y1 + .08) / 2, (F - .045) / 2 + .0), (W, Y1 - Y0 + .15, -F - .045), 'pl_conc', .012, solid=0)
    # the ground, sloping a little towards the drain
    xs = np.unique(np.round(np.concatenate([np.linspace(X0, X1, 27), .02 + .42 * np.linspace(-1, 1, 15)]), 4)); ys = np.unique(np.round(np.concatenate([np.linspace(Y0, Y1, 15), .24 + .42 * np.linspace(-1, 1, 15)[:-1]]), 4)); ys = ys[ys <= Y1]; A, B = np.meshgrid(xs, ys); H = np.minimum(0, -.010 + .0238 * np.maximum(np.abs(A - .02), np.abs(B - .24))); s.grid(np.stack([A, B, H], 2), 'pit_floor', 3.2, uv=np.stack([A - X0, B - Y0], 2)); s.body += 1
    # walls: high at the back and at the sides, a kerb in front
    s.box((cx, Y1 + .04, .18), (W, .08, .44), 'pit_wall', .008); s.box((cx, Y1 + .045, .41), (W + .04, .11, .02), 'pit_cap', .004)
    for a, x in ((-1, X0 - .04), (1, X1 + .04)): s.box((x, (Y0 + Y1) / 2, .18), (.08, Y1 - Y0 + .0, .44), 'pit_wall', .008); s.box((x, (Y0 + Y1) / 2, .41), (.11, Y1 - Y0 + .07, .02), 'pit_cap', .004)
    s.box((cx, Y0 - .035, .02), (W, .07, .10), 'pit_wall', .008)
    for x in np.arange(X0 + .2, X1, .4): s.drum((x, Y1 + .0, .30), (x, Y1 - .006, .30), .012, 'pl_dark', 10, .002, lit=False)
    for x in (X0 + .9, X1 - .9): s.box((x, Y0 - .072, F / 2 - .02), (.012, .006, -F - .06), 'pl_dark', 0)
    # where the water goes: from the plinth to a gully in the floor
    s.pipe([(X1 + .06, .24, -.45), (X1 + .42, .24, -.45), (X1 + .42, .24, F + .005)], .045, 'pl_iron', .10); s.box((X1 + .42, .24, F + .004), (.30, .30, .012), 'pl_dark', .002); [s.box((X1 + .42 - .11 + i * .037, .24, F + .012), (.012, .26, .006), 'pl_iron', .001) for i in range(7)]
    # the press and the lift get their strength from behind the wall
    s.box((-.46, 1.06, F + .19), (.52, .36, .26), 'pl_blue', .012, solid=5); s.box((-.46, 1.06, F + .03), (.60, .44, .06), 'pl_dark', .006); q = motor(s, (-.46, 1.06, F + .42), .30, .09); s.box((-.46, 1.06, F + .33), (.16, .14, .03), 'pl_dark', .004)
    for a in (-.04, .04): s.tube(bend([(-.46 + a, .93, F + .32), (-.46 + a, .93, .50), (-.46 + a, .55, .50), (-.46 + a, .40, .42)], .07), .011, 'pl_black', 8, .6, lit=False); s.drum((-.46 + a, .40, .42), (-.46 + a, .385, .41), .016, 'pl_steel', 10)
    s.box((.47, Y1 + .12, .18), (.18, .08, .24), 'ln_grey', .008); s.tube(bend([(.47, Y1 + .12, .30), (.47, Y1 + .12, .50), (.47, .36, .50), (.47, .34, .435)], .05), .010, 'pl_black', 8, .5, lit=False); wy = 43.4 - .08 - O[1]
    s.box((.10, wy - .06, .55), (.30, .12, .42), 'ln_grey', .01); s.tube([(.10, wy - .06, .76), (.10, wy - .06, 1.84)], .018, 'pl_galv', 8, 1.2); s.tube(bend([(.02, wy - .06, .34), (.02, wy - .06, F + .05), (-.16, wy - .06, F + .05), (-.16, 1.06, F + .05), (-.19, 1.06, F + .05)], .06), .014, 'pl_black', 8, 1, lit=False); s.tube(bend([(-.20, 1.06, F + .05), (-.17, 1.06, F + .2), (-.17, 1.06, F + .52), (q[0], q[1], F + .56), (q[0], q[1], q[2])], .05), .012, 'pl_black', 8, 1, lit=False); s.tube(bend([(.18, wy - .06, .34), (.18, wy - .06, .24), (.47, wy - .06, .24), (.47, Y1 + .16, .18)], .05), .012, 'pl_black', 8, 1, lit=False)
    # two lamps more, on their cables
    c = -3.835 - O[2]
    for x in (-1.08, 1.08):
        s.tube([(x, -.05, 1.02), (x, -.05, c)], .005, 'pl_black', 6, 1, lit=False); s.turn((x, -.05, .84), [(.16, .0), (.155, .012), (.06, .10), (.035, .16), (.03, .19), (0, .19)], 'pl_green', 28, size=.5, lit=False); s.turn((x, -.05, .842), [(.0, .03), (.05, .09), (.15, .003)], 'pl_white', 28, size=.5, lit=False); s.turn((x, -.05, .86), [(0, 0), (.022, .008), (.03, .03), (.022, .052), (.012, .07), (0, .07)], 'pl_bulb', 18, size=.3, lit=False); s.turn((x, -.05, c - .03), [(.045, 0), (.045, .03), (0, .03)][:2], 'pl_dark', 16, lit=False)
    # what empties the basin hangs under the ceiling for good: a duct with a slit that the trolley of the hose runs along (range.cpp), a drum, its motor, a pipe out through the wall
    zc = c; YD, ZD = .085, 1.585; s.box((0, YD, ZD), (3.56, .11, .085), 'pl_galv', .006, solid=5); s.box((0, YD, ZD - .0435), (3.50, .022, .004), 'pl_black', 0, lit=False)
    for x in (-1.78, 1.78): s.box((x, YD, ZD), (.012, .135, .11), 'pl_steel', .003)
    for x in np.arange(-1.5, 1.6, .75): s.box((x, YD, ZD + .0475), (.05, .15, .010), 'pl_dark', .002); [s.tube([(x, YD + e, ZD + .05), (x, YD + e, zc)], .006, 'pl_steel', 8, .4, lit=False) for e in (-.065, .065)]; [s.drum((x, YD + e, ZD + .053), (x, YD + e, ZD + .063), .011, 'pl_steel', 6, .001, lit=False) for e in (-.065, .065)]; s.box((x, YD, ZD), (.04, .118, .093), 'pl_steel', .002, lit=False)
    s.pipe([(-1.79, YD, ZD), (-2.02, YD, ZD), (-2.02, .30, ZD), (-2.02, .30, 1.40)], .052, 'pl_galv', .12); s.turn((-2.02, .30, .52), [(0, 0), (.05, 0), (.085, .05), (.19, .34), (.19, .84), (.185, .865), (.055, .885), (.055, .90), (0, .90)], 'pl_blue', 32, size=1.4, solid=5)
    for z in (.88, 1.30): s.turn((-2.02, .30, z), [(.191, 0), (.198, .004), (.198, .024), (.191, .028)], 'pl_steel', 32, size=.4, lit=False)
    s.turn((-2.02, .30, F), [(0, 0), (.16, 0), (.165, .006), (.165, .40), (.172, .41), (.172, .43), (.15, .44), (0, .44)], 'pl_galv', 28, size=1.0, solid=5); s.tube([(-2.02, .30, F + .43), (-2.02, .30, .53)], .05, 'pl_black', 18, .8, lit=False)
    for a in (40, 160, 280): e = np.array([math.cos(math.radians(a)), math.sin(math.radians(a))]) * .20; s.tube([(-2.02 + e[0], .30 + e[1], F), (-2.02 + e[0], .30 + e[1], 1.0)], .016, 'pl_dark', 10, 1.4, lit=False); s.box((-2.02 + e[0], .30 + e[1], F + .006), (.07, .07, .012), 'pl_dark', .002, a)
    s.pipe([(-2.02, .50, 1.20), (-2.02, .95, 1.20), (-2.02, .95, .30)], .045, 'pl_galv', .10); motor(s, (-2.02, .95, -.08), .34, .11); s.box((-2.02, .95, -.30), (.40, .34, .05), 'pl_dark', .006, solid=5); [s.box((-2.02 + a, .95 + b_, (F - .32) / 2 + 0), (.05, .05, -F - .32), 'pl_dark', .004) for a in (-.16, .16) for b_ in (-.13, .13)]; s.pipe([(-2.02, 1.10, -.08), (-2.02, wy - .002, -.08)], .045, 'pl_galv', .1)
    s.box((-2.02, .07, 1.05), (.16, .05, .22), 'ln_grey', .006); s.drum((-2.05, .04, 1.09), (-2.05, .032, 1.09), .012, 'pl_green', 14, .001, lit=False); s.drum((-1.99, .04, 1.09), (-1.99, .030, 1.09), .014, 'pl_red', 14, .002, lit=False) if 'pl_red' in s.at else None
    live(s); s.room = room; s.T, s.R = T, R
def lamps(w):
    """the same two for the game's own list"""
    l = w.lights[14:15].copy(); out = []
    for x in (-1.08, 1.08): q = l.copy(); q['c'] = [O[0] + x, O[2] + .845, -(O[1] - .05)]; q['n'] = [0, -1, 0]; q['ux'], q['uz'] = [1, 0, 0], [0, 0, 1]; q['hx'] = q['hy'] = .10; q['rad'] = 46.0; q['col'] = [1, .84, .62]; out.append(q)
    w.lights = np.concatenate([w.lights, *out])
def den(s, c, h, yaw, mat='pl_card', t=.006, fold=True):
    """a carton on its side, open to one side: four walls and a back, big enough to live in; c: middle of its underside, h: width, depth, height"""
    T, R = s.T.copy(), s.R.copy(); s.T, s.R = R @ np.array(c, float) + T, R @ rot(yaw); w, d, z = h
    s.box((0, 0, t / 2), (w, d, t), mat, .001, solid=3); s.box((0, 0, z - t / 2), (w, d, t), mat, .001, solid=3); [s.box((a * (w / 2 - t / 2), 0, z / 2), (t, d, z - 2 * t), mat, .001, solid=3) for a in (-1, 1)]; s.box((0, d / 2 - t / 2, z / 2), (w - 2 * t, t, z - 2 * t), mat, .001, solid=3); s.box((0, d * .1, z + .0006), (.05, d * .8, .0012), 'pl_tape', 0)
    if fold: s.box((0, -d / 2 - .055 * math.cos(.5), z - .02 - .055 * math.sin(.5)), (w - .01, .11, .004), mat, .001, roll=29); s.box((-w / 2 - .050, -d / 2 - .03, z / 2), (.004, .11, z - .02), mat, .001, yaw=-58); s.box((w / 2 + .050, -d / 2 - .03, z / 2), (.004, .11, z - .02), mat, .001, yaw=58)
    s.T, s.R = T, R
def live(s):
    """what lies about in it and is lived in"""
    b = s.tint('pit_brick', 'pl_iron', (.62, .30, .20), _17=0.0); r = np.random.RandomState(4)
    def brick(x, y, z, yaw): s.box((x, y, z + .03), (.21, .10, .06), b, .004, yaw, solid=0, lit=True)
    # left: a street of cartons, one on top of the other, a board leads up
    den(s, (-1.33, .34, 0), (.38, .30, .26), 8); den(s, (-1.36, .36, .262), (.34, .26, .22), -4, fold=False); den(s, (-.93, .42, 0), (.30, .26, .20), -6)
    L = .62; s.box((-1.02, .10, .112), (L, .11, .014), 'pl_plank', .002, yaw=180 - 8, pitch=-math.degrees(math.asin(.2 / L)) * 1, solid=3, lit=True) if False else None
    den(s, (-1.36, -.34, 0), (.30, .36, .24), 96, fold=False)
    # in front: bricks as walls and steps, a place in the middle stays free
    for x, y, z, a in ((-.98, -.62, 0, 4), (-.76, -.62, 0, -3), (-.87, -.62, .061, 1), (-.60, -.50, 0, 88), (-1.15, -.70, 0, 60), (.55, -.66, 0, -6), (.78, -.68, 0, 3), (.66, -.67, .061, -2), (.97, -.58, 0, 52)): brick(x, y, z, a)
    # right: pipes to hide in, a tin, a broken pallet as a roof
    for x, y, L, a, q in ((1.28, -.50, .34, 78, .066), (1.12, -.20, .30, 20, .060)):
        M = rot(a); d = M @ np.array([1, 0, 0]); u = M @ np.array([0, 1, 0]); s.body += 1
        for rr, fl in ((q, False), (q - .006, True)):
            t = np.linspace(0, 2 * np.pi, 25); G = np.array([[np.array([x, y, q + .002]) + d * e + rr * (np.cos(t_) * u + np.sin(t_) * np.array([0, 0, 1])) for t_ in t] for e in (-L / 2, L / 2)]); s.grid(G, 'pl_iron', .4, flip=fl, lit=True)
        for e in (-L / 2, L / 2): t = np.linspace(0, 2 * np.pi, 25); G = np.array([[np.array([x, y, q + .002]) + d * e + rr * (np.cos(t_) * u + np.sin(t_) * np.array([0, 0, 1])) for t_ in t] for rr in (q - .006, q)]); s.grid(G, 'pl_iron', .2, flip=e > 0, flat=True, lit=False)
        for k in (-1, 1): s.block((x, y, q) + u * k * (q - .003), (L, .008, q * 1.3), 5, M)
        s.block((x, y, 2 * q - .002), (L, q * 1.2, .008), 5, M); s.block((x, y, .003), (L, q * 1.2, .006), 5, M)
    z = .17
    for i in range(4): s.box((1.16, .22 + i * .105, z), (.62, .085, .016), 'pl_plank', .002, yaw=(i * 37 % 5) - 2, solid=3, lit=True)
    for x in (.90, 1.42): s.box((x, .38, z / 2 - .004), (.07, .42, z - .008), 'pl_plank', .003, solid=3, lit=True)
    den(s, (1.30, .36, z + .008), (.26, .24, .20), 12, fold=False)
    s.turn((.86, -.18, 0), [(.046, 0), (.05, .004), (.05, .11), (.052, .112), (.052, .118), (.047, .12), (.046, .006), (0, .006)], 'pl_galv', 24, size=.3, solid=5, lit=False)
    # boards from step to step, so that the upper floors are reached on foot
    def ramp(a, b, w=.09): a, b = np.array(a, float), np.array(b, float); d = b - a; L = np.linalg.norm(d); s.box((a + b) / 2, (L, w, .012), 'pl_plank', .002, yaw=math.degrees(math.atan2(d[1], d[0])), pitch=-math.degrees(math.asin(d[2] / L)), solid=3, lit=True)
    ramp((-.62, .10, .004), (-.98, .36, .205)); ramp((-.88, .46, .206), (-1.16, .42, .263)) ; ramp((.44, .30, .004), (.88, .34, .172))
    for i in range(16): x, y = r.uniform(X0 + .1, X1 - .1), r.uniform(Y0 + .1, Y1 - .1); s.box((x, y, .0015), (r.uniform(.03, .07), r.uniform(.02, .05), .0012), ('pl_card', 'pl_sleeve')[i % 2] if False else 'pl_card', 0, r.uniform(0, 180), lit=False)
