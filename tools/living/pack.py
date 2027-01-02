"""Writes assets/living.kwld (bodies and cars that move about) and the list of their materials for tools/world/pack_world.py tex.

usage: pack.py          afterwards: tools/world/pack_world.py tex
"""
import os, sys, json, math, struct
import numpy as np
from PIL import Image, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, HERE + '/../world']
import people as PP
import pack_world as PW

MADE = PP.MH + '/made'
os.makedirs(MADE, exist_ok=True)
CL = PP.S + '/clothes'
lum = lambda a: a @ np.array([.2126, .7152, .0722])
MATS, IX = [], {}


def mat(name, alb=None, nor=None, tint=(1, 1, 1), ra=.8, nstr=1.0, metal=0.0, cut=False, two=False, res=2048, coat=0.0, sat=1.0, emit=(0, 0, 0), es=0.0, glass=None, rgh=None, rm=1.0, scale=1.0, wear=None, group='key', dyed=False):
    if name not in IX:
        IX[name] = len(MATS)
        MATS.append(dict(name='lv_' + name, scale=scale, rot=0.0, tint=list(tint), sat=sat, rm=rm, ra=ra, nstr=nstr, metal=metal, emit=list(emit), es=es, group=group, wear=wear or {}, cut=cut, two=two, glass=list(glass) if glass else None,
                         res=res, coat=coat, lit=True, alb=alb, nor=nor, rgh=rgh, met=None, opa=None, emap=None, scroll=0.0, blink=[0, 0, 0], mul=False, dyed=dyed))
    return IX[name]


def bleed(a, on, n=24):
    """Colour carried on beyond the edges of the pieces, so that no seam shows from afar."""
    im, m = a * on[..., None], on.astype(np.float32)
    for k in range(5):
        r = 2 ** k * 2
        w = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.BoxBlur(r)), np.float32) / 255
        c = np.dstack([np.asarray(Image.fromarray(np.clip(im[..., i] * 255, 0, 255).astype(np.uint8)).filter(ImageFilter.BoxBlur(r)), np.float32) / 255 for i in range(3)])
        new = (m < .5) & (w > .01)
        im[new] = (c[new] / w[new, None]); m[new] = 1
    return im


def dyed(name, cloth, areas):
    """The cloth of a garment in other colours. areas: (x0, y0, x1, y1, colour or None to leave it, 'plain' takes prints and stripes out)."""
    out = f'{MADE}/{name}.png'
    a = np.asarray(Image.open(f'{CL}/{cloth}/{cloth}_diffuse.png').convert('RGB').resize((2048, 2048)), np.float32) / 255
    ao = f'{CL}/{cloth}/{cloth}_ao.png'
    o = np.asarray(Image.open(ao).convert('L').resize((2048, 2048)), np.float32) / 255 if os.path.exists(ao) else np.ones((2048, 2048), np.float32)
    for x0, y0, x1, y1, col, how in areas:
        s = np.s_[int(y0 * 2048):int(y1 * 2048), int(x0 * 2048):int(x1 * 2048)]
        q = a[s]
        if col is None: continue
        L = lum(q); mid = np.median(L[L > .03]) if (L > .03).any() else .5
        if how == 'plain':
            typical = np.median(q.reshape(-1, 3), 0)
            odd = np.abs(q - typical).max(2) > .16
            L = np.where(odd, mid, L)
        d = np.clip(L / mid, .25, 1.6) ** .8
        a[s] = np.array(col) * d[..., None]
    a = a * (.45 + .55 * o[..., None])
    Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).save(out)
    return out


def hair_in(name, hair, col):
    im = np.asarray(Image.open(next(f'{PP.S}/hair/{hair}/{f}' for f in sorted(os.listdir(f'{PP.S}/hair/{hair}')) if f.endswith('_diffuse.png'))).convert('RGBA').resize((2048, 2048)), np.float32) / 255
    L = lum(im[..., :3]); mid = np.median(L[im[..., 3] > .5])
    c = np.array(col) * (np.clip(L / mid, .2, 2.6) ** 1.1)[..., None]
    out = f'{MADE}/{name}.png'
    Image.fromarray((np.clip(np.dstack([c, im[..., 3]]), 0, 1) * 255).astype(np.uint8)).save(out)
    return out


def cloth_mat(p, cloth, dye):
    n = f'{CL}/{cloth}/{cloth}_normal.png'
    return mat(f'{p}_{cloth}', dyed(f'{p}_{cloth}', cloth, dye) if dye else f'{CL}/{cloth}/{cloth}_diffuse.png', n if os.path.exists(n) else None, ra=.86, two=True, res=2048)


BLACK, GREY, WHITE, BROWN = (.045, .038, .035), (.42, .41, .40), (.80, .79, .77), (.13, .075, .045)
TOP, LOW = (0, 0, 1, .42), (0, .42, 1, 1)      # of the casual suits: shirt above, trousers below
NAVY, CREAM, INK = (.07, .085, .14), (.80, .74, .62), (.055, .055, .062)
#        who          sex      years wear                                                hair       hair colour skin               tall  form                 dye {cloth: areas}
CAST = [('salary', 'male', 46, ['male_elegantsuit01', 'shoes04'], 'short02', BLACK, 'middleage_asian_male', 1.71, dict(weight=.58), {}),
        ('office', 'female', 31, ['female_elegantsuit01', 'shoes04'], 'bob01', BLACK, 'young_asian_female', 1.59, dict(weight=.45, ideal=.7), {'female_elegantsuit01': [(0, 0, .77, .55, NAVY, 'plain'), (.77, 0, 1, .55, WHITE, 'plain'), (0, .5, 1, 1, WHITE, 'plain')]}),
        ('granny', 'female', 77, ['female_elegantsuit01', 'shoes01'], 'bob02', GREY, 'old_asian_female', 1.48, dict(weight=.55), {'female_elegantsuit01': [(0, 0, .77, .55, (.20, .17, .16), 'plain'), (.77, 0, 1, .55, (.42, .33, .40), 'plain'), (0, .5, 1, 1, (.42, .33, .40), 'plain')]}),
        ('grandpa', 'male', 74, ['male_casualsuit05', 'shoes01'], 'short03', GREY, 'old_asian_male', 1.61, dict(weight=.5), {'male_casualsuit05': [(0, .55, .62, 1, (.27, .25, .21), 'plain')]}),
        ('pupil', 'male', 17, ['male_casualsuit06', 'shoes05'], 'short04', BLACK, 'young_asian_male', 1.70, dict(weight=.4), {'male_casualsuit06': [(0, 0, 1, .42, WHITE, 'plain'), (0, .42, 1, 1, INK, '')]}),
        ('student', 'female', 21, ['female_casualsuit01', 'shoes05'], 'long01', (.09, .06, .045), 'young_asian_female', 1.58, dict(weight=.42, ideal=.7), {'female_casualsuit01': [(0, 0, 1, .42, CREAM, 'plain'), (.72, .55, 1, .87, CREAM, 'plain')]}),
        ('runner', 'female', 34, ['female_casualsuit01', 'shoes06'], 'ponytail01', (.08, .05, .04), 'young_asian_female', 1.62, dict(weight=.4, muscle=.6), {'female_casualsuit01': [(0, 0, 1, .42, (.62, .16, .20), 'plain'), (.72, .55, 1, .87, (.62, .16, .20), 'plain'), (0, .42, .72, 1, INK, '')]}),
        ('worker', 'male', 37, ['male_casualsuit01', 'shoes02'], 'short01', BLACK, 'middleage_asian_male', 1.72, dict(weight=.55, muscle=.6), {'male_casualsuit01': [(0, .1, .35, 1, (.33, .37, .36), ''), (.68, .1, 1, 1, (.33, .37, .36), '')]}),
        ('neighbour', 'male', 29, ['male_casualsuit03', 'shoes06'], 'short04', BROWN, 'young_asian_male', 1.74, dict(weight=.45), {'male_casualsuit03': [(0, .55, 1, 1, (.24, .32, .27), 'plain'), (.8, .15, 1, .55, (.24, .32, .27), 'plain')]}),
        ('mother', 'female', 38, ['female_casualsuit01', 'shoes01'], 'bob01', BROWN, 'middleage_asian_female', 1.57, dict(weight=.52), {'female_casualsuit01': [(0, 0, 1, .42, (.35, .45, .52), 'plain'), (.72, .55, 1, .87, (.35, .45, .52), 'plain'), (0, .42, .72, 1, (.52, .47, .38), '')]}),
        ('boy', 'male', 10, ['male_casualsuit02', 'shoes06'], 'short03', BLACK, 'young_asian_male', 1.36, dict(weight=.45), {'male_casualsuit02': [(0, 0, 1, .42, (.72, .55, .14), 'plain'), (.72, .42, 1, 1, (.72, .55, .14), 'plain')]}),
        ('girl', 'female', 11, ['female_casualsuit01', 'shoes05'], 'braid01', BLACK, 'young_asian_female', 1.40, dict(weight=.42), {'female_casualsuit01': [(0, 0, 1, .42, (.62, .42, .50), 'plain'), (.72, .55, 1, .87, (.62, .42, .50), 'plain')]}),
        ('self', 'male', 40, ['male_casualsuit01', 'shoes02'], None, BLACK, 'middleage_asian_male', 1.72, dict(weight=.52, muscle=.55), {'male_casualsuit01': [(0, .1, .35, 1, (.27, .33, .40), ''), (.68, .1, 1, 1, (.27, .33, .40), '')]})]
SELF_OUT = [b for b in PP.BONES if b.split('_')[0] in ('lowerarm', 'hand', 'index', 'middle', 'pinky', 'ring', 'thumb', 'head', 'neck', 'upperarm')]

V, I, C, M_ = [], [], [], []           # points, triangles, pieces, models
nv = ni = 0


def bones3(W):
    """Three bones and their shares in one number: 6 bits each for who, 7 each for the first two shares."""
    o = np.argsort(-W, 1)[:, :3]
    w = np.take_along_axis(W, o, 1); w = w / np.maximum(w.sum(1, keepdims=True), 1e-9)
    a = np.round(w[:, 0] * 127).astype(np.uint32); b = np.minimum(np.round(w[:, 1] * 127).astype(np.uint32), 127 - a)
    return o[:, 0].astype(np.uint32) | o[:, 1].astype(np.uint32) << 6 | o[:, 2].astype(np.uint32) << 12 | a << 18 | b << 25


def add(P, N, T, F, FT, link, m, cls):
    """One piece in one material; P as the game sees it."""
    global nv, ni
    key, inv = np.unique(np.stack([F.ravel(), FT.ravel()], 1), axis=0, return_inverse=True)
    r = np.zeros((len(key), 8), np.uint32)
    r[:, :3] = P[key[:, 0]].astype(np.float32).view(np.uint32).reshape(-1, 3)
    r[:, 3] = PW.oct16(N[key[:, 0]].astype(np.float64))
    k = MATS[m]['scale']
    r[:, 4] = (T[key[:, 1], 0] * k).astype(np.float32).view(np.uint32); r[:, 5] = ((1 - T[key[:, 1], 1]) * k).astype(np.float32).view(np.uint32)
    r[:, 6] = link[key[:, 0]]; r[:, 7] = m
    V.append(r); I.append((inv.ravel() + nv).astype(np.uint32))
    C.append((ni, F.size, cls, len(M_)))
    nv += len(r); ni += F.size


def model(name, bones):
    """bones: (parent, where it begins, where it ends)"""
    M_.append((name, bones))


def folk():
    for who, sex, years, wear, hair, hc, skin, tall, form, dye in CAST:
        p = PP.person(sex, years, wear, hair, tall=tall, **form)
        for q in p['parts']:
            k, cut, F, FT = q['kind'], 0, q['F'], q['FT']
            if who == 'self':
                if k in ('eyes', 'brow', 'lash'): continue
                far = q['W'][:, [PP.BONES.index(b) for b in SELF_OUT]].sum(1) > .55
                s = ~far[F].any(1); F, FT = F[s], FT[s]
                if not len(F): continue
            if k == 'skin':
                d = f'{PP.S}/skins/{skin}'; m = mat('skin_' + skin, next(f'{d}/{f}' for f in os.listdir(d) if f.endswith('.png')), ra=.46, res=2048)
            elif k == 'eyes': m = mat('eyes', PP.S + '/eyes/materials/brown_eye.png', ra=.08, coat=1.0, res=1024)
            elif k in ('brow', 'lash'):
                d = f'{PP.S}/eyebrows/eyebrow001' if k == 'brow' else f'{PP.S}/eyelashes/eyelashes01'
                m, cut = mat(k, next(f'{d}/{f}' for f in sorted(os.listdir(d)) if f.endswith('.png')), tint=(.35, .3, .28), ra=.7, cut=True, two=True, res=1024), 1
            elif k == hair: m, cut = mat(f'{who}_{hair}', hair_in(f'{who}_{hair}', hair, hc), ra=.42, cut=True, two=True, res=2048), 1
            else: m = cloth_mat(who if k in dye else 'as', k, dye.get(k))
            add(q['P'], q['N'], q['T'], F, FT, bones3(q['W']), m, cut)
        model(who, list(zip(p['up'], p['head'], p['tail'])))
        print(who, round(p['tall'], 2), sum(c[1] for c in C if c[3] == len(M_) - 1) // 3, 'triangles')


ACG = PW.SRC + '/acg'
def stuff():
    """What cars are made of."""
    R = f'{ACG}/Rubber004/Rubber004_2K-JPG_'; F = f'{ACG}/Fabric061/Fabric061_1K-JPG_'
    return dict(paint=mat('paint', tint=(.86, .86, .86), ra=.30, coat=1.0, dyed=True), glass=mat('carglass', glass=(.24, .27, .26), ra=.03), clear=mat('clear', glass=(.93, .94, .95), ra=.03),
                lens=mat('lens', tint=(.70, .72, .75), ra=.06, coat=1.0), redglass=mat('redglass', glass=(.62, .035, .028), ra=.03), redbowl=mat('redbowl', tint=(.30, .030, .026), ra=.35, coat=.4), reddish=mat('reddish', tint=(.85, .50, .48), metal=1.0, ra=.16), red=mat('red', tint=(.36, .010, .008), ra=.10, coat=1.0), amber=mat('amber', tint=(.70, .22, .02), ra=.10, coat=1.0),
                trim=mat('trim', tint=(.030, .030, .032), ra=.58), rubber=mat('rubber', tint=(.016, .016, .017), ra=.72), dark=mat('dark', tint=(.012, .012, .012), ra=.92), gap=mat('gap', tint=(.006, .006, .006), ra=.95), bezel=mat('bezel', tint=(.05, .05, .055), ra=.28, coat=.6),
                chrome=mat('chrome', tint=(.78, .79, .80), metal=1.0, ra=.10), dish=mat('dish', tint=(.86, .87, .88), metal=1.0, ra=.07), alloy=mat('alloy', tint=(.52, .53, .55), metal=.92, ra=.30, coat=.5), steel=mat('steel', tint=(.32, .31, .30), metal=1.0, ra=.46), steelp=mat('steelp', tint=(.40, .41, .42), metal=.5, ra=.48),
                tyre=mat('tyre', R + 'Color.jpg' if os.path.exists(R + 'Color.jpg') else None, R + 'NormalGL.jpg' if os.path.exists(R + 'NormalGL.jpg') else R + 'NormalDX.jpg', tint=(.45, .45, .46), ra=.84, scale=1.0), cloth=mat('seat', F + 'Color.jpg', F + 'NormalGL.jpg' if os.path.exists(F + 'NormalGL.jpg') else None, tint=(.085, .088, .095), ra=.95, scale=5.0),
                mirror=mat('mirror', tint=(.90, .91, .92), metal=1.0, ra=.02), card=mat('card', tint=(.36, .24, .13), ra=.9), plate_k=mat('plate_k', PW.W + '/plates.png', ra=.40), plate_w=mat('plate_k', PW.W + '/plates.png', ra=.40))


G = lambda P: np.stack([P[:, 1], P[:, 2], P[:, 0]], 1)          # car to game: left, up, forward


def coarser(P, N, T, F, L, cell):
    """Points in one cell become one: for what is far away."""
    key = np.round(P / cell).astype(np.int64); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.ravel()
    n = np.bincount(inv).astype(float)[:, None]; mean = lambda A: np.stack([np.bincount(inv, A[:, k]) for k in range(A.shape[1])], 1) / n
    F2 = inv[F]; ok = (F2[:, 0] != F2[:, 1]) & (F2[:, 1] != F2[:, 2]) & (F2[:, 0] != F2[:, 2])
    M = mean(N); return mean(P), M / (np.linalg.norm(M, axis=1, keepdims=True) + 1e-9), T[first], F2[ok], L[first]


def rotated(R, a, b):
    """The turn that takes direction a to b, applied after R."""
    a, b = a / np.linalg.norm(a), b / np.linalg.norm(b); v, c = np.cross(a, b), a @ b
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]); return (np.eye(3) + K + K @ K / (1 + c)) @ R


def seated(p, hip, hands, pedals):
    """The body on a driving seat: thighs forward, hands on the wheel."""
    B = PP.BONES; H, up = p['head'], p['up']; n = len(B); ix = B.index
    child = {'thigh': 'calf', 'calf': 'foot', 'upperarm': 'lowerarm', 'lowerarm': 'hand'}
    ax = lambda k, t: (lambda c, s: {'x': np.array([[1, 0, 0], [0, c, -s], [0, s, c]]), 'y': np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])}[k])(math.cos(t), math.sin(t))
    Rm, at = [np.eye(3)] * n, np.zeros((n, 3))
    for b in range(n):
        q = B[b]; u = up[b]; Rm[b] = Rm[u] if u >= 0 else ax('x', -.28); at[b] = at[u] + Rm[u] @ (H[b] - H[u]) if u >= 0 else np.array(hip)
        if q in ('neck_01', 'head'): Rm[b] = ax('x', .04)
        if q == 'spine_03': Rm[b] = ax('x', -.20)
        for a, goal in (('thigh_l', pedals[0]), ('thigh_r', pedals[1]), ('upperarm_l', hands[0]), ('upperarm_r', hands[1])):
            if q != a: continue
            m, e = ix(child[q[:-2]] + q[-2:]), None; k = q[:-2]; e = ix(child[child[k]] + q[-2:]); goal = np.array(goal)
            l1, l2 = np.linalg.norm(H[m] - H[b]), np.linalg.norm(H[e] - H[m]); d = goal - at[b]; D = min(np.linalg.norm(d), (l1 + l2) * .995); d /= np.linalg.norm(d)
            pole = np.array([(.25 if q[-1] == 'l' else -.25), 1.0, 0]) if k == 'thigh' else np.array([(.75 if q[-1] == 'l' else -.75), -1.0, 0]); pole -= d * (pole @ d); pole /= np.linalg.norm(pole)
            x = (l1 * l1 - l2 * l2 + D * D) / (2 * D); knee = at[b] + d * x + pole * math.sqrt(max(0, l1 * l1 - x * x))
            Rm[b] = rotated(Rm[b], Rm[b] @ (H[m] - H[b]), knee - at[b]); seated.next[m] = (goal, knee)
        if b in seated.next:
            goal, knee = seated.next.pop(b); e = ix(child[q[:-2]] + q[-2:]); Rm[b] = rotated(Rm[b], Rm[b] @ (H[e] - H[b]), goal - at[b])
        if q[:4] == 'foot': Rm[b] = ax('x', -.35)
        if q[:3] in ('ind', 'mid', 'rin', 'pin'): Rm[b] = Rm[b] @ ax('x', .5)
    return [(R, a - R @ h) for R, a, h in zip(Rm, at, H)]
seated.next = {}


def drive():
    import cars
    M = stuff(); one = lambda b: b.astype(np.uint32) | 127 << 18
    for kind in cars.KIND:
        plate = {'plate': 'plate_w' if kind == 'hatch' else 'plate_k'}; K = cars.KIND[kind]
        for far, q in (('', 1.0), ('_far', 3.4)):
            c = cars.body(kind, q); by = {}
            for P, N, uv, F, m, b in c.out: by.setdefault(m, []).append((P, N, uv, F, b))
            for m, L in by.items():
                k = plate.get(m, m)
                if far and m in ('chrome', 'gap', 'rubber') and False: continue
                n = np.cumsum([0] + [len(a[0]) for a in L]); P, N, T = (np.concatenate([a[i] for a in L]) for i in range(3)); F = np.concatenate([a[3] + o for a, o in zip(L, n)]); B = np.concatenate([np.full(len(a[0]), a[4], np.uint32) for a in L])
                if m == 'plate': T = T * [.25, 1] + [.25 if kind == 'hatch' else .5 if kind == 'van' else 0, 0]
                add(G(P), G(N), T, F, F, one(B), M[k], 2 if m in ('glass', 'clear', 'redglass') else 0)
            model(kind + far, [(-1, (0, 0, 0), (0, 0, 0))] + [(0, (sg * K['track'], K['r'], x), (0, 0, 0)) for x in K['wheels'] for sg in (1, -1)])
        # who sits in it, on the right
        f = K['seats'][0]; y = .335 if kind != 'hatch' else .37; d = f + .68; o = np.array([-y, K['belt'] - .06, d - .26])
        who = dict(wagon=('female', 38, ['female_casualsuit01', 'shoes01'], 'bob01', BROWN, 'middleage_asian_female', 1.57), van=('male', 37, ['male_casualsuit01', 'shoes02'], 'short01', BLACK, 'middleage_asian_male', 1.72), hatch=('male', 46, ['male_casualsuit03', 'shoes01'], 'short02', BLACK, 'middleage_asian_male', 1.70))[kind]
        p = PP.person(who[0], who[1], who[2], who[3], tall=who[6]); X = seated(p, (-y, .42 + .235, f - .10), [o + [.155, .03, -.045], o + [-.155, .03, -.045]], [(-y + .13, .37, f + .62), (-y - .10, .37, f + .66)])
        for q in p['parts']:
            if q['kind'] in ('lash', 'brow') or q['kind'][:4] == 'shoe': continue
            W = q['W']; P = sum(W[:, b:b + 1] * (q['P'] @ R.T + t) for b, (R, t) in enumerate(X)); N = sum(W[:, b:b + 1] * (q['N'] @ R.T) for b, (R, t) in enumerate(X)); N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
            k = q['kind']; L = one(np.zeros(len(P)))
            tag = {'wagon': 'mother', 'van': 'worker', 'hatch': 'neighbour'}[kind]
            m = IX.get('skin_' + who[5]) if k == 'skin' else IX['eyes'] if k == 'eyes' else IX.get(f'{tag}_{k}', IX.get('as_' + k))
            if k == who[3]: m = mat(f'driver_{kind}', hair_in(f'driver_{kind}', k, who[4]), ra=.42, cut=True, two=True, res=1024)
            if m is None: m = cloth_mat('as', k, None)
            add(P, N, q['T'], q['F'], q['FT'], L, m, 1 if k == who[3] else 0)
        model('driver_' + kind, [(-1, (0, 0, 0), (0, 0, 0))])
        print(kind, [sum(c[1] for c in C if c[3] == len(M_) - k) // 3 for k in (3, 2, 1)], 'triangles: near, far, driver')


def write():
    avg = []
    for k in MATS:
        c = np.array([.5, .5, .5])
        if k['alb']: c = (np.asarray(Image.open(k['alb']).convert('RGB').resize((64, 64)), np.float64) / 255) ** 2.2; c = c.mean((0, 1))
        avg.append([list(c * k['tint']), 1.0])
    json.dump(dict(mats=MATS, avg=avg), open(f'{PW.W}/living.json', 'w'))
    B = [struct.pack('<4s5I', b'KLIV', 1, nv, ni, len(C), len(MATS)), struct.pack('<2I', len(M_), 0), np.concatenate(V).tobytes(), np.concatenate(I).tobytes()]
    B += [struct.pack('<4I', *c) for c in C]
    B += [PW.pack_mats(MATS, avg)]
    for n, b in M_:
        B.append(struct.pack('<24sI', n.encode(), len(b)))
        for up, h, t in b: B.append(struct.pack('<i3f3f', up, *h, *t))
    open(f'{PW.A}/living.kwld', 'wb').write(b''.join(B))
    print('points', nv, 'triangles', ni // 3, 'pieces', len(C), 'materials', len(MATS), 'MB', round(sum(map(len, B)) / 1e6, 1))


if __name__ == '__main__':
    folk()
    drive()
    write()
