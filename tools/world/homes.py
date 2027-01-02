"""Houses one can go into (REQUIREMENTS 668): five on the north side of main street. They were closed blocks with a door painted on; now the door stands
open, and behind it is the floor where shoes are left, a hall, a living room, a kitchen with a table, a bed and a desk. Everybody who lives there has
other furniture. homes.py [out]   alters assets/town.kwld as it is, once. Coordinates as in the builders: x east, y north, z up."""
import json, math, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kw, again
from shape import Work, rot, bend
HERE = os.path.dirname(os.path.abspath(__file__)); G = -3.845; D = 7.0
HOUSES = ((-36.2, 8.0, 1), (-1.2, 7.8, 2), (9.8, 8.2, 3), (20.6, 7.6, 4), (31.6, 8.4, 5))      # x of the middle, width, seed: tools/world/town.py, houses()
b2g = lambda a: np.stack([a[..., 0], a[..., 2], -a[..., 1]], -1); g2b = lambda a: np.stack([a[..., 0], -a[..., 2], a[..., 1]], -1)
def hole(w, x0, x1, z0, z1, y, sel):
    """a rectangle out of the wall that faces the street: every triangle that reaches into it is cut along its edges"""
    P = g2b(w.P); i = np.where(sel & (np.abs(P[..., 1] - y) < .03).all(1) & (P[..., 0].max(1) > x0) & (P[..., 0].min(1) < x1) & (P[..., 2].max(1) > z0) & (P[..., 2].min(1) < z1))[0]; V = np.concatenate([w.P, w.N, w.U, w.L], 2); new, of = [], []
    for t in i:
        poly = [V[t, k] for k in range(3)]
        for ax, at, sg in ((0, x0, -1), (0, x1, 1), (1, z0, -1), (1, z1, 1)):
            out, inn = [], []
            for a, b in zip(poly, poly[1:] + poly[:1]):
                da, db = sg * (a[ax] - at), sg * (b[ax] - at); (out if da >= 0 else inn).append(a)
                if da * db < 0: c = a + (b - a) * da / (da - db); out.append(c); inn.append(c)
            for k in range(1, len(out) - 1): new.append([out[0], out[k], out[k + 1]]); of.append(t)
            poly = inn
            if len(poly) < 3: break
    keep = np.ones(len(w.P), bool); keep[i] = False
    if new:
        n = np.array(new); of = np.array(of); w.add(P=n[..., :3], N=n[..., 3:6], U=n[..., 6:8], L=n[..., 8:10], **{k: getattr(w, k)[of] for k in ('M', 'cls', 'part', 'room', 'far')}); keep = np.concatenate([keep, np.ones(len(n), bool)])
    w.keep(keep); return len(i)
def paint(s):
    t = s.tint; soft = dict(_31=0.0)
    t('ho_wall', 'tn_white', (.80, .77, .70), **soft); t('ho_ceil', 'tn_white', (.86, .85, .82), **soft); t('ho_floor', 'tn_ctr', (.62, .46, .30), **soft); t('ho_wood', 'tn_ctr', (.46, .30, .18), **soft); t('ho_pale', 'tn_ctr', (.80, .66, .46), **soft); t('ho_dark', 'tn_dark', (.05, .045, .04), **soft)
    t('ho_tile', 'tn_conc2', (.45, .42, .38), **soft); t('ho_steel', 'tn_galv', None, **soft); t('ho_white', 'tn_white', (.84, .84, .82), **soft); t('ho_lace', 'tn_white', (.80, .80, .78), _4=.42, _5=.44, _6=.48, _7=1.0, **soft); t('ho_lamp', 'tn_warm', None); t('ho_tv', 'tn_dark', (.02, .02, .03), _4=.10, _5=.22, _6=.38, _7=2.0, **soft)
    for n, c in dict(sofa=(.16, .22, .30), sofa2=(.42, .30, .20), rug=(.40, .12, .10), rug2=(.20, .28, .22), blanket=(.20, .34, .52), blanket2=(.62, .30, .34), drape=(.55, .48, .36), drape2=(.26, .38, .34), red=(.60, .07, .05), blue=(.07, .16, .42), yel=(.78, .55, .10), green=(.10, .30, .12), pink=(.75, .42, .46), pot=(.45, .20, .11), leaf=(.07, .20, .06), paper=(.80, .76, .66)).items(): t('ho_' + n, 'tn_white', c, _16=.92, **soft)
def home(s, x, w, k):
    """behind a front w wide; k: whose it is. X runs from the door's side to the living room's side, v from the street backwards"""
    r = np.random.RandomState(k); m = -1 if k % 2 else 1; HW = w / 2 - .12; dX = -.22 * w; XP, XT = dX + .95, dX - .95; F, C = .30, 2.62; s.put((x, 26.6, G + .12)); A, B = ('sofa', 'drape') if k % 2 else ('sofa2', 'drape2')
    def b(X, v, z, a, c, h, mat, bev=.006, solid=None, yaw=0, **q): s.box((m * X, v, z), (a, c, h), 'ho_' + mat, bev, yaw * m, solid=solid, **q)
    def wall(X0, X1, v0, v1, z0, z1, solid=0): b((X0 + X1) / 2, (v0 + v1) / 2, (z0 + z1) / 2, X1 - X0, v1 - v0, z1 - z0, 'wall', 0, solid)
    V = D / 2 - .12; a = -HW, HW
    # shell: floor, ceiling, four walls seen from within; the outer ones stop him, too
    b(0, .575, F - .03, 2 * HW, 2 * V - 1.15, .06, 'floor', 0, 3); b((XP + HW) / 2, -V + .575, F - .03, HW - XP, 1.15, .06, 'floor', 0, 3); b(dX, -V + .575, .15, 1.9, 1.15, .06, 'tile', 0, 1); b(dX, -V + 1.15, F - .06, 1.9, .05, .125, 'wood', .004)
    b(0, 0, C + .03, 2 * HW, 2 * V, .06, 'ceil', 0, 1); wall(-HW - .06, -HW, -V, V, F, C); wall(HW, HW + .06, -V, V, F, C); wall(-HW, HW, V, V + .06, F, C); wall(-HW, dX - .46, -V - .06, -V, .18, C); wall(dX + .46, HW, -V - .06, -V, .18, C); wall(dX - .46, dX + .46, -V - .06, -V, 2.33, C)
    for X, v, a_, c_ in ((-HW + .01, 0, .02, 2 * V), (HW - .01, 0, .02, 2 * V), (0, V - .01, 2 * HW, .02)): b(X, v, F + .04, a_, c_, .08, 'pale', .002, lit=False)
    # walls between: the hall, a small room that is shut, the way to the back
    wall(XP - .05, XP + .05, -V, -1.55, .18, C); wall(XP - .05, XP + .05, -.60, .45, F, C); wall(XP - .05, XP + .05, -1.55, -.60, 2.28, C); wall(XT - .05, XT + .05, -V, .45, .18, C); wall(-HW, dX - .46, .35, .45, F, C); wall(dX + .46, XP, .35, .45, F, C); wall(dX - .46, dX + .46, .35, .45, 2.28, C)
    for v in (-1.55, -.60): b(XP, v, 1.26, .14, .05, 2.04, 'wood', .003)
    for X in (dX - .46, dX + .46): b(X, .40, 1.26, .05, .14, 2.04, 'wood', .003)
    b(XP, -1.075, 2.28, .14, 1.0, .05, 'wood', .003); b(dX, .40, 2.28, .97, .14, .05, 'wood', .003); b(XT + .06, -.95, F + 1.0, .03, .78, 2.0, 'wood', .004); b(XT + .09, -.65, F + .95, .05, .10, .02, 'steel', .004, lit=False)
    # the front door stands open against the wall
    b(dX - .50, -V + .47, 1.25, .045, .90, 2.13, 'dark', .004, 5); s.tube([(m * (dX - .44), -V + .78, 1.05), (m * (dX - .44), -V + .78, 1.50)], .012, 'ho_steel', 8, lit=False)
    # hall: a cupboard for shoes with something on it, shoes, umbrellas, a picture
    b(XP - .22, -V + .62, .18 + .46, .32, .86, .92, 'pale', .008, 3); [b(XP - .385, -V + .41 + .43 * i, .64, .012, .40, .84, 'pale', .004) for i in (0, 1)]; s.turn((m * (XP - .22), -V + .42, 1.10), [(.045, 0), (.07, .08), (.03, .17), (.04, .20)], 'ho_blue', 18); b(XP - .22, -V + .85, 1.16, .03, .20, .14, 'wood', .004)
    for i in range(3 + k % 3):
        X = dX - .30 + .26 * i; c = ('dark', 'red', 'white', 'sofa2', 'blue')[(i + k) % 5]; big = (.27, .27, .20, .17, .24)[(i + k) % 5]
        for q in (-.055, .055): yw = r.uniform(-12, 12); b(X + q, -V + .86 + r.uniform(-.05, .05), .215, .088, big, .05, c, .02, yaw=yw, lit=False); b(X + q, -V + .86 + big * .22, .255, .080, big * .5, .06, c, .025, yaw=yw, lit=False)
    s.drum((m * (XP - .18), -V + 1.10, .18), (m * (XP - .18), -V + 1.10, .66), .085, 'ho_steel', 20); [s.tube([(m * (XP - .18 + q), -V + 1.10 - q, .25), (m * (XP - .18 + 2.1 * q), -V + 1.10 - 1.4 * q, .98), (m * (XP - .14 + 2.1 * q), -V + 1.10 - 1.4 * q, 1.02)], .014, 'ho_' + n, 8, lit=False) for q, n in ((.02, 'red'), (-.03, 'dark'))]
    b(XT + .065, -2.2, 1.62, .02, .52, .40, 'wood', .004); b(XT + .078, -2.2, 1.62, .006, .44, .32, ('green', 'blue', 'yel')[k % 3], 0, lit=False); b(dX, -.35, F + .008, .9, .5, .012, A if A[:3] == 'rug' else 'rug', .003)
    for v in (-2.4, -.4): s.turn((m * dX, v, C - .11), [(0, 0), (.12, .01), (.15, .05), (.15, .11)], 'ho_lamp', 24, lit=False)
    # windows, where they are outside: lace, and heavy curtains drawn aside
    def window(X, v, z, wd, h, side):
        """side: 0 the street, 1 east or west"""
        n = 33; u = np.linspace(-.5, .5, n); q = lambda a_, off: (m * (X + a_), v + off, 0) if not side else (m * (X - off * np.sign(X)), v + a_, 0)
        def cloth(a0, a1, z0, z1, mat, folds, deep, off): t = np.linspace(0, 1, 41); L_ = [np.array(q(a0 + (a1 - a0) * i, off + deep * math.sin(i * folds * 6.283))) for i in t]; s.grid(np.array([[p + [0, 0, z_] for p in L_] for z_ in (z0, z1)]), 'ho_' + mat, 1.2, lit=True); s.grid(np.array([[p + [0, 0, z_] for p in L_] for z_ in (z0, z1)]), 'ho_' + mat, 1.2, lit=False, flip=True)
        z0, z1 = max(z - h / 2 - .12, F + .03), z + h / 2 + .10; cloth(-wd / 2, wd / 2, z0, z1, 'lace', 9, .012, .05); g = .17 * wd; cloth(-wd / 2 - .12, -wd / 2 - .12 + g, z0, z1, B, 4, .030, .11); cloth(wd / 2 + .12 - g, wd / 2 + .12, z0, z1, B, 4, .030, .11)
        p0, p1 = np.array(q(-wd / 2 - .2, .11)), np.array(q(wd / 2 + .2, .11)); s.tube([p0 + [0, 0, z1 + .03], (p0 + p1) / 2 + [0, 0, z1 + .03], p1 + [0, 0, z1 + .03]], .014, 'ho_wood', 10, lit=False)
    ww = .38 * w; window((w - ww) / 2 - .05, -V, 1.57, min(1.7, ww - .5), 1.75, 0); window(HW, -.22 * D, 1.67, 1.2, 1.0, 1); window(HW, .20 * D, 1.87, 1.2, .55, 1); window(-HW, .20 * D + .1, 1.87, 1.2, .55, 1)
    # ---- where they sit in the evening
    X0 = (XP + HW) / 2; b(X0 + .1, -1.55, F + .008, 2.1, 1.7, .014, {'rug': 'rug', 'rug2': 'rug2'}[('rug', 'rug2')[k % 2]], .004); b(X0 + .05, -1.5, F + .345, 1.10, .60, .04, 'wood', .012, 3); [b(X0 + .05 + p * .49, -1.5 + q * .24, F + .165, .05, .05, .33, 'wood', .004) for p in (-1, 1) for q in (-1, 1)]
    Xs = XP + .52; b(Xs, -2.35 + .1, F + .21, .78, 1.55, .26, A, .05, 3) if k % 3 else None
    if k % 3: b(Xs - .32, -2.25, F + .50, .20, 1.55, .58, A, .06, 3); [b(Xs + .02, -2.25 + q * .73, F + .36, .74, .16, .40, A, .05) for q in (-1, 1)]; [b(Xs + .06, -2.25 + q * .33, F + .39, .60, .64, .13, A, .05) for q in (-1, 1)]; b(Xs - .12, -2.72, F + .58, .12, .36, .34, 'yel', .05, yaw=12)
    else: [(s.turn((m * (X0 - .15 + p * .55), -1.5 + q, F + .015), [(0, 0), (.27, .01), (.29, .05), (.26, .09), (0, .10)], 'ho_' + n, 26), s.block((m * (X0 - .15 + p * .55), -1.5 + q, F + .05), (.5, .5, .1), 3)) for p, q, n in ((-.3, -.62, 'red'), (.9, -.62, 'blue'), (-.3, .62, 'yel'))]
    b(HW - .21, -1.95 + .55, F + .21, .38, 1.65, .40, 'wood', .008, 3); [b(HW - .405, -1.40 + q * .41, F + .21, .012, .76, .33, 'pale', .004) for q in (-1, 1)]; b(HW - .20, -1.40, F + .80, .045, 1.16, .68, 'dark', .008, 5); b(HW - .224, -1.40, F + .81, .004, 1.10, .62, 'tv', 0, lit=False); b(HW - .20, -1.40, F + .43, .22, .40, .03, 'dark', .004)
    s.turn((m * (HW - .30), -2.72, F), [(.12, 0), (.16, .26), (.17, .28), (.15, .27), (.14, .24), (0, .24)], 'ho_pot', 24, solid=3)
    for i in range(26): t = r.uniform(0, 6.28); l = r.uniform(.30, .62); h = r.uniform(.45, 1.05); p = np.array([m * (HW - .30), -2.72, F + .26]); q = p + [math.cos(t) * l * .55, math.sin(t) * l * .55, h]; n = np.array([-math.sin(t), math.cos(t), 0]) * .055; e = p + (q - p) * .55 + [0, 0, .08]; s.sheet([p - n * .1, e - n, q, e + n], 'ho_leaf', two=True, lit=False, size=.3)
    Xb = XP + .22; [b(Xb, -.12 - .0, F + .03 + .38 * i, .30, .82, .025, 'wood', .003) for i in range(6)]; [b(Xb, -.12 + q * .41, F + .98, .30, .025, 1.95, 'wood', .003) for q in (-1, 1)]; s.block((m * Xb, -.12, F + .98), (.30, .84, 1.95), 3)
    for i in range(5):
        v = -.50
        while v < .20:
            t = r.uniform(.018, .045); h = r.uniform(.17, .29)
            if r.rand() < .12: v += .09; continue
            b(Xb + r.uniform(-.02, .02), v + t / 2, F + .045 + .38 * i + h / 2, r.uniform(.14, .21), t * .94, h, ('red', 'blue', 'green', 'paper', 'yel', 'dark', 'white', 'pink')[r.randint(8)], .002, lit=False); v += t
    s.drum((m * (HW - .01), -.35, 2.15), (m * (HW - .035), -.35, 2.15), .16, 'ho_wood', 28); s.drum((m * (HW - .030), -.35, 2.15), (m * (HW - .040), -.35, 2.15), .142, 'ho_paper', 28, lit=False); [b(HW - .045, -.35 + q, 2.15 + p, .004, a_, c_, 'dark', 0, lit=False) for q, p, a_, c_ in ((0, .05, .012, .10), (.03, 0, .07, .010))]
    s.turn((m * (X0 + .05), -1.5, C - .16), [(0, .0), (.24, .015), (.28, .05), (.28, .11), (.10, .16)], 'ho_lamp', 32, lit=False)
    # ---- the kitchen along the back, and the table they eat at
    K0 = XP + .15; L = HW - K0; Kc = (K0 + HW) / 2; v = V - .31; b(Kc, v + .02, F + .41, L, .58, .82, 'white', .006, 3); b(Kc, v, F + .845, L + .0, .64, .04, 'steel', .006); [b(K0 + .30 + .6 * i, v - .275, F + .43, .575, .016, .74, ('pale', 'white')[k % 2], .004) for i in range(int(L / .6))]
    b(K0 + .75, v - .02, F + .87, .66, .42, .012, 'dark', .02, lit=False); s.tube(bend([(m * (K0 + .75), v + .24, F + .86), (m * (K0 + .75), v + .24, F + 1.13), (m * (K0 + .75), v + .02, F + 1.13), (m * (K0 + .75), v + .02, F + 1.06)], .06), .013, 'ho_steel', 10, lit=False); [s.turn((m * (K0 + 1.75 + q * .28), v - .02, F + .866), [(.10, 0), (.105, .02), (.06, .022)], 'ho_dark', 20, lit=False) for q in (0, 1)]
    s.turn((m * (K0 + 1.75), v - .02, F + .89), [(0, 0), (.11, .002), (.118, .02), (.118, .13), (.112, .13), (.112, .02)], 'ho_' + ('red', 'steel')[k % 2], 26); s.turn((m * (K0 + 1.75), v - .02, F + 1.02), [(.121, 0), (.115, .015), (.02, .035), (.015, .06), (0, .06)], 'ho_' + ('red', 'steel')[k % 2], 26, lit=False); s.turn((m * (K0 + 2.03), v - .02, F + .89), [(.0, 0), (.08, .0), (.095, .05), (.07, .13), (.02, .16), (0, .18)], 'ho_steel', 22)
    b(K0 + 1.9, V - .22, 2.02, .75, .42, .30, 'steel', .01); b(K0 + .75, V - .18, 2.10, 1.45, .34, .62, ('pale', 'white')[k % 2], .006); [b(K0 + .75 + q, V - .358, 2.10, .46, .014, .58, ('pale', 'white')[k % 2], .004) for q in (-.48, 0, .48)]; b(K0 + .33, v + .12, F + 1.0, .26, .26, .24, 'white', .05)
    [s.drum((m * (K0 + 1.24), v + .16 - .075 * i, F + .99), (m * (K0 + 1.24) + .018, v + .16 - .075 * i, F + .99), .11, 'ho_white', 22, .002, lit=False) for i in range(5)]; b(K0 - .33, V - .36, F + .88, .62, .66, 1.76, ('white', 'steel', 'dark')[k % 3], .02, 5); b(K0 - .33, V - .70, F + 1.10, .60, .015, .012, 'dark', .001, lit=False); b(K0 - .08, V - .715, F + 1.35, .02, .03, .42, 'steel', .006, lit=False)
    Xt, vt = X0 + .15, 1.42; b(Xt, vt, F + .70, 1.30, .78, .035, 'pale', .012, 3); [b(Xt + p * .58, vt + q * .32, F + .34, .055, .055, .68, 'pale', .004) for p in (-1, 1) for q in (-1, 1)]
    for p, q in ((-.32, -1), (.32, -1), (-.32, 1), (.32, 1)):
        o = q * (.50 + r.uniform(0, .16)); yw = r.uniform(-14, 14); b(Xt + p, vt + o, F + .43, .40, .40, .035, 'pale', .01, 3, yw); b(Xt + p, vt + o + q * .185, F + .68, .38, .03, .30, 'pale', .008, None, yw); [b(Xt + p + e * .17, vt + o + g * .17, F + .21, .035, .035, .42, 'pale', .004, None, 0, lit=False) for e in (-1, 1) for g in (-1, 1)]
        if r.rand() < .75: s.turn((m * (Xt + p), vt + q * .20, F + .72), [(0, 0), (.035, 0), (.062, .045), (.058, .045), (.03, .008), (0, .008)], 'ho_' + ('white', 'blue')[r.randint(2)], 20, lit=False); [b(Xt + p + .12 + e * .008, vt + q * .20, F + .722, .005, .22, .006, 'wood', 0, lit=False) for e in (-1, 1)]
    s.turn((m * Xt, vt, F + .72), [(0, 0), (.06, 0), (.13, .06), (.125, .06), (.055, .01), (0, .01)], 'ho_wood', 24); [s.turn((m * Xt + .045 * math.cos(t), vt + .045 * math.sin(t), F + .735), [(0, 0), (.028, .01), (.034, .03), (.02, .055), (0, .058)], 'ho_yel', 14, lit=False) for t in (0, 2.1, 4.2)]
    s.tube([(m * Xt, vt, C), (m * Xt, vt, C - .30), (m * Xt, vt, C - .58)], .005, 'ho_dark', 6, lit=False); s.turn((m * Xt, vt, C - .78), [(.19, 0), (.13, .12), (.04, .20), (0, .21)], 'ho_' + ('red', 'green', 'white')[k % 3], 28, lit=False); s.turn((m * Xt, vt, C - .76), [(0, 0), (.055, .02), (.06, .06), (0, .11)], 'ho_lamp', 18, lit=False)
    # ---- a bed and a desk, behind the stairs' end of the house
    Xd = -HW + .52; b(Xd, 2.10, F + .17, .98, 2.0, .24, 'pale', .01, 3); b(Xd, 2.10, F + .36, .94, 1.94, .17, 'white', .05); b(Xd + .02, 1.80, F + .46, .99, 1.36, .07, B if B[:5] == 'blank' else ('blanket', 'blanket2')[k % 2], .035); b(Xd, 2.80, F + .49, .56, .34, .11, 'white', .05); b(Xd, 3.14, F + .45, .98, .04, .85, 'pale', .01)
    Xk = dX + .42; b(Xk + .05, V - .32, F + .71, 1.0, .56, .03, 'pale', .008, 3); [b(Xk + .05 + q * .47, V - .32, F + .35, .03, .52, .70, 'pale', .004) for q in (-1, 1)]; b(Xk - .1, V - .36, F + .735, .30, .21, .012, 'paper', .001, yaw=8, lit=False); s.turn((m * (Xk + .38), V - .2, F + .725), [(.07, 0), (.07, .012), (.012, .018), (.012, .34)], 'ho_red', 16, lit=False); s.turn((m * (Xk + .30), V - .25, F + 1.05), [(.085, 0), (.03, .10), (0, .11)], 'ho_red', 18, lit=False)
    b(Xk, V - .88, F + .43, .40, .40, .035, ('blue', 'red')[k % 2], .02, 3); b(Xk, V - 1.07, F + .68, .38, .03, .32, ('blue', 'red')[k % 2], .012); s.drum((m * Xk, V - .88, F), (m * Xk, V - .88, F + .42), .025, 'ho_steel', 12, lit=False); b(Xd + .9, 1.0, F + .008, .8, .55, .012, 'pink', .003)
    s.turn((m * (dX - .2), 1.9, C - .11), [(0, 0), (.20, .01), (.24, .05), (.24, .11)], 'ho_lamp', 28, lit=False)
def lamps(w, x, wd, k):
    """for the light map: one over every room, switched like all lamps of the town"""
    m = -1 if k % 2 else 1; l = w.lights[w.lights['kind'] == 1][:1].copy(); out = []
    if not len(l): l = w.lights[:1].copy(); l['kind'] = 1
    XP = -.22 * wd + .95; X0 = (XP + wd / 2 - .12) / 2
    for X, v, z, e in ((X0 + .05, -1.5, 2.40, 26), (X0 + .15, 1.42, 1.80, 15), (-.22 * wd - .2, 1.9, 2.45, 18), (-.22 * wd, -2.2, 2.45, 9)):
        q = l.copy(); q['c'] = [x + m * X, G + .12 + z, -(26.6 + v)]; q['n'] = [0, -1, 0]; q['hx'] = q['hy'] = .09; q['rad'] = e; q['col'] = [1, .86, .66]; q['group'] = 0; out.append(q)
    w.lights = np.concatenate([w.lights, *out])
if __name__ == '__main__':
    w = kw.World('town', HERE + '/../../assets/town.kwld'); names = {v: int(k) for k, v in json.load(open(HERE + '/town_names.json')).items()}
    b = w.bodies(); n = b.max() + 1; P = g2b(w.P); lo = np.full((n, 3), 9e9); hi = -lo
    for k in range(3): np.minimum.at(lo[:, k], b, P[:, :, k].min(1)); np.maximum.at(hi[:, k], b, P[:, :, k].max(1))
    gone = np.zeros(n, bool); S = w.solids; sc = g2b(S['c'].astype(float)); drop = np.zeros(len(S), bool); front = 26.6 - D / 2
    for x, wd, k in HOUSES:
        m = -1 if k % 2 else 1; dx = x - m * .22 * wd; z = G + .12
        inside = (lo[:, 0] > dx - .50) & (hi[:, 0] < dx + .50) & (lo[:, 1] > front - .13) & (hi[:, 1] < front + .06) & (lo[:, 2] > z + .15) & (hi[:, 2] < z + 2.36); gone |= inside
        q = (np.abs(sc - [x, 26.6, z + .3 + 2.625]) < .25).all(1) & (S['h'].max(1) > 2.5); drop |= q; print('house', x, 'door of', inside.sum(), 'pieces, block', q.sum())
    w.solids = S[~drop]; w.keep(~gone[b])
    for x, wd, k in HOUSES:
        m = -1 if k % 2 else 1; dx = x - m * .22 * wd; z = G + .12; c = hole(w, dx - .46, dx + .46, z + .18, z + 2.33, front, np.ones(len(w.P), bool)); print('cut', c)
    s = Work(w, names, {'tn_ctr': .6}); paint(s); s.scale.update({v: .6 for v in s.at if v in ('ho_floor', 'ho_wood', 'ho_pale')})
    for x, wd, k in HOUSES:                                              # every house has a light of its own for what moves in it
        m = -1 if k % 2 else 1; q = np.zeros(1, w.probes.dtype); q['at'] = [x + m * .5, G + .12 + 1.55, -26.9]; q['lo'] = [x - wd / 2 + .1, G + .2, -26.6 - D / 2 + .1]; q['hi'] = [x + wd / 2 - .1, G + 2.8, -26.6 + D / 2 - .1]; q['name'] = b't_home%d' % k; w.probes = np.concatenate([w.probes, q])
        home(s, x, wd, k); z = G + .12
        for sx in (-1, 1): s.put(); s.block((x + sx * (wd / 2 - .06), 26.6, z + 2.9), (.12, D, 5.4), 0)
        s.block((x, 26.6 + D / 2 - .06, z + 2.9), (wd, .12, 5.4), 0); s.block((x, 26.6, z + 4.2), (wd, D, 2.9), 0); dx = x - (-1 if k % 2 else 1) * .22 * wd
        for a, c in ((x - wd / 2, dx - .46), (dx + .46, x + wd / 2)): s.block(((a + c) / 2, front + .06, z + 1.4), (c - a, .12, 2.8), 0)
    first, card, Q, body = s.done()
    for i, (x, wd, k) in enumerate(HOUSES): w.room[first:][np.abs(w.P[first:, :, 0].mean(1) - x) < wd / 2] = len(w.probes) - len(HOUSES) + i
    w.far[first:] = np.minimum(w.far[first:], 1)                       # nobody looks at a bed from across the street
    for h in HOUSES: lamps(w, *h)
    again.page(w, first, card, Q, dens=34.0); w.save(sys.argv[1] if len(sys.argv) > 1 else None); print(len(w.P), 'triangles,', len(w.P) - first, 'of them in the houses,', len(w.solids), 'solids')
