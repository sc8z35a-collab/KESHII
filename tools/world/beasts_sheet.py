"""A look at the animals without the game: beasts.py <props.kmsh> sheet.png"""
import math
import numpy as np
from PIL import Image
import beasts as B


def rx(a): return np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])


def together(t, name):                                     # as drawWild puts them together
    g = lambda p: t[B.short(name, p)]; out = []
    def add(m, R=np.eye(3), at=(0, 0, 0), flip=False):
        F = np.diag([-1., 1, 1]) if flip else np.eye(3); T = m[4][:, ::-1] if flip else m[4]
        out.append((m[0] @ F @ R.T + np.array(at), m[1] @ F @ R.T, m[2], m[3], T))
    if name in B.BIRDS:
        R = rx(-.35); c = np.array([0, .262, 0]); on = lambda p: R @ np.array(p) + c
        add(g('body'), R, c); add(g('head'), np.eye(3), on((0, .165, .235)))
        for x in (-1, 1): add(g('fold'), R, c, x < 0); add(g('foot'), np.eye(3), (x * .062, 0, .035), x < 0)
    elif name in B.FOURS:
        K = B.FOURS[name]; y, w = K['y'], K['g']; low = y < .22
        add(g('body')); add(g('head'), np.eye(3), (0, y + (.100 if not low else .040), .355))
        for x in (-1, 1): add(g('fore'), np.eye(3), (x * w * .60, y - .035, .185), x < 0); add(g('hind'), np.eye(3), (x * w * .62, y - .035, -.19), x < 0)
    else: add(g('body'))
    k = np.cumsum([0] + [len(m[0]) for m in out])
    return tuple(np.concatenate([m[i] for m in out]) for i in range(4)) + (np.concatenate([m[4] + k[i] for i, m in enumerate(out)]),)


def shot(m, yaw, pitch, px=330):
    P, N, C, ao, T = m; c, s = math.cos(yaw), math.sin(yaw)
    R = rx(pitch) @ np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]); P = P @ R.T; N = N @ R.T
    lo, hi = P.min(0), P.max(0); k = .92 * px / max(hi[0] - lo[0], hi[1] - lo[1]); P = (P - (lo + hi) / 2) * k
    im = np.full((px, px, 3), .32); zb = np.full((px, px), -1e9); n = 7
    for i in range(n):
        for j in range(n - i):
            a, b = i / (n - 1), j / (n - 1); w = (a, b, 1 - a - b)
            q, nn, cc, o = (sum(w[h] * X[T[:, h]] for h in range(3)) for X in (P, N, C, ao))
            f = nn[:, 2] > -.05; q, nn, cc, o = q[f], nn[f], cc[f], o[f]
            x, y = (q[:, 0] + px / 2).astype(int).clip(0, px - 1), (px / 2 - q[:, 1]).astype(int).clip(0, px - 1)
            L = np.array([-.4, .75, .55]); L /= np.linalg.norm(L); l = np.maximum(nn @ L, 0); h = np.maximum(nn @ ((L + [0, 0, 1]) / np.linalg.norm(L + [0, 0, 1])), 0) ** 30
            col = cc * (.35 * (.6 + .4 * nn[:, 1]) + .95 * l)[:, None] * o[:, None] + .06 * h[:, None]
            r = np.lexsort((q[:, 2],)); x, y, z, col = x[r], y[r], q[r, 2], col[r]
            best = np.full((px, px), -1); best[y, x] = np.arange(len(z)); yy, xx = np.nonzero(best >= 0); e = best[yy, xx]; g = z[e] > zb[yy, xx]
            yy, xx, e = yy[g], xx[g], e[g]; zb[yy, xx] = z[e]; im[yy, xx] = col[e]
    return Image.fromarray((np.clip(im, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8))


def draw(t, path, names=None, px=300, across=6):
    V = [(n, a) for n in (names or B.ALL) for a in ((-.75, .30), (-1.45, .1))]; W = Image.new('RGB', (px * across, px * -(-len(V) // across)))
    for i, (n, (a, b)) in enumerate(V): W.paste(shot(together(t, n), a, b, px), (px * (i % across), px * (i // across)))
    W.save(path)
