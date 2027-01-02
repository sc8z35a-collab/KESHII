"""assets/scars.ktex: what has been broken out of walls, floors and roads in the course of the years (REQUIREMENTS 701), two metres that repeat.
red, green: which way the surface leans, blue: how deep something has been broken out, alpha: cracks. Laid over the surfaces by world_main.glsl.
scars.py mats: how much of it every material takes (slot 31 of its record) is written into the sectors"""
import json, os, struct, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); A = HERE + '/../../assets'; sys.path.insert(0, HERE)
N = 1024; MM = 2000 / N
def picture():
    r = np.random.RandomState(5); H, B, C = np.zeros((N, N)), np.zeros((N, N)), np.zeros((N, N)); yy, xx = np.mgrid[0:N, 0:N]
    def noise(n, seed):
        """smooth, repeats"""
        q = np.random.RandomState(seed).rand(n, n); x = np.arange(N) * n / N; i = x.astype(int); f = x - i; f = f * f * (3 - 2 * f); a, b = q[i % n], q[(i + 1) % n]; g = a * (1 - f[:, None]) + b * f[:, None]; return g[:, i % n] * (1 - f) + g[:, (i + 1) % n] * f
    fine = noise(256, 1) * .6 + noise(128, 2) * .4; mid = noise(40, 3)
    for k in range(150):
        cx, cy = r.uniform(0, N, 2); R = np.exp(r.uniform(np.log(5), np.log(34))) / MM * (1.3 if k < 8 else 1); R = min(R, 46); dx = (xx - cx + N / 2) % N - N / 2; dy = (yy - cy + N / 2) % N - N / 2; m = (np.abs(dx) < R * 2.2) & (np.abs(dy) < R * 2.2); a = np.arctan2(dy[m], dx[m]); e = r.uniform(.6, 1); t = r.uniform(0, 3.14); u, v = dx[m] * np.cos(t) + dy[m] * np.sin(t), (dy[m] * np.cos(t) - dx[m] * np.sin(t)) / e; d = np.hypot(u, v) / R
        d = d * (1 + .22 * np.sin(a * 2 + r.uniform(0, 6)) + .14 * np.sin(a * 3 + r.uniform(0, 6)) + .10 * np.sin(a * 7 + r.uniform(0, 6))) + (mid[m] - .5) * .5 + (fine[m] - .5) * .18; z = np.clip((1 - d) * 3.2, 0, 1) * (.55 + .45 * np.clip(1.2 - d, 0, 1)) * (.8 + .5 * (fine[m] - .5)); H[m] = np.minimum(H[m], -z * min(R * MM * .22, 6)); B[m] = np.maximum(B[m], np.clip(z, 0, 1))
    def crack(x, y, a, L, w, depth=0):
        for i in range(int(L)):
            a += r.normal(0, .16); x += np.cos(a) * .7; y += np.sin(a) * .7; f = w * (1 - i / L) ** .5
            for ox in (0, 1):
                for oy in (0, 1): X, Y = int(x) + ox, int(y) + oy; k = (1 - abs(x - X)) * (1 - abs(y - Y)); C[Y % N, X % N] = max(C[Y % N, X % N], min(1, k * f * 1.5)) if k > 0 else C[Y % N, X % N]
            if depth < 2 and r.rand() < .006: crack(x, y, a + r.choice([-1, 1]) * r.uniform(.5, 1.2), (L - i) * .6, f * .7, depth + 1)
    for k in range(17): crack(*r.uniform(0, N, 2), r.uniform(0, 6.28), r.uniform(260, 800), r.uniform(.55, 1.0))
    H -= C * 1.6; gx = (np.roll(H, -1, 1) - np.roll(H, 1, 1)) / (2 * MM); gy = (np.roll(H, -1, 0) - np.roll(H, 1, 0)) / (2 * MM); nx, ny = np.clip(-gx * .8, -1, 1), np.clip(-gy * .8, -1, 1); return np.stack([nx * .5 + .5, ny * .5 + .5, B, C], 2)
def write(p, im):
    mips = []
    while True:
        mips.append(np.clip(im * 255 + .5, 0, 255).astype(np.uint8).tobytes())
        if len(im) == 1: break
        im = (im[::2, ::2] + im[1::2, ::2] + im[::2, 1::2] + im[1::2, 1::2]) / 4
    at, tab = 32 + 8 * len(mips), b''
    for m in mips: tab += struct.pack('<2I', at, len(m)); at += len(m)
    open(p, 'wb').write(b'KTEX' + struct.pack('<7I', 1, 1, N, N, len(mips), 1, sum(map(len, mips))) + tab + b''.join(mips))
# how much: more than nothing for stone, plaster and roads, less than nothing for painted and bare metal (dents, paint that has come off)
HOW = {'pl_wall': .62, 'pl_dado': .62, 'pl_conc': .66, 'pl_concf': .66, 'pl_floor': .60, 'pl_walk': .60, 'pit_wall': .60, 'pit_cap': .66, 'pit_floor': .5, 'pl_corr': -.6, 'pl_shut': -.65, 'pl_blue': -.6, 'pl_green': -.6, 'pl_greenl': -.6, 'pl_grn': -.6, 'pl_yellow': -.66, 'pl_dark': -.55, 'pl_beam': -.62, 'pl_red2': -.6, 'pl_redl': -.6, 'pl_galv': -.55, 'pl_steel': -.5, 'pl_pipeb': -.6, 'pl_piper': -.6, 'pl_pipey': -.6, 'pl_vat': -.5, 'ln_grey': -.6, 'ln_green': -.6, 'ln_blue': -.6, 'pl_iron': -.5, 'pl_white': -.5,
       'tn_conc': .68, 'tn_conc2': .68, 'tn_block': .68, 'tn_walk': .62, 'tn_asphalt': .70, 'tn_asphalt2': .70, 'tn_brick': .6, 'tn_clad': .52, 'tn_cladw': .52, 'tn_cream': .52, 'tn_sage': .52, 'tn_grey': .52, 'tn_paint': .66, 'tn_paint_y': .66, 'tn_galv': -.55, 'tn_corr': -.62, 'tn_corrg': -.62, 'tn_corrr': -.62, 'tn_fgreen': -.62, 'tn_red': -.6, 'tn_red2': -.6, 'tn_dark': -.55, 'tn_alu': -.45, 'tn_skip': -.66, 'tn_pole_g': -.6, 'tn_gasm': -.55, 'tn_orange': -.6,
       'ou_asph': .70, 'ou_walk': .62, 'ou_conc': .68, 'ou_stone': .6, 'ou_flag': .6, 'ou_path': .66, 'ou_brick': .6, 'ou_wall': .55, 'ou_line': .66, 'ou_green': -.62, 'ou_red': -.64, 'ou_yel': -.64, 'ou_blue': -.64, 'ou_white': -.6, 'ou_galv': -.5, 'ou_dark': -.55, **{f'ou_w{i}': .52 for i in range(6)}}
def mark(w, at):
    """at: name -> number (or numbers)"""
    w.mats[:, 31] = 0
    for n, i in at.items():
        for k in (i if isinstance(i, (list, tuple)) else [i]):
            if n in HOW and k < len(w.mats): w.mats[k, 31] = HOW[n]
    print('scars on', int((w.mats[:, 31] != 0).sum()), 'of', len(w.mats), 'materials')
if __name__ == '__main__': write(A + '/scars.ktex', picture()); print(os.path.getsize(A + '/scars.ktex') >> 20, 'MB')
