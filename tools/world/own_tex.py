"""The owner's own pictures of surfaces (sheets of 3 x 3) turned into materials: cut apart, evened out, made to tile, relief and gloss derived.

    python3 own_tex.py <folder with t1..t6> <out folder> [k/n]

Every surface gets <out>/<sheet>_<cell>/{diff,nor,rough}.jpg; pictures of things (doors, grates ...) keep their edges.
"""
import glob, os, sys
import numpy as np
from PIL import Image

WHOLE = {'t4_001', 't6_000', 't6_001', 't6_002', 't6_003', 't6_004', 't6_005'}          # one surface fills the picture
SKIP = {'t4_000', 't5_002', 't5_004'}                                                      # things on a table; a double
KEEP = {'t1_000_2', 't1_001_2', 't1_004_3', 't1_004_4', 't1_007_6', 't2_006_2', 't2_006_7', 't4_004_1', 't4_004_4', 't4_004_8', 't5_005_8', 't5_006_6', 't4_007_1', 't4_007_2',
        't4_007_6', 't4_005_3', 't5_006_1', 't5_006_7', 't1_003_4', 't2_006_5', 't1_003_1', 't1_005_6', 't5_005_1', 't4_004_3', 't4_004_7', 't1_001_1', 't1_001_0', 't1_001_8',
        't3_001_4', 't4_004_2', 't5_007_8'}


def blur(a, r):
    """Box blur three times, wrapping round."""
    r = max(1, int(r))
    for _ in range(3):
        for ax in (0, 1):
            c = np.cumsum(np.concatenate([np.take(a, range(-r - 1, 0), ax), a, np.take(a, range(r), ax)], ax), ax, dtype=np.float64)
            n = a.shape[ax]
            a = (np.take(c, range(2 * r + 1, 2 * r + 1 + n), ax) - np.take(c, range(0, n), ax)) / (2 * r + 1)
    return a.astype(np.float32)


def even(a):
    """Takes out broad light and dark, which would show as a pattern when repeated."""
    n = a.shape[0]
    p = n // 2
    b = np.pad(a, ((p, p), (p, p), (0, 0)), mode='reflect')
    lo = np.stack([blur(b[..., k], n // 7) for k in range(3)], -1)[p:-p, p:-p]
    m = a.mean((0, 1))
    return np.clip(a * (.30 + .70 * m / np.maximum(lo, 1e-3)), 0, 1)


def wrap(a):
    """Makes the picture repeat along its columns: finds the width at which it matches itself best, then a cut through the overlap."""
    h, w, _ = a.shape
    o = w // 9
    g = a[::2, ::2].mean(-1)
    best = (1e9, w - o)
    for W in range(int(w * .60) // 2, (w - o) // 2):
        d = np.mean((g[:, W:W + o // 2] - g[:, :o // 2]) ** 2) * (1.0 + .25 * (1 - W * 2 / (w - o)))
        if d < best[0]:
            best = (d, W * 2)
    W = best[1]
    L, R = a[:, :o], a[:, W:W + o]                 # R is continued by L
    e = ((L - R) ** 2).sum(-1)
    c = e.copy()
    for y in range(1, h):
        p = np.pad(c[y - 1], 1, constant_values=1e9)
        c[y] += np.minimum(np.minimum(p[:-2], p[1:-1]), p[2:])
    s = np.zeros(h, int)
    s[-1] = c[-1].argmin()
    for y in range(h - 2, -1, -1):
        x = s[y + 1]
        lo = max(0, x - 1)
        s[y] = lo + c[y, lo:min(o, x + 2)].argmin()
    m = np.clip((np.arange(o)[None] - s[:, None]) / 5.0 + .5, 0, 1)[..., None]     # 0: old right end, 1: start of the picture
    out = a[:, :W].copy()
    out[:, :o] = R * (1 - m) + L * m
    return out


def maps(a, out, metal=False):
    n = 1024 if a.shape[0] > 900 else 512
    im = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('uint8')).resize((n, n), Image.LANCZOS)
    a = np.asarray(im, np.float32) / 255
    os.makedirs(out, exist_ok=True)
    im.save(out + '/diff.jpg', quality=95, subsampling=0)
    L = (a @ np.array([.30, .59, .11], np.float32))
    L = L / max(L.mean(), .02) * .5
    h = .55 * (L - blur(L, n // 90)) + .75 * (blur(L, 1) - blur(L, n // 28)) + .45 * (blur(L, n // 90) - blur(L, n // 9))
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * n / 105
    gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * n / 105
    k = np.stack([-gx, gy, np.ones_like(h)], -1)                                   # OpenGL: green up
    k /= np.linalg.norm(k, axis=-1, keepdims=True)
    Image.fromarray(((k * .5 + .5) * 255 + .5).astype('uint8')).save(out + '/nor.jpg', quality=94, subsampling=0)
    r = .74 - .55 * h + .10 * (blur(L, n // 40) - .5)
    Image.fromarray((np.clip(r, .25, .98) * 255).astype('uint8')).save(out + '/rough.jpg', quality=93)


if __name__ == '__main__':
    src, dst = sys.argv[1:3]
    k, n = [int(x) for x in sys.argv[3].split('/')] if len(sys.argv) > 3 else (0, 1)
    todo = []
    for f in sorted(glob.glob(src + '/t[1-9]/*')):
        s = os.path.basename(os.path.dirname(f)) + '_' + os.path.splitext(os.path.basename(f))[0]
        if s in SKIP:
            continue
        todo += [(f, s, None)] if s in WHOLE else [(f, f'{s}_{c}', c) for c in range(9)]
    for f, name, c in todo[k::n]:
        if os.path.exists(f'{dst}/{name}/rough.jpg'):
            continue
        im = Image.open(f).convert('RGB')
        if c is not None:
            w, h = im.size
            e = w * .006
            im = im.crop((int((c % 3) * w / 3 + e), int((c // 3) * h / 3 + e), int((c % 3 + 1) * w / 3 - e), int((c // 3 + 1) * h / 3 - e)))
        elif im.size[0] > 1600:
            im = im.resize((1400, 1400), Image.LANCZOS)
        a = np.asarray(im, np.float32) / 255
        if name not in KEEP:
            a = even(a)
            a = wrap(a)
            a = np.swapaxes(wrap(np.swapaxes(a, 0, 1)), 0, 1)
        maps(a, f'{dst}/{name}')
    print('DONE', k, n, len(todo))
