"""Procedural textures: vinyl grain normal map and the 20 original sleeve prints."""
import os, sys
import shutil
import numpy as np
from scipy.ndimage import gaussian_filter
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lib'))
from texio import write_tex

A = os.environ.get('KESHII_ASSETS', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets'))
rs = np.random.RandomState(7)


def detail():
    n = 512
    h = np.zeros((n, n), np.float32)
    for s, a in ((0.8, 0.35), (1.8, 0.6), (5, 0.9), (14, 1.2)):
        x = gaussian_filter(rs.randn(n, n), s, mode='wrap')
        h += a * x / x.std() * min(1.0, s / 3)
    # a few scratches and pits
    img = Image.new('L', (n * 2, n * 2), 0)
    d = ImageDraw.Draw(img)
    for _ in range(26):
        x, y, a, l = rs.rand() * n * 2, rs.rand() * n * 2, rs.rand() * np.pi, 40 + rs.rand() * 180
        for ox in (-2 * n, 0, 2 * n):
            for oy in (-2 * n, 0, 2 * n):
                d.line([x + ox, y + oy, x + ox + np.cos(a) * l, y + oy + np.sin(a) * l], fill=int(60 + rs.rand() * 130), width=1)
    h -= np.asarray(img.resize((n, n), Image.LANCZOS), np.float32) / 255 * 5
    gx = np.roll(h, -1, 1) - np.roll(h, 1, 1)
    gy = np.roll(h, -1, 0) - np.roll(h, 1, 0)
    k = 0.35
    l = np.sqrt((gx * k) ** 2 + (gy * k) ** 2 + 1)
    nm = np.stack([-gx * k / l, -gy * k / l], -1) * 0.5 + 0.5
    write_tex(f'{A}/detail.ktex', nm, 'bc5')


def wear():
    """What handling leaves on vinyl, 44 mm square and seamless. r: graphite rubbed in, g: grease of fingertips with its ridges,
    b: scratches (how deep; the shallow ones only show on a body that has been through a lot), a: 0.5 nothing, more: crumbs, less: lint."""
    r = np.random.RandomState(21)
    n, mm = 1024, 44.0
    px = n / mm
    yy, xx = np.mgrid[0:n, 0:n].astype(np.float32) / px

    def field(s, seed=None):
        x = gaussian_filter(r.randn(n, n).astype(np.float32), s * px, mode='wrap')
        return x / x.std()

    def near(cx, cy):                                  # offsets to a point, the short way round
        return (xx - cx + mm / 2) % mm - mm / 2, (yy - cy + mm / 2) % mm - mm / 2
    # graphite: patches, each rubbed its own way
    lead = np.zeros((n, n), np.float32)
    fine = r.randn(n, n).astype(np.float32)
    for k in range(4):
        a = r.rand() * np.pi
        st = np.fft.rfft2(fine if k == 0 else np.roll(fine, (137 * k, 311 * k), (0, 1)))
        fy, fx = np.fft.fftfreq(n)[:, None], np.fft.rfftfreq(n)[None, :]
        u, v = np.cos(a) * fx + np.sin(a) * fy, np.cos(a) * fy - np.sin(a) * fx
        s = np.fft.irfft2(st * np.exp(-(u * 2.2 * px) ** 2 * 6 - (v * 0.13 * px) ** 2 * 6), s=(n, n)).astype(np.float32)
        s = np.clip(0.55 + 0.30 * s / s.std(), 0, 1)
        lead = np.maximum(lead, s * np.clip(field(3.2) * 1.1 + 0.25 * field(0.5) - 0.75, 0, 1))
    # prints: ridges in arches over the ball of the finger, broken by pores
    grease = np.zeros((n, n), np.float32)
    warp, blot, pores = field(1.6), field(0.9), field(0.09)
    for cx, cy in ((6, 8), (20, 5), (35, 11), (11, 24), (28, 22), (41, 30), (18, 38), (33, 39), (5, 40)):
        dx, dy = near(cx + r.rand() * 2, cy + r.rand() * 2)
        a = r.rand() * 2 * np.pi
        qx, qy = np.cos(a) * dx + np.sin(a) * dy, np.cos(a) * dy - np.sin(a) * dx
        m = np.clip((1.05 - np.sqrt((qx / 4.1) ** 2 + (qy / 5.6) ** 2) + 0.10 * blot) / 0.35, 0, 1)
        lean = r.rand() - 0.5
        arch = qy + (2.8 * np.exp(-(qx - 1.6 * lean) ** 2 / 5) - 0.05 * qx * qx) / (1 + np.exp(-(qy + 2.5) * 1.6)) + 0.13 * warp + 0.35 * lean * qx
        ridge = np.clip(0.5 + 0.9 * np.sin(arch * 2 * np.pi / 0.50), 0, 1) * np.clip(1.1 + 0.5 * pores, 0, 1)
        press = 0.55 + 0.45 * r.rand()
        grease = np.maximum(grease, m * press * (0.25 + 0.75 * ridge * np.clip(0.85 + 0.35 * blot, 0.2, 1)))
    # scratches: hair thin, hardly bent, thinning out at both ends
    scratch = np.zeros((n, n), np.float32)
    big = 2
    for k in range(120):
        im = Image.new('L', (n * big, n * big), 0) if k % 12 == 0 else im
        d = ImageDraw.Draw(im)
        x, y, a, l = r.rand() * mm, r.rand() * mm, r.rand() * np.pi, 3 + 17 * r.rand() ** 2
        deep, bend, w = 70 + 185 * r.rand() ** 2, r.randn() * 0.02, 1 + int(r.rand() * 2.4)
        pts = []
        for i in range(25):
            pts.append((x, y))
            x, y, a = x + np.cos(a) * l / 24, y + np.sin(a) * l / 24, a + bend
        for i in range(24):
            f = deep * np.sin(np.pi * (i + 0.6) / 24.2) ** 0.45
            for ox in (-mm, 0, mm):
                for oy in (-mm, 0, mm):
                    p, q = pts[i], pts[i + 1]
                    if min(p[0], q[0]) + ox > mm or max(p[0], q[0]) + ox < 0 or min(p[1], q[1]) + oy > mm or max(p[1], q[1]) + oy < 0:
                        continue
                    d.line([(p[0] + ox) * px * big, (p[1] + oy) * px * big, (q[0] + ox) * px * big, (q[1] + oy) * px * big], fill=int(f), width=w)
        if k % 12 == 11:
            scratch = np.maximum(scratch, np.asarray(im.resize((n, n), Image.LANCZOS), np.float32) / 255 * 1.25)
    # crumbs: little rolls of itself; lint: hairs that stick to it
    bits = np.full((n, n), 0.5, np.float32)
    for k in range(34):
        dx, dy = near(r.rand() * mm, r.rand() * mm)
        a, l, w = r.rand() * np.pi, 0.28 + 0.45 * r.rand(), 0.10 + 0.10 * r.rand()
        qx, qy = np.cos(a) * dx + np.sin(a) * dy, np.cos(a) * dy - np.sin(a) * dx + 0.12 * np.sin(dx * 5)
        h = np.clip(1 - (qx / l) ** 4 - (qy / w) ** 2, 0, 1)
        bits = np.maximum(bits, 0.5 + 0.5 * np.sqrt(h) * (0.8 + 0.2 * np.clip(pores, -1, 1)))
    im = Image.new('L', (n * big, n * big), 0)
    d = ImageDraw.Draw(im)
    for k in range(9):
        x, y, a, da = 4 + r.rand() * (mm - 8), 4 + r.rand() * (mm - 8), r.rand() * 6.28, 0
        pts = []
        for i in range(60):
            pts.append((x * px * big, y * px * big))
            da = 0.9 * da + 0.05 * r.randn()
            x, y, a = x + 0.085 * np.cos(a), y + 0.085 * np.sin(a), a + da
        d.line(pts, fill=int(130 + 120 * r.rand()), width=2)
    hair = np.asarray(im.resize((n, n), Image.LANCZOS), np.float32) / 255
    bits = np.where(hair > 0.05, 0.5 - 0.5 * np.clip(hair * 1.2, 0, 1), bits)
    write_tex(f'{A}/wear.ktex', np.clip(np.stack([lead, grease, scratch, bits], -1), 0, 1), 'bc7')


W, H = 1024, 440          # one sleeve, unrolled: 95.6 x 41 mm
SS = 2


def canvas(bg):
    im = Image.new('RGB', (W * SS, H * SS), bg)
    return im, ImageDraw.Draw(im), W * SS, H * SS


def c(h):
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def band(d, y0, y1, col, w):
    d.rectangle([0, y0 * SS, w, y1 * SS], fill=col)


def sleeves():
    out = []

    def add(im):
        out.append(np.asarray(im.resize((512, 256), Image.LANCZOS)))
    # 0 brick red with a cream window band
    im, d, w, h = canvas(c('8f2f2a')); band(d, 60, 118, c('ece2cc'), w); band(d, 128, 136, c('ece2cc'), w); band(d, 400, 440, c('5d1b1a'), w); add(im)
    # 1 teal, diagonal pinstripes
    im, d, w, h = canvas(c('1f5b5e'))
    for x in range(-h, w + h, 64): d.line([x, h, x + h, 0], fill=c('78aaa3'), width=6)
    band(d, 0, 46, c('e8e4d6'), w); add(im)
    # 2 mustard, large dots
    im, d, w, h = canvas(c('c9962c'))
    for j in range(6):
        for i in range(17):
            x, y, r = i * 128 + (j % 2) * 64, 60 + j * 160, 38
            d.ellipse([x - r, y - r, x + r, y + r], fill=c('f3ead2'))
    add(im)
    # 3 charcoal, thin grid
    im, d, w, h = canvas(c('2b2d30'))
    for x in range(0, w, 64): d.line([x, 0, x, h], fill=c('4c5157'), width=3)
    for y in range(0, h, 64): d.line([0, y, w, y], fill=c('4c5157'), width=3)
    band(d, 300, 330, c('d6542c'), w); add(im)
    # 4 olive camouflage
    n = [gaussian_filter(rs.randn(H * SS, W * SS), 34, mode='wrap') for _ in range(3)]
    a = np.empty((H * SS, W * SS, 3), np.uint8); a[:] = c('6b6a45')
    for q, col, t in zip(n, ('3d4430', '8d8560', '23261d'), (0.35, 0.6, 1.1)): a[q > t * q.std()] = c(col)
    add(Image.fromarray(a))
    # 5 cream with arrow feathers
    im, d, w, h = canvas(c('efe6d3'))
    for i in range(16):
        for j in range(-1, 6):
            x, y = i * 128, j * 176 + (i % 2) * 88
            col = c('5b2d55')
            d.polygon([(x, y), (x + 64, y + 56), (x + 64, y + 144), (x, y + 88)], fill=col)
            d.polygon([(x + 128, y), (x + 64, y + 56), (x + 64, y + 144), (x + 128, y + 88)], fill=c('8b5a86'))
    add(im)
    # 6 waves of overlapping arcs
    im, d, w, h = canvas(c('16324a'))
    for j in range(-1, 12):
        for i in range(-1, 14):
            x, y = i * 160 + (j % 2) * 80, h - j * 80
            for r, col in ((78, 'cfdbe0'), (70, '16324a'), (54, 'cfdbe0'), (46, '16324a'), (28, 'cfdbe0'), (20, '16324a')):
                d.pieslice([x - r, y - r, x + r, y + r], 180, 360, fill=c(col))
    add(im)
    # 7 sage plaid
    a = np.empty((H * SS, W * SS, 3), np.float32); a[:] = c('93a58b')
    xx, yy = np.arange(W * SS), np.arange(H * SS)
    for per, wd, col, al in ((256, 90, '3f5a47', .55), (256, 14, 'e9e2c8', .7), (256, 40, 'a34b3a', .35)):
        off = {90: 0, 14: 150, 40: 190}[wd]
        a[:, ((xx - off) % per) < wd] += (np.array(c(col)) - a[:, ((xx - off) % per) < wd]) * al
        a[((yy - off) % per) < wd] += (np.array(c(col)) - a[((yy - off) % per) < wd]) * al
    add(Image.fromarray(a.clip(0, 255).astype(np.uint8)))
    # 8 night sky
    im, d, w, h = canvas(c('141a33'))
    for _ in range(420):
        x, y, r = rs.rand() * w, rs.rand() * h, 1.5 + rs.rand() ** 4 * 9
        d.ellipse([x - r, y - r, x + r, y + r], fill=c('e9e6d0') if rs.rand() < .7 else c('8fa6d8'))
    band(d, 392, 440, c('c8b060'), w); add(im)
    # 9 terrazzo
    im, d, w, h = canvas(c('ddd7cb'))
    for _ in range(520):
        x, y, r, m = rs.rand() * w, rs.rand() * h, 10 + rs.rand() * 34, rs.randint(5, 8)
        t = np.sort(rs.rand(m)) * 2 * np.pi
        d.polygon([(x + np.cos(q) * r * (0.6 + rs.rand() * .5), y + np.sin(q) * r * (0.6 + rs.rand() * .5)) for q in t], fill=c(['b05a45', '3e5a63', 'd3a45a', '6f7a5c', '2f2c2a'][rs.randint(5)]))
    add(im)
    # 10 orange with a white wedge
    im, d, w, h = canvas(c('d5622a'))
    for k in (0, 1): d.polygon([(k * w // 2, h), (k * w // 2 + 420, 0), (k * w // 2 + 600, 0), (k * w // 2 + 180, h)], fill=c('f2ede2'))
    band(d, 0, 22, c('26221f'), w); add(im)
    # 11 honeycomb
    im, d, w, h = canvas(c('e2b13c'))
    R = 58
    for j in range(-1, 12):
        for i in range(-1, 24):
            x, y = i * R * 1.7320508 + (j % 2) * R * .8660254, j * R * 1.5
            d.polygon([(x + (R - 6) * np.sin(k * np.pi / 3), y + (R - 6) * np.cos(k * np.pi / 3)) for k in range(6)], fill=c('3a2a17') if (i * 7 + j * 3) % 5 else c('f0d489'))
    add(im)
    # 12 rose stripes, uneven
    im, d, w, h = canvas(c('e9c9c4')); y = 0
    for t, col in ((36, 'b8656a'), (22, 'e9c9c4'), (90, '7d2f43'), (18, 'f6ece6'), (60, 'b8656a'), (70, 'e9c9c4'), (26, '7d2f43'), (118, 'd99a98')):
        band(d, y, y + t, c(col), w); y += t
    add(im)
    # 13 hemp-leaf lattice
    im, d, w, h = canvas(c('274a37'))
    s = 150.0; ht = s * .8660254; ln = c('d9d6bd')
    for j in range(-1, 8):
        for i in range(-1, 16):
            ox, oy = i * s + (j % 2) * s / 2, j * ht
            for tri in (((0, 0), (s, 0), (s / 2, ht)), ((s, 0), (s / 2, ht), (1.5 * s, ht))):
                p = [(ox + q[0], oy + q[1]) for q in tri]; m = (sum(q[0] for q in p) / 3, sum(q[1] for q in p) / 3)
                for q in p: d.line([q, m], fill=ln, width=5)
                d.line(p + [p[0]], fill=ln, width=5)
    add(im)
    # 14 slate with a coral circle on each face
    im, d, w, h = canvas(c('5a6773'))
    for x in (330, 1330): d.ellipse([x - 190, h * .5 - 190, x + 190, h * .5 + 190], fill=c('d9705a'))
    band(d, 404, 412, c('e6e2d8'), w); add(im)
    # 15 aqua ripples
    y, x = np.mgrid[0:H * SS, 0:W * SS]
    v = np.sin(y / 17 + 2.6 * np.sin(x * 2 * np.pi * 3 / (W * SS)) + 1.4 * np.sin(x * 2 * np.pi * 7 / (W * SS) + 1))
    a = np.where((v > .1)[..., None], np.array(c('9fd0cf')), np.array(c('2e7f8c'))).astype(np.uint8); add(Image.fromarray(a))
    # 16 kraft with ink blots
    a = np.empty((H * SS, W * SS, 3), np.uint8); a[:] = c('b08d62')
    q = gaussian_filter(rs.randn(H * SS, W * SS), 22, mode='wrap'); a[q > 1.25 * q.std()] = c('1c1a1b')
    q2 = gaussian_filter(rs.randn(H * SS, W * SS), 5, mode='wrap'); a[q2 > 3.0 * q2.std()] = c('1c1a1b'); add(Image.fromarray(a))
    # 17 violet triangles
    im, d, w, h = canvas(c('4a3a78'))
    for j in range(5):
        for i in range(12):
            x, y = i * 172, j * 176
            d.polygon([(x, y + 176), (x + 172, y + 176), (x + 86, y)], fill=c(['8f7bc4', 'e7dff2', '6a55a5'][(i + j * 2) % 3]))
    add(im)
    # 18 white with a barcode-like run of bars (no digits)
    im, d, w, h = canvas(c('eeece6')); band(d, 0, 90, c('3b7a57'), w); band(d, 98, 104, c('3b7a57'), w)
    x = 260
    while x < 760:
        t = rs.randint(4, 18); d.rectangle([x, 520, x + t, 760], fill=c('1d1d1d')); x += t + rs.randint(5, 20)
    add(im)
    # 19 worn denim blue, stitched
    a = np.empty((H * SS, W * SS, 3), np.float32); a[:] = c('3a5478')
    tw = ((np.add.outer(np.arange(H * SS), np.arange(W * SS)) // 3) % 2)[..., None]
    a += tw * 22 + gaussian_filter(rs.randn(H * SS, W * SS), 40, mode='wrap')[..., None] * 900
    im = Image.fromarray(a.clip(0, 255).astype(np.uint8)); d = ImageDraw.Draw(im)
    for yy_ in (70, 90, 790, 810):
        for x in range(0, W * SS, 44): d.line([x, yy_, x + 27, yy_], fill=c('d6a24e'), width=6)
    add(im)
    g = np.vstack([np.hstack(out[i * 5:i * 5 + 5]) for i in range(4)])
    Image.fromarray(g).save(os.path.join(os.environ.get('KESHII_TMP', '/tmp'), 'sleeves.png'))
    write_tex(f'{A}/sleeves.ktex', g, 'bc7_srgb')
    print('sleeves', len(out), g.shape)

def props():
    """Tiling surface sets for the real-time props: colour + roughness, and normals."""
    from PIL import Image, ImageDraw, ImageFilter
    import glob
    S = os.environ.get('KESHII_SRC', '/tmp/claude-0/s/409333587856/scratchpad/assets_src')

    def acg(n, part):
        f = [x for x in glob.glob(f'{S}/acg/{n}/*') if part in os.path.basename(x)]
        return f[0] if f else None

    def ph(n, part):
        f = [x for x in glob.glob(f'{S}/tex/{n}/*') if part in os.path.basename(x).lower()]
        return f[0] if f else None

    def load(path, size, mode):
        import imageio.v3 as iio
        if path.lower().endswith('.exr'):
            import OpenEXR
            c = OpenEXR.File(path).channels()
            a = next(iter(c.values())).pixels
            a = np.clip(np.asarray(a, np.float32), 0, 1)
            a = a if a.ndim == 3 else np.repeat(a[..., None], 3, -1)
            im = Image.fromarray((a[..., :3] * 255).astype(np.uint8))
        else:
            im = Image.open(path)
            if im.mode.startswith('I') or im.mode == 'F':
                a = np.asarray(im, np.float32)
                im = Image.fromarray((a / max(a.max(), 1) * 255).astype(np.uint8))
        return np.asarray(im.convert(mode).resize((size, size), Image.LANCZOS), np.float32) / 255

    sets = [('card', 'acg', 'Cardboard004', 0.62, 1.0), ('edge', 'acg', 'Cardboard002', 0.7, 1.0), ('steel', 'acg', 'Metal009', 0.6, 1.0), ('steel2', 'acg', 'Metal032', 0.5, 1.0),
            ('paint', 'acg', 'PaintedMetal002', 0.0, 1.0), ('plastic', 'acg', 'Plastic013A', 0.0, 1.0), ('cloth', 'ph', 'terry_cloth', 0.25, 1.0), ('paper', 'acg', 'Paper001', 0.6, 1.0),
            ('rust', 'ph', 'rusty_metal_04', 1.0, 1.0), ('green', 'ph', 'green_metal_rust', 0.8, 1.0)]
    tot = 0
    for name, kind, src, sat_, br in sets:
        g = (lambda p: acg(src, p)) if kind == 'acg' else (lambda p: ph(src, p))
        n = 1024 if name in ('card', 'cloth') else 512
        col = load(g('Color') if kind == 'acg' else (g('diff') or g('col')), n, 'RGB')
        l = col @ np.array([0.2126, 0.7152, 0.0722], np.float32)
        col = np.clip((l[..., None] + (col - l[..., None]) * sat_) * br, 0, 1)
        if name in ('card', 'edge'):
            # shipping prints on the scan would read as writing: fill grey patches from their surroundings
            sa = col.max(-1) - col.min(-1)
            bad = gaussian_filter((sa < np.median(sa) * 0.72).astype(np.float32), 2, mode='wrap') > 0.08
            w = gaussian_filter((~bad).astype(np.float32), 14, mode='wrap')[..., None] + 1e-3
            fill = np.stack([gaussian_filter(col[..., i] * ~bad, 14, mode='wrap') for i in range(3)], -1) / w
            hf = np.stack([col[..., i] - gaussian_filter(col[..., i], 3, mode='wrap') for i in range(3)], -1)
            k = gaussian_filter(bad.astype(np.float32), 1.5, mode='wrap')[..., None]
            col = np.clip(col * (1 - k) + (fill + np.roll(hf, 211, 0) * 0.8) * k, 0, 1)
        rp = g('Roughness') if kind == 'acg' else g('rough')
        r = load(rp, n, 'L') if rp else np.full((n, n), 0.6, np.float32)
        np_ = g('NormalGL') if kind == 'acg' else g('nor')
        nrm = load(np_, n, 'RGB') if np_ else np.dstack([np.full((n, n), 0.5)] * 2 + [np.ones((n, n))]).astype(np.float32)
        tot += write_tex(f'{A}/prop_{name}.ktex', np.dstack([col, r]), 'bc7_srgb')
        tot += write_tex(f'{A}/prop_{name}_n.ktex', nrm[..., :2], 'bc5')
        print(name, 'mean', col.mean((0, 1)).round(3), 'rough', float(r.mean()))
    # the sheet: left half plain, right half covered with pencil
    W, H = 1440, 1016
    rnd = np.random.default_rng(6)
    pc = load(acg('Paper001', 'Color'), 1024, 'RGB')
    base = np.tile(pc, (1, 2, 1))[:H, :W] * 0.16 + np.array([0.80, 0.79, 0.755]) * 0.84 + 0.02
    im = Image.new('L', (W, H), 0)
    acc = np.zeros((H, W), np.float32)
    for layer in range(5):
        im = Image.new('L', (W, H), 0)
        d = ImageDraw.Draw(im)
        a0 = (0.75, -0.6, 0.55, -0.85, 0.2)[layer]
        x0, y0 = W * 0.53, H * 0.05
        t = 0.0
        while t < 1.35:
            c, s_ = np.cos(a0), np.sin(a0)
            cx = W * 0.755 + (t - 0.67) * W * 0.55 * -s_ + rnd.normal(0, 5)
            cy = H * 0.5 + (t - 0.67) * W * 0.55 * c + rnd.normal(0, 5)
            ln = W * 0.21 * rnd.uniform(0.6, 1.1)
            pts = [(cx + c * ln * k + rnd.normal(0, 1.6), cy + s_ * ln * k + 6 * np.sin(k * 3 + layer) + rnd.normal(0, 1.6)) for k in np.linspace(-1, 1, 14)]
            pts = [(float(np.clip(x, W * 0.525 + rnd.uniform(0, 14), W * 0.978)), float(np.clip(y, H * 0.035, H * 0.965))) for x, y in pts]
            d.line(pts, fill=int(rnd.uniform(120, 235)), width=int(rnd.integers(3, 7)))
            t += rnd.uniform(0.006, 0.013)
        acc = np.maximum(acc, 0) + np.asarray(im.filter(ImageFilter.GaussianBlur(0.9)), np.float32) / 255 * 0.55
    grain = np.asarray(Image.fromarray((rnd.random((H, W)) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.7)), np.float32) / 255
    g_ = np.clip(acc * (0.55 + 0.9 * grain), 0, 0.93)[..., None]
    col = base * (1 - g_) + np.array([0.155, 0.158, 0.168]) * g_
    rough = 0.86 - 0.42 * g_[..., 0]
    tot += write_tex(f'{A}/prop_sheet.ktex', np.dstack([col, rough]).astype(np.float32), 'bc7_srgb')
    print('props', tot, 'bytes')
    shutil.copy(os.path.join(os.environ.get('KESHII_OUT', S + '/../render'), 'props.kmsh'), f'{A}/props.kmsh')


if __name__ == '__main__':
    for f in sys.argv[1:] or ['detail', 'wear', 'sleeves', 'props']:
        {'detail': detail, 'wear': wear, 'sleeves': sleeves, 'props': props}[f]()
