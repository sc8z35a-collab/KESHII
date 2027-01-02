"""What makes a place look lived in: streaks, cracks, oil, moss, fallen leaves, small rubbish; cars and goods with real shapes."""
from kit import *


# ------------------------------------------------------------------------------------------------ pictures
def _noise(n, f, seed, oct=5):
    r = np.random.default_rng(seed)
    out, amp = np.zeros((n, n)), 0.0
    from PIL import Image
    for o in range(oct):
        k = max(2, int(f * 2 ** o))
        g = r.random((k, k)).astype(np.float32)
        g = np.pad(g, 1, mode='wrap')
        im = np.asarray(Image.fromarray(g).resize((int(n * (k + 2) / k), int(n * (k + 2) / k)), Image.BICUBIC))
        s = int(n / k)
        out += im[s:s + n, s:s + n][:n, :n] * .5 ** o
        amp += .5 ** o
    return out / amp


def grime_atlas():
    """Sixteen marks, each a factor by which whatever lies below is darkened."""
    p = OUT + '/grime.png'
    if os.path.exists(p):
        return p
    from PIL import Image
    N = 512
    y, x = np.mgrid[0:N, 0:N] / N
    A = np.ones((N * 4, N * 4, 3), np.float32)
    side = np.clip(np.minimum(x, 1 - x) / .08, 0, 1)
    edge = np.clip(np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) / .06, 0, 1)
    lk = np.asarray(Image.open(acg('Leaking005', 'Opacity')).convert('L').resize((2048, 2048)), np.float32) / 255
    si = np.asarray(Image.open(acg('SurfaceImperfections013', 'Opacity')).convert('L').resize((N, N)), np.float32) / 255
    sc = np.asarray(Image.open(acg('Scratches003', 'Opacity')).convert('L').resize((N, N)), np.float32) / 255

    def put(i, d, col=(1, 1, 1)):          # d: 0 nothing .. 1 full; col: the factor at full strength
        d = np.clip(d, 0, 1)[..., None]
        A[(i // 4) * N:(i // 4) * N + N, (i % 4) * N:(i % 4) * N + N] = 1 - d * (1 - np.array(col, np.float32))
    for i in range(4):
        s = lk[0:1500, i * 500:i * 500 + 512]
        s = np.asarray(Image.fromarray(s).resize((N, N)))
        put(i, s * 1.5 * side * np.clip(y / .01, 0, 1) * (.75 + .5 * _noise(N, 3, 50 + i)), (.30, .28, .24) if i < 3 else (.42, .24, .12))
    r = np.hypot(x - .5, y - .5) * 2
    n = _noise(N, 3, 1)
    put(4, np.clip((.78 + .5 * (n - .5) - r) * 3.0, 0, 1) * (.55 + .6 * _noise(N, 9, 2)) * edge, (.20, .19, .18))
    q = np.zeros((N, N))
    g = np.random.default_rng(4)
    for _ in range(46):
        cx, cy, rr = g.uniform(.1, .9), g.uniform(.1, .9), g.uniform(.006, .045) * g.random()
        q = np.maximum(q, np.clip((rr - np.hypot(x - cx, y - cy)) / .006 + .5, 0, 1) * g.uniform(.4, 1))
    put(5, q, (.25, .24, .23))

    def crack(seed, n, web):
        from PIL import ImageDraw, ImageFilter
        im = Image.new('L', (N * 2, N * 2), 0)
        d = ImageDraw.Draw(im)
        g = random.Random(seed)

        def walk(px, py, a, L, w):
            while L > 0 and 20 < px < 2 * N - 20 and 20 < py < 2 * N - 20:
                s = g.uniform(8, 26)
                a += g.gauss(0, .42)
                qx, qy = px + math.cos(a) * s, py + math.sin(a) * s
                d.line((px, py, qx, qy), int(150 + 100 * g.random()), max(1, int(w * g.uniform(.6, 1.4))))
                if g.random() < (.16 if web else .05) and w > 1.2:
                    walk(qx, qy, a + g.choice((-1, 1)) * g.uniform(.6, 1.5), L * .5, w * .6)
                px, py, L = qx, qy, L - s
        for k in range(n):
            walk(g.uniform(.1, .9) * N * 2, g.uniform(.1, .9) * N * 2, g.uniform(0, 6.28), g.uniform(500, 1500), 4 if not web else 3)
        return np.asarray(im.filter(ImageFilter.GaussianBlur(.8)).resize((N, N), Image.LANCZOS), np.float32) / 255
    c = crack(3, 3, False)
    put(6, (c * 1.5 + _blur(c, 5) * 1.6) * edge, (.12, .11, .10))
    c = crack(8, 26, True)
    put(7, (c * 1.5 + _blur(c, 4) * 1.2) * edge * np.clip((1.05 - r) * 3, 0, 1), (.14, .13, .12))
    foot = np.clip((y - .25 - .45 * _noise(N, 5, 11)) / .5, 0, 1)
    put(8, foot * (.6 + .7 * _noise(N, 14, 12)) * side, (.34, .30, .25))
    foot = np.clip((y - .42 - .5 * _noise(N, 6, 21)) / .32, 0, 1)
    put(9, foot * (.6 + .8 * _noise(N, 18, 22)) * side, (.22, .30, .11))
    b = np.clip(1 - np.abs(x - .24) / .10, 0, 1) ** .5 + np.clip(1 - np.abs(x - .76) / .10, 0, 1) ** .5
    put(10, b * (.25 + .8 * _noise(N, 24, 31)) * np.clip(np.minimum(y, 1 - y) / .25, 0, 1) * (.8 + .4 * np.sin(y * 260)), (.40, .40, .41))
    inn = np.clip(np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) / .012, 0, 1)
    rim = np.exp(-((np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)) - .03) / .012) ** 2)
    put(11, inn * (.38 + .25 * _noise(N, 30, 41)) + rim * .9, (.34, .34, .36))
    s = lk[300:1800, 900:1412]
    put(12, np.asarray(Image.fromarray(s).resize((N, N))) * 1.7 * side * np.clip(y / .01, 0, 1), (.50, .25, .09))
    put(13, np.clip(sc * 1.6, 0, 1) * edge, (.45, .43, .40))
    put(14, np.clip(si * 1.6 - .1, 0, 1) * edge * .8, (.50, .47, .42))
    n = _noise(N, 4, 61)
    put(15, np.clip((n - .46) * 4, 0, 1) * np.clip((1 - r) * 2.5, 0, 1) * (.6 + .5 * _noise(N, 16, 62)), (.55, .53, .49))
    Image.fromarray((np.clip(lin2s(A), 0, 1) * 255 + .5).astype('uint8')).save(p)
    return p


def _blur(a, r):
    from PIL import Image, ImageFilter
    return np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype('uint8')).filter(ImageFilter.GaussianBlur(r)), np.float32) / 255


def lin2s(a):
    return np.where(a <= .0031308, a * 12.92, 1.055 * np.clip(a, 0, 1) ** (1 / 2.4) - .055)


LEAK, OIL, SPOTS, CRACK, WEB, FOOT, MOSS, TYRE, PATCH, RUST, SCUFF, SMUDGE, BLOTCH = 0, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15


def mark(cell, sx, sy, loc, rot=(0, 0, 0), flip=False):
    """A mark lying on a surface; rot as for a quad (x to the right, y up the picture)."""
    m = mat('wd_grime', img=grime_atlas(), res=2048, lit=False, mul=True)
    u0, v1 = (cell % 4) / 4, 1 - (cell // 4) / 4
    a, b = (u0 + .25, u0) if flip else (u0, u0 + .25)
    o = quad('mark', sx, sy, loc, m, rot, uv=(a, v1 - .25, b, v1))
    o['nolm'] = 1
    return o


def leak(w, h, loc, yaw=0, rust=False, seed=0):
    """A streak that starts at `loc` and runs down a wall that looks along -y turned by yaw."""
    a = math.radians(yaw)
    return mark(RUST if rust else seed % 3, w, h, (loc[0] + .0035 * math.sin(a), loc[1] - .0035 * math.cos(a), loc[2] - h / 2), (90, 0, yaw), seed & 4)


def foot(p, q, h, z, moss=False, off=.004, seed=0):
    """Dirt along the lower edge of a wall from p to q; it looks to the right of that direction."""
    a, b = Vector((*p, 0)), Vector((*q, 0))
    L = (b - a).length
    n = max(1, round(L / 1.6))
    d = (b - a) / L
    yaw = math.degrees(math.atan2(d.y, d.x))
    for i in range(n):
        c = a + d * ((i + .5) * L / n) + Vector((d.y, -d.x, 0)) * off
        mark(MOSS if moss and (i + seed) % 3 == 0 else FOOT, L / n * 1.08, h * (1 + .35 * math.sin(i * 2.1 + seed)), (c.x, c.y, z + h * .5), (90, 0, yaw), (i + seed) % 2)


def litter_mats():
    out = []
    for i, (s, t) in enumerate((('Leaf002', (1.5, .85, .30)), ('Leaf003', (1.05, .62, .28)), ('Leaf003', (1.35, 1.05, .35)))):
        out.append(mat('wd_leaf%d' % i, s, tint=t, ra=.1, cut=True, two=True, lit=False, res=256))
    return out


def fallen(area, n, z, seed, size=(.05, .10)):
    """Leaves on the ground, slightly curled."""
    r = random.Random(seed)
    ms = litter_mats()
    for k, m in enumerate(ms):
        V, F, U = [], [], []
        for _ in range(n // 3):
            x, y = r.uniform(area[0], area[1]), r.uniform(area[2], area[3])
            a, s = r.uniform(0, 6.28), r.uniform(*size)
            c, d = math.cos(a) * s / 2, math.sin(a) * s / 2
            i = len(V)
            t = [r.uniform(.001, .016) for _ in range(4)]
            V += [(x - c + d * .55, y - d - c * .55, z + t[0]), (x + c * 0 + d * .55, y + d * 0 - c * .55, z + .001), (x + c + d * .55, y + d - c * .55, z + t[1]),
                  (x - c - d * .55, y - d + c * .55, z + t[2]), (x - d * .55, y + c * .55, z + .001), (x + c - d * .55, y + d + c * .55, z + t[3])]
            F += [(i, i + 1, i + 4, i + 3), (i + 1, i + 2, i + 5, i + 4)]
            h = r.choice((0, .5))
            q = lambda a_, b_: (h + b_ * .5, a_)
            U += [q(0, 0), q(.5, 0), q(.5, 1), q(0, 1), q(.5, 0), q(1, 0), q(1, 1), q(.5, 1)]
        mesh('fallen', V, F, m, U, nolm=True)


def rubbish(places, seed, z):
    r = random.Random(seed)
    cols = [(.75, .10, .08), (.10, .28, .55), (.72, .72, .70), (.10, .42, .22), (.80, .55, .10)]
    for x, y in places:
        k = r.randrange(4)
        a = r.uniform(0, 360)
        if k == 0:
            cyl('can', .033, .115, (x, y, z + .033), plain('wd_can%d' % r.randrange(5), r.choice(cols), .3, .6), (90, 0, a), 12, bevel=.003)
        elif k == 1:
            lathe('cup', [(0, .001), (.028, .001), (.040, .095), (.037, .095), (.026, .006), (0, .006)], (x, y, z), plain('wd_cup', (.80, .79, .75), .55), 14, 40, rot=(90, 0, a))
        elif k == 2:
            lathe('pet', [(0, 0), (.030, .003), (.033, .02), (.033, .13), (.026, .165), (.013, .19), (.013, .21), (0, .21)], (x, y, z + .033), plain('wd_pet', (.55, .66, .68), .08), 12, 50, rot=(90, 0, a))
        else:
            box('wrap', (.09, .13, .010), (x, y, z + .006), plain('wd_wrap%d' % r.randrange(5), r.choice(cols), .4), 0, (r.uniform(-6, 6), r.uniform(-6, 6), a), solid=False)


# ------------------------------------------------------------------------------------------------ goods
def bottles_picture():
    """Eight bottles and cans, seen from the front: cap, drink, label."""
    p = OUT + '/bottles.png'
    if not os.path.exists(p):
        from PIL import Image, ImageDraw, ImageFilter
        im = Image.new('RGB', (1024, 256))
        d = ImageDraw.Draw(im)
        r = random.Random(12)
        for i, (liq, lab, cap) in enumerate((((196, 150, 66), (38, 118, 62), (240, 240, 236)), ((58, 26, 14), (188, 24, 26), (190, 26, 28)), ((206, 224, 228), (40, 110, 190), (236, 240, 244)), ((214, 176, 92), (236, 190, 40), (236, 130, 30)),
                                             ((226, 214, 190), (240, 236, 226), (60, 90, 170)), ((60, 34, 22), (96, 58, 34), (30, 28, 28)), ((236, 150, 40), (232, 110, 28), (244, 244, 240)), ((130, 160, 70), (236, 238, 226), (60, 140, 60)))):
            x = i * 128
            d.rectangle((x, 0, x + 128, 256), liq)
            for k in range(256):                 # the drink is darker toward the bottom
                f = 1.06 - .24 * k / 256
                d.line((x, k, x + 128, k), tuple(int(min(255, c * f)) for c in liq))
            d.rectangle((x, 0, x + 128, 22), cap)
            for k in range(0, 128, 6):
                d.line((x + k, 0, x + k, 22), tuple(int(c * .8) for c in cap))
            d.rectangle((x, 100, x + 128, 196), lab)
            d.rectangle((x, 100, x + 128, 106), tuple(int(c * .6) for c in lab))
            d.rectangle((x, 190, x + 128, 196), tuple(int(c * .6) for c in lab))
            q = (244, 244, 238) if sum(lab) < 480 else tuple(int(c * .45) for c in liq)
            if i % 4 == 0:
                d.ellipse((x + 38, 116, x + 90, 168), q)
                d.polygon([(x + 64, 122), (x + 84, 146), (x + 64, 164), (x + 46, 146)], lab)
            elif i % 4 == 1:
                d.polygon([(x + 8, 160), (x + 60, 118), (x + 120, 128), (x + 120, 146), (x + 62, 138), (x + 8, 178)], q)
            elif i % 4 == 2:
                for k in range(3):
                    d.arc((x + 20, 116 + k * 14, x + 108, 176 + k * 14), 200, 340, q, 7)
            else:
                d.ellipse((x + 40, 114, x + 88, 162), q)
                for k in range(8):
                    a = k * math.pi / 4
                    d.line((x + 64 + 28 * math.cos(a), 138 + 28 * math.sin(a), x + 64 + 38 * math.cos(a), 138 + 38 * math.sin(a)), q, 5)
            for k in range(3):
                d.line((x + 30, 174 + k * 6, x + 30 + r.randint(40, 68), 174 + k * 6), q, 2)
            d.line((x + 18, 30, x + 18, 250), tuple(min(255, c + 60) for c in liq), 4)
        im.filter(ImageFilter.GaussianBlur(.6)).save(p)
    return p


def packs_picture():
    """Thirty-two fronts of packets, as a printer would make them."""
    p = OUT + '/packs.png'
    if not os.path.exists(p):
        from PIL import Image, ImageDraw, ImageFilter
        W, H = 128, 256
        im = Image.new('RGB', (W * 16, H * 2))
        r = random.Random(31)
        base = [(206, 32, 30), (236, 176, 28), (24, 92, 168), (30, 128, 74), (236, 232, 222), (92, 48, 26), (232, 112, 32), (118, 52, 128), (240, 214, 150), (30, 34, 40), (214, 120, 140), (120, 180, 200)]
        for i in range(32):
            x, y = (i % 16) * W, (i // 16) * H
            b = base[(i * 5) % 12]
            t = Image.new('RGB', (W, H), b)
            d = ImageDraw.Draw(t)
            for k in range(H):
                f = 1.12 - .30 * abs(k / H - .4)
                d.line((0, k, W, k), tuple(int(min(255, c * f)) for c in b))
            c2 = base[(i * 7 + 3) % 12]
            k = i % 5
            if k == 0:
                d.polygon([(0, 90), (W, 40), (W, 150), (0, 190)], c2)
            elif k == 1:
                d.ellipse((-20, 110, W + 20, H + 90), c2)
            elif k == 2:
                d.rectangle((0, 60, W, 128), c2)
            elif k == 3:
                for a in range(12):
                    g = a * math.pi / 6
                    d.polygon([(64, 150), (64 + 160 * math.cos(g), 150 + 160 * math.sin(g)), (64 + 160 * math.cos(g + .26), 150 + 160 * math.sin(g + .26))], c2)
            else:
                d.rectangle((0, 170, W, H), c2)
            # what is inside, more or less
            fd = r.choice(((226, 160, 70), (120, 66, 30), (240, 226, 190), (196, 60, 40), (150, 176, 60)))
            for _ in range(r.randint(4, 9)):
                cx, cy, s = r.randint(24, 104), r.randint(140, 214), r.randint(12, 26)
                d.ellipse((cx - s, cy - s * .7, cx + s, cy + s * .7), tuple(int(c * .55) for c in fd))
                d.ellipse((cx - s + 2, cy - s * .7, cx + s - 3, cy + s * .7 - 4), fd)
                d.ellipse((cx - s * .5, cy - s * .5, cx, cy - s * .15), tuple(min(255, c + 40) for c in fd))
            q = (250, 248, 240) if sum(b) < 420 else (40, 30, 34)
            for a in range(r.randint(2, 4)):         # the name: strokes, no letters
                gx = 18 + a * 26
                d.line((gx, 30, gx + 14, 30, gx + 14, 62), q, 7)
                d.line((gx + 2, 46, gx + 18, 46), q, 6)
            d.rectangle((8, 236, 40, 250), (248, 248, 244))
            for a in range(10):
                d.line((10 + a * 3, 238, 10 + a * 3, 248), (20, 20, 20), 1 + a % 2)
            d.rectangle((0, 0, W, 5), tuple(int(c * .7) for c in b))
            d.rectangle((0, H - 4, W, H), tuple(int(c * .6) for c in b))
            im.paste(t, (x, y))
        im.filter(ImageFilter.GaussianBlur(.5)).save(p)
    return p


def bottle_row(x0, x1, y, z, seed, h=.205, r_=.032, gap=.074, face=-1, m=None, seg=4):
    """Bottles side by side along x; only their front halves are built. face: which way they look along y."""
    m = m or mat('wd_bottle', img=bottles_picture(), ra=.10, res=1024)
    g = random.Random(seed)
    prof = [(1.0, .0), (1.0, .58), (.94, .70), (.44, .86), (.40, .90), (.46, .905), (.46, 1.0)] if seg > 3 else [(1.0, .0), (1.0, .64), (.44, .86), (.46, 1.0)]
    n = int((x1 - x0) / gap)
    V, F, U = [], [], []
    k, q1 = g.randrange(8), seg + 1
    for i in range(n):
        if g.random() < .30:
            k = g.randrange(8)
        cx = x0 + (i + .5) * (x1 - x0) / n
        s = g.uniform(.94, 1.04)
        b = len(V)
        for rr, hh in prof:
            for a in range(q1):
                t = math.pi * a / seg
                V.append((cx - math.cos(t) * r_ * rr, y + face * math.sin(t) * r_ * rr, z + hh * h * s))
        for j in range(len(prof) - 1):
            for a in range(seg):
                q = [b + j * q1 + a, b + j * q1 + a + 1, b + (j + 1) * q1 + a + 1, b + (j + 1) * q1 + a]
                w = [(a / seg, prof[j][1]), ((a + 1) / seg, prof[j][1]), ((a + 1) / seg, prof[j + 1][1]), (a / seg, prof[j + 1][1])]
                if face > 0:
                    q, w = q[::-1], w[::-1]
                F.append(tuple(q))
                U += [((k + .04 + .92 * (u if face < 0 else 1 - u)) / 8, .004 + .99 * v) for u, v in w]
        i0 = b + (len(prof) - 1) * q1
        F.append(tuple(range(i0, i0 + q1)) if face < 0 else tuple(range(i0 + seg, i0 - 1, -1)))
        U += [((k + .5) / 8, .97)] * q1
    return mesh('bottles', V, F, m, U, 50, nolm=True)


def pack_row(x0, x1, y, z, seed, hmax=.26, face=-1, depth=.16):
    """Packets side by side on a shelf."""
    m = mat('wd_packs', img=packs_picture(), ra=.32, res=2048)
    g = random.Random(seed)
    V, F, U = [], [], []
    x = x0
    while x < x1 - .05:
        k, w, h, n = g.randrange(32), g.uniform(.07, .17), g.uniform(.12, hmax), g.randint(2, 6)
        for _ in range(n):
            if x + w > x1:
                break
            dy, ww = g.uniform(0, .025), w * .96
            b = len(V)
            yf, yb = y + face * -dy, y - face * depth
            a0, a1 = (x, x + ww) if face < 0 else (x + ww, x)
            V += [(a0, yf, z), (a1, yf, z), (a1, yf, z + h), (a0, yf, z + h), (a0, yb, z), (a1, yb, z), (a1, yb, z + h), (a0, yb, z + h)]
            u0, v0 = (k % 16) / 16, .5 - .5 * (k // 16)
            q = lambda u, v: (u0 + (.03 + .94 * u) / 16, v0 + (.01 + .98 * v) * .5)
            F += [(b, b + 1, b + 2, b + 3), (b + 3, b + 2, b + 6, b + 7), (b + 1, b + 5, b + 6, b + 2), (b + 4, b, b + 3, b + 7)]
            U += [q(0, 0), q(1, 0), q(1, 1), q(0, 1), q(0, .97), q(1, .97), q(1, 1), q(0, 1), q(.98, 0), q(1, 0), q(1, 1), q(.98, 1), q(0, 0), q(.02, 0), q(.02, 1), q(0, 1)]
            x += w
        x += g.uniform(.0, .03)
    return mesh('packs', V, F, m, U, nolm=True)


def tag_picture():
    def f(d, im):
        r = random.Random(4)
        from PIL import ImageFont
        d.rectangle((0, 0, 512, 32), (236, 236, 232))
        for i in range(8):
            x = i * 64 + r.randint(2, 14)
            d.rectangle((x, 4, x + 42, 28), (250, 250, 246), (170, 170, 168))
            d.text((x + 5, 8), str(r.choice((98, 108, 118, 128, 138, 148, 158, 178, 198, 248))), (190, 20, 24), font=ImageFont.load_default(18))
    return picture(OUT + '/tags.png', 512, 32, f)


def gondola(A, u0, u1, v, seed, sides=(-1, 1), levels=(.12, .44, .76, 1.08), h=1.36, depth=.42):
    """A shelf unit with goods on it along u, open on the given sides (-1 looks to -v)."""
    c, L = (u0 + u1) / 2, u1 - u0
    board = plain('wd_shelf', (.74, .74, .72), .35)
    tags = mat('wd_tags', img=tag_picture(), ra=.4, res=512)
    two = len(sides) > 1
    dd = depth * 2 if two else depth
    vm = v if two else v + sides[0] * depth / 2
    A.box('gd_back', (L, .03, h), (c, v, h / 2), board, solid=False)
    A.box('gd_foot', (L, dd - .04, .10), (c, vm, .05), plain('wd_foot', (.10, .10, .11), .5), solid=False)
    for s in (-1, 1):
        A.box('gd_end', (.03, dd, h), (c + s * L / 2, vm, h / 2), board, .004, solid=False)
    for s in sides:
        for j, w in enumerate(levels):
            A.box('gd_b', (L, depth - .01, .022), (c, v + s * depth / 2, w - .012), board, solid=False)
            A.quad('gd_t', L, .035, (c, v + s * (depth + .0015), w - .018), tags, (90, 0, 0 if s < 0 else 180), uv=(0, 0, L / .75, 1))
            place(pack_row(u0 + .03, u1 - .03, s * (depth - .02), 0, seed * 17 + j * 3 + (s > 0), .27 if j < len(levels) - 1 else .22, s), A, 0, v, w)
    A.block((c, vm, h / 2), (L, dd, h), 'metal', 'gondola')


# ------------------------------------------------------------------------------------------------ cars
CARS = dict(
    van=dict(x=[-1.70, -1.67, -1.58, -1.47, -1.38, -1.00, -.93, -.86, -.10, -.02, .06, .96, 1.03, 1.10, 1.50, 1.58, 1.66, 1.70],
             top=[.66, .80, .93, .99, 1.03, 1.70, 1.76, 1.79, 1.84, 1.845, 1.85, 1.86, 1.86, 1.86, 1.84, 1.82, 1.72, 1.45], w=[.62, .69, .725, .735, .74, .74, .74, .74, .74, .74, .74, .74, .74, .74, .735, .73, .715, .69],
             belt=(1.00, 1.62), glass=[(7, 8), (10, 11), (13, 14)], shield=(4, 5), wheels=(-1.12, 1.10), r=.27, seams=(-.90, -.06, 1.06), rear=(1.12, 1.60)),
    hatch=dict(x=[-1.72, -1.69, -1.60, -1.30, -1.02, -.93, -.24, -.16, -.08, .16, .24, .32, .98, 1.06, 1.14, 1.42, 1.60, 1.70],
               top=[.52, .66, .78, .89, .95, .98, 1.45, 1.485, 1.505, 1.53, 1.535, 1.535, 1.50, 1.49, 1.47, 1.34, 1.05, .86], w=[.60, .68, .73, .755, .76, .76, .76, .76, .76, .76, .76, .76, .76, .755, .75, .745, .725, .69],
               belt=(.96, 1.36), glass=[(8, 9), (11, 12)], shield=(5, 6), wheels=(-1.12, 1.08), r=.28, seams=(-.55, .20, 1.02), rear=(1.02, 1.30)))


def car(A, M, col, kind='van', seed=0):
    """A small car, nose to -u: one skin from nose to tail, panes flush in it, wheels in their arches."""
    K = CARS[kind]
    paint = plain('paint_%02d%02d%02d' % tuple(int(c * 99) for c in col), col, .16)
    X, T, Wd, (b0, b1) = K['x'], K['top'], K['w'], K['belt']
    z0 = .30
    V, F, mi = [], [], []
    ring = 10
    for x, t, w in zip(X, T, Wd):
        lev = [z0, z0, z0 + .05, .52, b0 - .02, b0, b1, t - .07, t - .015, t]
        y = [0, w - .10, w - .02, w, w, w - .004, w - .075, w - .10, w - .17, 0]
        zz = []
        for i, l in enumerate(lev):
            top = t - .07 * (1 - (i - 2) / 6) * .5 if 2 < i < 7 else t
            zz.append(min(l, top, t if i > 7 else t - .002 * (9 - i)))
        for i in range(ring):
            V.append((x, -y[i], zz[i]))
        for i in range(ring - 2, 0, -1):
            V.append((x, y[i], zz[i]))
    n = ring * 2 - 2
    for s in range(len(X) - 1):
        for k in range(n):
            a, b = s * n + k, s * n + (k + 1) % n
            F.append((a, a + n, b + n, b))
            side = k == 5 or k == n - 6
            roof = k in (7, 8, 9, 10)
            g = (side and any(p <= s < q for p, q in K['glass'])) or (roof and K['shield'][0] <= s < K['shield'][1] and k in (8, 9))
            mi.append(1 if g else 0)
    F.append(tuple(range(n - 1, -1, -1)))
    F.append(tuple(range((len(X) - 1) * n, len(X) * n)))
    mi += [0, 0]
    o = A.mesh('car', V, F, paint, None, 38, mats=[paint, M['glassd']])
    for p, m in zip(o.data.polygons, mi):
        p.material_index = m
    rg = random.Random(seed)
    w = max(Wd)
    r = K['r']
    for s in (-1, 1):
        for u in K['wheels']:
            A.cyl('arch', r + .055, .012, (u, s * (w - .004), r + .03), M['black'], (90, 0, 0), 24)
            A.cyl('tyre', r, .17, (u, s * (w - .078), r), M['tyre'], (90, 0, 0), 24, bevel=.022)
            A.cyl('hub', r * .62, .172, (u, s * (w - .076), r), M['galv'], (90, 0, 0), 20, bevel=.012)
            A.cyl('hub2', r * .20, .182, (u, s * (w - .076), r), M['dark'], (90, 0, 0), 12, bevel=.004)
            for k in range(6):
                g = k * math.pi / 3
                A.cyl('hubh', r * .085, .1745, (u + math.cos(g) * r * .40, s * (w - .076), r + math.sin(g) * r * .40), M['black'], (90, 0, 0), 8, bevel=0)
        for u in K['seams']:
            A.tube('seam', [(u, s * (w + .0005), .40), (u, s * (w + .0005), b0 - .02), (u + .01, s * (w - .072), b1), (u + .02, s * (w - .098), b1 + .06)], .0035, M['black'], 4, bez=False)
        A.tube('seam', [(K['wheels'][0] + .40, s * (w + .0005), .40), (K['wheels'][1] - .38, s * (w + .0005), .40)], .0035, M['black'], 4, bez=False)
        for u in K['seams'][1:]:
            A.box('car_h', (.13, .022, .028), (u - .12, s * (w + .008), b0 - .10), M['galv'], .008, solid=False)
        f = K['x'][K['shield'][0]]
        A.box('car_m', (.09, .17, .13), (f + .22, s * (w + .09), b0 + .09), paint, .035, solid=False)
        A.box('car_mg', (.004, .14, .10), (f + .266, s * (w + .09), b0 + .09), M['glassd'], 0, solid=False)
        A.box('lamp_f', (.06, .24, .15), (X[1] + .015, s * (Wd[2] - .15), T[1] - .10), M['lens'], .03, (0, 12, 0), solid=False)
        A.box('lamp_r', (.05, .10, .36 if kind == 'van' else .20), (X[-2] + .02, s * (Wd[-2] - .055), .95), M['lamp_red'], .02, solid=False)
        A.box('side_g', (.30, .02, .05), (0, s * (w - .02), .31), M['dark'], 0, solid=False)
    A.box('grill', (.03, .62, .075), (X[0] - .003, 0, .52), M['black'], .008, solid=False)
    A.box('bump_g', (.03, .90, .09), (X[0] + .004, 0, .385), M['black'], .01, solid=False)
    A.box('bump_r', (.03, 1.0, .06), (X[-1] + .002, 0, .40), M['black'], .01, solid=False)
    for u, q in ((X[0] - .014, 1), (X[-1] + .014, -1)):
        A.quad('plate', .33, .165, (u, 0, .455 if q > 0 else .62), M['plates'], (90, 0, -90 * q), uv=(.25 * (seed % 4), 0, .25 * (seed % 4) + .25, 1))
    a, b = K['rear']
    k = len(X) - 2
    A.box('car_rw', (.03, 1.16, b - a), (X[-2] + (.02 if kind == 'van' else -.14), 0, (a + b) / 2), M['glassd'], .008, (0, 0 if kind == 'van' else -38, 0), solid=False)
    f0, f1 = K['shield']
    for v in (-.30, .18):
        A.tube('wiper', [(X[f0] + .02, v, T[f0] + .012), (X[f0] + .14, v + .42, T[f0] + .012 + .14 * (T[f1] - T[f0]) / (X[f1] - X[f0]))], .006, M['black'], 5, bez=False)
    # what shows through the panes: seats and a wheel, dark
    for u in (X[f1] + .35, .62):
        for v in (-.34, .34):
            A.box('seat', (.12, .46, .62), (u, v, b0 - .05), M['dark'], .05, (0, 12, 0), solid=False)
    A.block((0, 0, .95 if kind == 'van' else .8), (3.44, w * 2, 1.78 if kind == 'van' else 1.45), 'metal', 'car')


def plates_picture():
    """Number plates: digits only."""
    def f(d, im):
        from PIL import ImageFont
        for i, (a, b) in enumerate((('58', '27-41'), ('50', '83-06'), ('33', '19-75'), ('48', '60-12'))):
            x = i * 256
            d.rectangle((x, 0, x + 255, 127), (196, 176, 40) if i % 2 == 0 else (236, 238, 234))
            d.rounded_rectangle((x + 4, 4, x + 251, 123), 10, outline=(60, 60, 58), width=3)
            c = (22, 22, 24) if i % 2 == 0 else (24, 92, 58)
            d.text((x + 104, 8), a, c, font=ImageFont.load_default(34))
            d.text((x + 44, 42), b, c, font=ImageFont.load_default(72))
            for q in (24, 232):
                d.ellipse((x + q - 5, 12, x + q + 5, 22), (150, 150, 150))
    return picture(OUT + '/plates.png', 1024, 128, f)


def place(o, A, u=0.0, v=0.0, w=0.0):
    """Moves something modelled round the origin into a frame."""
    o.location, o.rotation_euler = A.p(u, v, w), (0, 0, math.radians(A.yaw))
    return o


def heap(A, u, v, w, sx, sy, r, col, seed, n=None, name='fruit'):
    """Round fruit heaped in a crate."""
    g = random.Random(seed)
    m = mat('wd_%s' % name, 'Rubber004', scale=6, tint=col, ra=-.15, nstr=.5) if False else plain('wd_%s' % name, col, .42)
    V, F = [], []
    nx, ny = int(sx / (r * 2)), int(sy / (r * 2))
    for lv in range(2):
        for i in range(nx - lv):
            for j in range(ny - lv):
                c = (-(nx - lv - 1) * r + i * 2 * r + g.uniform(-.1, .1) * r, -(ny - lv - 1) * r + j * 2 * r + g.uniform(-.1, .1) * r, r + lv * r * 1.45)
                b = len(V)
                for a, z in ((0, 1.0),):
                    V.append((c[0], c[1], c[2] + r * .92))
                for ph_ in (.55, 1.15, 1.75):
                    for k in range(8):
                        t = k * math.pi / 4 + ph_
                        V.append((c[0] + r * math.sin(ph_) * math.cos(t), c[1] + r * math.sin(ph_) * math.sin(t), c[2] + r * math.cos(ph_) * .92))
                F += [(b, b + 1 + k, b + 1 + (k + 1) % 8) for k in range(8)]
                for q in range(2):
                    F += [(b + 1 + q * 8 + k, b + 9 + q * 8 + k, b + 9 + q * 8 + (k + 1) % 8, b + 1 + q * 8 + (k + 1) % 8) for k in range(8)]
    return place(mesh('heap', V, F, m, None, 70, nolm=True), A, u, v, w)


def car_mats(M):
    M['plates'] = mat('wd_plates', img=plates_picture(), ra=.35, res=512)
    M['lens'] = plain('wd_lens', (.80, .82, .84), .06, .25)
    M['lamp_red'] = plain('wd_lampred', (.50, .02, .02), .10)
