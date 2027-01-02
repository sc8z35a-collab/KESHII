"""Denoising with Open Image Denoise: light maps (one value per texel) and small panoramas."""
import numpy as np


def fill(v, m, steps=6):
    """Grows the charts outwards so that nothing dark bleeds in."""
    v, m = v.copy(), m.copy()
    for _ in range(steps):
        s, c = np.zeros_like(v), np.zeros(v.shape, np.float32)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1), (1, -1), (-1, 1), (-1, -1)):
            q = np.roll(m, (dy, dx), (0, 1))
            s += np.where(q, np.roll(v, (dy, dx), (0, 1)), 0)
            c += q
        n = ~m & (c > 0)
        v[n] = s[n] / c[n]
        m |= n
    return v


_dev = None


def _run(rgb, kind):
    """the library itself (Ubuntu: libopenimagedenoise-dev), through its C interface"""
    import ctypes as C, ctypes.util
    global _dev
    import glob, os, site
    q = ctypes.util.find_library('OpenImageDenoise') or next(iter(sorted(glob.glob(os.path.join((site.getsitepackages() or ['.'])[0], 'bpy', '**', 'libOpenImageDenoise.so*'), recursive=True))), None); L = C.CDLL(q)
    P, Z = C.c_void_p, C.c_size_t
    for f, r, t in (('oidnNewDevice', P, [C.c_int]), ('oidnCommitDevice', None, [P]), ('oidnNewFilter', P, [P, C.c_char_p]), ('oidnSetSharedFilterImage', None, [P, C.c_char_p, P, C.c_int, Z, Z, Z, Z, Z]), ('oidnCommitFilter', None, [P]),
                    ('oidnExecuteFilter', None, [P]), ('oidnReleaseFilter', None, [P]), ('oidnGetDeviceError', C.c_int, [P, C.POINTER(C.c_char_p)])):
        q = getattr(L, f); q.restype, q.argtypes = r, t
    flag = getattr(L, 'oidnSetFilterBool', None) or L.oidnSetFilter1b; flag.restype, flag.argtypes = None, [P, C.c_char_p, C.c_bool]
    kind = 'RT'                                      # the one inside bpy knows only this one (the light maps are as hdr pictures to it)
    h, w = rgb.shape[:2]
    a = np.ascontiguousarray(rgb.astype(np.float32)); out = np.empty_like(a)
    if _dev is None:                                 # one for all: each of them keeps a hundred megabytes and more
        _dev = L.oidnNewDevice(0); L.oidnCommitDevice(_dev)
    f = L.oidnNewFilter(_dev, kind.encode())
    for n, q in ((b'color', a), (b'output', out)): L.oidnSetSharedFilterImage(f, n, q.ctypes.data, 3, w, h, 0, 0, 0)
    if kind == 'RT': flag(f, b'hdr', True)
    L.oidnCommitFilter(f); L.oidnExecuteFilter(f); m = C.c_char_p(); e = L.oidnGetDeviceError(_dev, C.byref(m)); L.oidnReleaseFilter(f)
    if e: raise RuntimeError(m.value)
    return out


def clean(v, m):
    a = fill(v, m, 4)
    h, w = a.shape
    out = np.empty_like(a)
    T, B = 1024, 48                                  # in tiles: memory
    for y in range(0, h, T):
        for x in range(0, w, T):
            y0, x0, y1, x1 = max(0, y - B), max(0, x - B), min(h, y + T + B), min(w, x + T + B)
            r = _run(np.repeat(a[y0:y1, x0:x1, None], 3, 2), 'RTLightmap').mean(2)
            out[y:y + T, x:x + T] = r[y - y0:y - y0 + T, x - x0:x - x0 + T]
    return fill(np.where(m, out, 0), m, 8)


def clean3(a):
    w = a.shape[1]
    b = np.concatenate([a[:, -32:], a, a[:, :32]], 1)
    return _run(b, 'RT')[:, 32:32 + w]
