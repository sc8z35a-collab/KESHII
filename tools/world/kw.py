"""A finished part of the world, taken apart and put together again without the program it was modelled in: assets/<sector>.kwld <-> arrays.

Triangles are in the game's own space (metres, y up). World(name): .P corners (n,3,3), .N normals, .U picture coordinates (repeats), .L places in the
light map (n,3,2; -1: none), .M material, .cls 0 solid 1 with holes 2 glass 3 mark, .part, .room probe, .far 0..3 (how far off it is still drawn);
.mats (k,32) as they are stored, .solids, .lights, .probes, .parts."""
import json, math, os, struct, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); A = os.path.join(HERE, '..', '..', 'assets')
CELL = dict(flat=2.2, town=13.0, plant=5.5)
REACH = np.array([5.0, 26.0, 90.0, 1e9])
KIND = dict(wall=0, floor=1, ceiling=2, wood=3, soft=4, metal=5, glass=6, rail=7)
SOLID = np.dtype([('c', '<3f4'), ('r', '<9f4'), ('h', '<3f4'), ('kind', '<u4')]); LIGHT = np.dtype([('c', '<3f4'), ('kind', '<u4'), ('ux', '<3f4'), ('hx', '<f4'), ('uz', '<3f4'), ('hy', '<f4'), ('n', '<3f4'), ('rad', '<f4'), ('col', '<3f4'), ('group', '<u4')])
PROBE = np.dtype([('at', '<3f4'), ('lo', '<3f4'), ('hi', '<3f4'), ('name', 'S24')]); CHUNK = np.dtype([('lo', '<3f4'), ('first', '<u4'), ('hi', '<3f4'), ('count', '<u4'), ('cls', '<u4'), ('part', '<u4'), ('probe', '<u4'), ('reach', '<f4')])
def unoct(a):
    x, y = (a & 0xffff).astype(np.int16) / 32767.0, (a >> 16).astype(np.int16) / 32767.0; z = 1 - np.abs(x) - np.abs(y); t = np.maximum(-z, 0)
    n = np.stack([x + np.where(x >= 0, -t, t), y + np.where(y >= 0, -t, t), z], -1); return n / np.linalg.norm(n, axis=-1, keepdims=True)
def oct16(n):
    n = n / (np.abs(n).sum(1, keepdims=True) + 1e-12); xy = n[:, :2].copy(); b = n[:, 2] < 0; f = (1 - np.abs(n[:, 1::-1])) * np.where(n[:, :2] >= 0, 1, -1); xy[b] = f[b]
    q = np.clip(np.round(xy * 32767), -32767, 32767).astype(np.int32) & 0xffff; return (q[:, 0] | (q[:, 1] << 16)).astype(np.uint32)
class World:
    def __init__(s, name, path=None):
        s.name = name; d = open(path or f'{A}/{name}.kwld', 'rb').read(); h = struct.unpack('<4s11I', d[:48]); assert h[0] == b'KWLD'; nV, nI, nC, nM, nS, nL, nP, nN = h[2:10]; at = 48
        V = np.frombuffer(d, '<u4', nV * 8, at).reshape(nV, 8).copy(); at += nV * 32; I = np.frombuffer(d, '<u4', nI, at); at += nI * 4
        up = path and path.replace('.kwld', '.lift') or f'{A}/{name}.lift'
        if os.path.exists(up):
            for k, *b in struct.iter_unpack('<I3f', open(up, 'rb').read()): V[k, :3] = (V[k, :3].view('<f4') + np.array(b, '<f4')).view('<u4')
        C = np.frombuffer(d, CHUNK, nC, at); at += nC * 48; s.mats = np.frombuffer(d, '<f4', nM * 32, at).reshape(nM, 32).copy(); at += nM * 128
        s.solids = np.frombuffer(d, SOLID, nS, at).copy(); at += nS * 64; s.lights = np.frombuffer(d, LIGHT, nL, at).copy(); at += nL * 80; s.probes = np.frombuffer(d, PROBE, nP, at).copy(); at += nP * 60
        s.parts = [d[at + 24 * i:at + 24 * i + 24].split(b'\0')[0].decode() for i in range(nN)]
        order = np.concatenate([np.arange(c['first'], c['first'] + c['count']) for c in C]); which = np.repeat(np.arange(nC), C['count'] // 3); W = V[I[order]].reshape(-1, 3, 8)
        s.P = W[:, :, :3].view('<f4').astype(np.float64); s.N = unoct(W[:, :, 3]); s.U = W[:, :, 4:6].view('<f4').astype(np.float64); l = W[:, :, 6]; s.L = np.where((l == 0xffffffff)[..., None], -1.0, np.stack([l & 0xffff, l >> 16], -1) / 65535.0)
        s.M = W[:, 0, 7].astype(int); s.cls, s.part, s.room = C['cls'][which].astype(int), C['part'][which].astype(int), C['probe'][which].astype(int); k = .8 if name == 'flat' else 1; s.far = np.argmin(np.abs(np.log(C['reach'][which][:, None] / (REACH * k))), 1)
    KEYS = ('P', 'N', 'U', 'L', 'M', 'cls', 'part', 'room', 'far')
    def keep(s, mask):
        for k in s.KEYS: setattr(s, k, getattr(s, k)[mask])
    def add(s, **q):
        for k in s.KEYS: setattr(s, k, np.concatenate([getattr(s, k), q[k]]))
    def bodies(s, tol=1e-4, among=None):
        """which of the separate pieces each triangle belongs to: pieces hang together by common corners"""
        idx = np.arange(len(s.P)) if among is None else np.where(among)[0]; _, v = np.unique(np.round(s.P[idx].reshape(-1, 3) / tol).astype(np.int64), axis=0, return_inverse=True); v = v.ravel().reshape(-1, 3); up = np.arange(v.max() + 1 if len(v) else 0)
        while True:
            lo = np.minimum(np.minimum(up[v[:, 0]], up[v[:, 1]]), up[v[:, 2]]); new = up.copy(); [np.minimum.at(new, v[:, k], lo) for k in range(3)]; new = new[new]
            if (new == up).all(): break
            up = new
        _, b = np.unique(up[v[:, 0]], return_inverse=True); out = np.full(len(s.P), -1); out[idx] = b.ravel(); return out
    def save(s, path=None, cell=None):
        cell = cell or CELL[s.name]; cen = s.P.mean(1); ci = np.floor(cen[:, [0, 2]] / cell).astype(np.int64)
        if s.name == 'town': far = (np.abs(cen[:, 0] + 33) > 95) | (np.abs(-cen[:, 2] - 7) > 70); ci = np.where(far[:, None], np.floor(cen[:, [0, 2]] / 90).astype(np.int64) + 1000, ci)
        key = np.stack([s.cls, s.part, s.room, s.far, ci[:, 0], ci[:, 1]], 1); uq, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.ravel(); o = np.lexsort((s.M, inv)); n = len(o); inv = inv[o]; P, L = s.P[o], s.L[o]; rec = np.zeros((n * 3, 8), np.uint32)
        U = s.U[o]; U = U - np.floor(U.mean(1, keepdims=True)) if True else U
        rec[:, :3] = P.reshape(-1, 3).astype('<f4').view('<u4'); rec[:, 3] = oct16(s.N[o].reshape(-1, 3)); rec[:, 4:6] = U.reshape(-1, 2).astype('<f4').view('<u4'); has = np.repeat(L[..., 0].min(1) >= 0, 3); q = np.clip(np.round(L.reshape(-1, 2) * 65535), 0, 65535).astype(np.uint32)
        rec[:, 6] = np.where(has, q[:, 0] | q[:, 1] << 16, 0xffffffff); rec[:, 7] = np.repeat(s.M[o], 3); V, idx = np.unique(rec, axis=0, return_inverse=True); idx = idx.ravel(); first = np.full(len(V), len(idx), np.int64); np.minimum.at(first, idx, np.arange(len(idx))); w = np.argsort(first); back = np.empty(len(V), np.int64); back[w] = np.arange(len(V)); V, idx = V[w], back[idx].astype('<u4')
        ends = np.nonzero(np.diff(inv))[0] + 1; a = np.concatenate([[0], ends]); b = np.concatenate([ends, [n]]); C = np.zeros(len(a), CHUNK); k = uq[inv[a]]; C['first'], C['count'], C['cls'], C['part'], C['probe'] = a * 3, (b - a) * 3, k[:, 0], k[:, 1], k[:, 2]; C['reach'] = REACH[k[:, 3]] * (.8 if s.name == 'flat' else 1)
        lo, hi = P.min(1), P.max(1); C['lo'], C['hi'] = np.minimum.reduceat(lo, a), np.maximum.reduceat(hi, a)
        d = struct.pack('<4s11I', b'KWLD', 3, len(V), len(idx), len(C), len(s.mats), len(s.solids), len(s.lights), len(s.probes), len(s.parts), 0, 0) + V.tobytes() + idx.tobytes() + C.tobytes() + s.mats.astype('<f4').tobytes() + s.solids.tobytes() + s.lights.tobytes() + s.probes.tobytes() + b''.join(struct.pack('<24s', p.encode()) for p in s.parts)
        out = path or f'{A}/{s.name}.kwld'; open(out, 'wb').write(d); up = out.replace('.kwld', '.lift'); open(up, 'wb').close() if os.path.exists(up) or path is None else None
        print(s.name, n, 'triangles', len(V), 'corners', len(C), 'pieces', len(s.mats), 'materials', len(s.solids), 'solids', round(len(d) / 1e6, 1), 'MB')
# what a material consists of: see pack_world.pack_mats
TINT, EMIT, WEAR, GLOSS, TEX, BLINK = slice(0, 4), slice(4, 8), slice(8, 16), slice(16, 20), slice(20, 24), slice(24, 32)
def tex(m): return m[TEX].view('<i4')
