"""Turns Cycles output (multilayer EXR, metadata, proxies) into the files the game loads.

usage: python3 pack_scenes.py plate <name> | probes <scene> | meta <scene>
"""
import json, os, struct, sys, shutil
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lib'))
from texio import write_tex, write_tex_mips

R = os.environ.get('KESHII_OUT', '/tmp/claude-0/s/409333587856/scratchpad/render')
A = os.environ.get('KESHII_ASSETS', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'assets'))
LUM = np.array([0.2126, 0.7152, 0.0722], np.float32)


def exr(path):
    import OpenEXR
    f = OpenEXR.File(path, separate_channels=True)
    out = {}
    for p in f.parts:
        n = p.header.get('name').split('.', 1)[1]
        ch = {k.rsplit('.', 1)[1]: c.pixels for k, c in p.channels.items()}
        out[n] = np.stack([ch[c] for c in 'RGB'], -1).astype(np.float32) if 'R' in ch else ch
    return out


def half(a):
    h, w = a.shape[0] // 2 * 2, a.shape[1] // 2 * 2
    return (a[0:h:2, 0:w:2] + a[1:h:2, 0:w:2] + a[0:h:2, 1:w:2] + a[1:h:2, 1:w:2]) * 0.25


def plate(name):
    e = exr(f'{R}/{name}.exr')
    T = np.clip(np.nan_to_num(e['Combined']), 0, 200)
    parts = [np.clip(half(np.nan_to_num(e['Combined_' + g]) @ LUM), 0, 50) for g in ('key', 'env', 'prac')]
    tot = sum(parts) + 1e-5
    # Edge-aware smoothing of the noisy light-group shares, guided by the clean image.
    guide = np.log1p(8 * half(T @ LUM))
    acc = [np.zeros_like(tot) for _ in range(4)]
    for s in (0.7, 1.6, 3.2):
        g1 = gaussian_filter(guide, s)
        w = np.exp(-((guide - g1) ** 2) / 0.02) + 1e-3
        n = gaussian_filter(tot * w, s)
        for i, p in enumerate(parts):
            acc[i] += gaussian_filter(p * w, s) / n
        acc[3] += 1
    k, v = np.clip(acc[0] / acc[3], 0, 1), np.clip(acc[1] / acc[3], 0, 1)
    n1 = write_tex(f'{A}/{name}.ktex', T, 'bc6h')
    n2 = write_tex(f'{A}/{name}_lg.ktex', np.stack([k, v], -1), 'bc5')
    print(name, T.shape, 'max', float(T.max()), 'mean', float(T.mean()), 'share key/env', float(k.mean()), float(v.mean()), n1 + n2, 'bytes')


def around(name, width=0):
    """Panorama or desk close-up: like a plate, optionally reduced, and the panorama wraps sideways."""
    e = exr(f'{R}/{name}.exr')
    T = np.clip(np.nan_to_num(e['Combined']), 0, 200)
    parts = [np.clip(np.nan_to_num(e['Combined_' + g]) @ LUM, 0, 50) for g in ('key', 'env', 'prac')]
    if width and T.shape[1] != width:
        from skimage.transform import resize
        hh = round(T.shape[0] * width / T.shape[1] / 4) * 4
        T = resize(T, (hh, width), order=1, anti_aliasing=True, preserve_range=True).astype(np.float32)
        parts = [resize(p, (hh, width), order=1, anti_aliasing=True, preserve_range=True).astype(np.float32) for p in parts]
    parts = [gaussian_filter(half(p), 1.5) for p in parts]
    tot = sum(parts) + 1e-5
    n1 = write_tex(f'{A}/{name}.ktex', T, 'bc6h')
    n2 = write_tex(f'{A}/{name}_lg.ktex', np.stack([parts[0] / tot, parts[1] / tot], -1), 'bc5')
    print(name, T.shape, 'max', float(T.max()), 'mean', float(T.mean()), 'share key/env', float((parts[0] / tot).mean()), float((parts[1] / tot).mean()), n1 + n2, 'bytes')


def dirs(w, h):
    lon = (np.arange(w) + 0.5) / w * 2 * np.pi - np.pi
    lat = np.pi / 2 - (np.arange(h) + 0.5) / h * np.pi
    lo, la = np.meshgrid(lon, lat)
    return np.stack([np.sin(lo) * np.cos(la), np.sin(la), -np.cos(lo) * np.cos(la)], -1), np.cos(la) * (2 * np.pi / w) * (np.pi / h)


def sh9(img):
    """Irradiance / pi in a form the shader evaluates as a quadratic polynomial (9 rgb coefficients)."""
    d, dw = dirs(img.shape[1], img.shape[0])
    x, y, z = d[..., 0], d[..., 1], d[..., 2]
    Y = [0.282095 * np.ones_like(x), 0.488603 * y, 0.488603 * z, 0.488603 * x, 1.092548 * x * y, 1.092548 * y * z,
         0.315392 * (3 * z * z - 1), 1.092548 * x * z, 0.546274 * (x * x - y * y)]
    Al = [1.0] + [2 / 3] * 3 + [0.25] * 5
    return np.array([[float((img[..., c] * Yi * dw).sum()) * a for c in range(3)] for Yi, a in zip(Y, Al)])


FACES = [lambda s, t: (np.ones_like(s), -t, -s), lambda s, t: (-np.ones_like(s), -t, s), lambda s, t: (s, np.ones_like(s), t),
         lambda s, t: (s, -np.ones_like(s), -t), lambda s, t: (s, -t, np.ones_like(s)), lambda s, t: (-s, -t, -np.ones_like(s))]


def sample_pano(img, d):
    h, w = img.shape[:2]
    lon = np.arctan2(d[..., 0], -d[..., 2])
    lat = np.arcsin(np.clip(d[..., 1], -1, 1))
    u = (lon + np.pi) / (2 * np.pi) * w - 0.5
    v = (np.pi / 2 - lat) / np.pi * h - 0.5
    return np.stack([map_coordinates(img[..., c], [np.clip(v, 0, h - 1), u], order=1, mode='grid-wrap') for c in range(3)], -1)


def cube(img, path, size=64, levels=6):
    pano = img
    while pano.shape[1] > 128:
        pano = half(pano)
    d, dw = dirs(pano.shape[1], pano.shape[0])
    D, W, C = d.reshape(-1, 3).astype(np.float32), dw.reshape(-1).astype(np.float32), pano.reshape(-1, 3)
    mips = []
    for m in range(levels):
        n = size >> m
        a = (np.arange(n) + 0.5) / n * 2 - 1
        s, t = np.meshgrid(a, a)
        faces = []
        rough = m / (levels - 1)
        for f in FACES:
            dv = np.stack(f(s, t), -1)
            dv = (dv / np.linalg.norm(dv, axis=-1, keepdims=True)).astype(np.float32)
            if m == 0:
                faces.append(sample_pano(img, dv))
                continue
            al = max(rough * rough, 0.02)
            q = dv.reshape(-1, 3)
            out = np.empty_like(q)
            for i in range(0, len(q), 256):
                c = np.clip(q[i:i + 256] @ D.T, -1, 1)
                nh2 = (1 + c) * 0.5                       # half vector for V = N
                den = nh2 * (al * al - 1) + 1
                k = np.where(c > 0, al * al / (den * den) * c, 0) * W
                out[i:i + 256] = (k @ C) / (k.sum(1, keepdims=True) + 1e-9)
            faces.append(out.reshape(n, n, 3))
        mips.append([np.dstack([x, np.ones(x.shape[:2])]) for x in faces])
    write_tex_mips(path, mips, 'rgba16f')


PROBES = {'factory': (('table', (0, 0, 0.11)), ('wall', (0.05, 0.40, 0.10)), ('tray', (0.22, 0.08, 0.09)), ('pack', (0.485, 0.0, 0.12))),
          'pit': (('mid', (0.0, 0.25, 0.07)), ('press', (-0.455, 0.235, 0.09)), ('lift', (0.47, 0.30, 0.10))),
          'home': (('mid', (0.0, 0.0, 0.05)), ('desk', (0.0, -0.27, -0.065)))}


# Liquid patches in game space: origin, u, width, v, height, thickness, texels per mm, gravity (u,v), sink (uv or None)
FILM = {
    'factory': (1888, 1040, [
        ((-0.90, 0.0, -0.17), (1, 0, 0), 1.62, (0, 0, 1), 0.555, 0.014, (0, 0, 1620, 555), (0, 0), None),
        ((-0.075, 0.036, -0.075), (1, 0, 0), 0.15, (0, 0, 1), 0.15, 0.006, (1512, 556, 256, 256), (0, 0), None),
        ((-0.25, 0.006, -0.515), (1, 0, 0), 0.60, (0, 0, 1), 0.34, 0.012, (0, 556, 720, 408), (0, 0.0), (0.5, 0.338)),
        ((-0.28, 0.40, -0.52), (1, 0, 0), 0.66, (0, -1, 0), 0.40, 0.03, (720, 556, 792, 480), (0, 1), None),
        ((0.388848, 0.0045, -0.326058), (0.870785, 0, 0.491664), 0.106, (0.0513929, 0.994522, -0.0910218), 0.12, 0.006, (1622, 0, 264, 300), (0, -1), None)]),      # the target
    'pit': (1280, 1168, [
        ((-0.635, 0.0, -0.62), (1, 0, 0), 1.27, (0, 0, 1), 0.82, 0.05, (0, 0, 1270, 820), (0, 0), (0.516, 0.463)),
        ((-0.635, 0.34, -0.625), (1, 0, 0), 1.27, (0, -1, 0), 0.34, 0.05, (0, 822, 1270, 340), (0, 1), None)]),
    # four floors of the glass house and the desk in front of it
    'home': (1200, 2180, [((-0.29, 0.088 * k, -0.09), (1, 0, 0), 0.58, (0, 0, 1), 0.18, 0.004, (0, 290 * k, 928, 288), (0, 0), None) for k in range(4)] + [
        ((-0.75, -0.125, -0.46), (1, 0, 0), 1.50, (0, 0, 1), 0.93, 0.004, (0, 1160, 1200, 744), (0, 0), None),
        ((-0.155, 0, -0.09), (1, 0, 0), 0.31, (0, 0, 1), 0.18, 0.004, (0, 1908, 462, 268), (0, 0), None),        # the second house, moved to where it stands
        ((-0.155, 0.088, -0.09), (1, 0, 0), 0.31, (0, 0, 1), 0.18, 0.004, (464, 1908, 462, 268), (0, 0), None),
        ((-0.0379338, -0.1205, 0.133351), (0.99875, 0, 0.0499792), 0.106, (0.00522425, 0.994522, -0.104398), 0.12, 0.006, (932, 0, 264, 300), (0, -1), None)]),
}


def meta(scene):
    """Plain text scene description plus reflection cubes."""
    L = []
    views = [1, 2] if scene == 'factory' else [1]
    fl = lambda v: ' '.join('%.6g' % x for x in v)
    if scene == 'home':
        views = []
        L += ['pano 0 0.06 0', 'desk 1.5 0.94 -0.125']
    for v in views:
        p = f'{R}/{scene}_v{v}.json'
        if not os.path.exists(p):
            continue
        j = json.load(open(p))
        c = j['cam']
        L.append(f"plate {scene}_v{v} {fl(c['pos'])} {fl(c['right'])} {fl(c['up'])} {fl(c['fwd'])} {np.tan(np.radians(c['hfov'] / 2)):.6f} {c['aspect']:.6f}")
    if views:
        L.append('wide')               # <scene>_a0_wide, <scene>_a1_wide: made with `around`
    if L or os.path.exists(f'{R}/{scene}_v1.json'):
        j = json.load(open(f'{R}/{scene}_v1.json'))
        for a in j['areas']:
            L.append(f"rect {a['name']} {a['group']} {fl(a['pos'])} {fl(a['ux'])} {fl(a['uy'])} {fl(a['n'])} {fl(a['radiance'])}")
        for a in j.get('points', []):
            L.append(f"point {a['name']} {a['group']} {fl(a['pos'])} {a['radius']:.4g} {fl(a['intensity'])}")
    for n, p in PROBES[scene]:
        f = f'{R}/probe_{scene}_{n}.exr'
        if not os.path.exists(f):
            print('no probe', f)
            continue
        e = exr(f)
        L.append(f'probe {scene}_{n} {fl((p[0], p[2], -p[1]))}')
        for g in ('key', 'env', 'prac'):
            L.append(f"sh {g} " + fl(sh9(np.clip(np.nan_to_num(e['Combined_' + g]), 0, 40)).reshape(-1)))
        cube(np.clip(np.nan_to_num(e['Combined']), 0, 60), f'{A}/env_{scene}_{n}.ktex')
    fw, fh, pt = FILM[scene]
    if pt:
        L.append(f'filmsize {fw} {fh}')
        for o, u, w, v, h, th, r, g, sk in pt:
            L.append(f"film {fl(o)} {fl(u)} {w} {fl(v)} {h} {th} {fl(r)} {fl(g)} {fl(sk or (-9, -9))}")
    open(f'{A}/{scene}.scene', 'w').write('\n'.join(L) + '\n')
    if os.path.exists(f'{R}/{scene}.kprx'):
        shutil.copy(f'{R}/{scene}.kprx', f'{A}/{scene}.kprx')
    print(scene, len(L), 'lines')


if __name__ == '__main__':
    if sys.argv[1] == 'plate':
        for n in sys.argv[2:]:
            plate(n)
    elif sys.argv[1] == 'around':
        around(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 0)
    else:
        for n in sys.argv[2:]:
            meta(n)
