"""Block compression and the .ktx-like container the engine loads (KTEX)."""
import ctypes, os, struct, subprocess, tempfile, zlib
import numpy as np

_here = os.path.dirname(os.path.abspath(__file__))
_so = os.path.join(os.environ.get('KESHII_TMP', tempfile.gettempdir()), 'keshii_bc6h.so')
FMT = {'rgba8': 1, 'rgba8_srgb': 2, 'bc7': 3, 'bc7_srgb': 4, 'bc6h': 5, 'bc5': 6, 'bc4': 7, 'rgba16f': 8, 'r8': 9, 'rg8': 10}


def _lib():
    src = os.path.join(_here, 'bc6h.cpp')
    if not os.path.exists(_so) or os.path.getmtime(_so) < os.path.getmtime(src):
        subprocess.check_call(['g++', '-O3', '-march=native', '-ffast-math', '-fopenmp', '-shared', '-fPIC', src, '-o', _so])
    l = ctypes.CDLL(_so)
    l.bc6h_encode.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_void_p]
    return l


def pad4(a):
    h, w = a.shape[:2]
    return np.pad(a, ((0, -h % 4), (0, -w % 4)) + ((0, 0),) * (a.ndim - 2), 'edge')


def enc_bc6h(rgb):
    a = np.ascontiguousarray(pad4(rgb.astype(np.float32)[..., :3]))
    h, w = a.shape[:2]
    out = np.empty(h * w, np.uint8)
    _lib().bc6h_encode(a.ctypes.data, w, h, out.ctypes.data)
    return out.tobytes()


def _u8(a):
    return np.clip(a * 255 + 0.5, 0, 255).astype(np.uint8) if a.dtype != np.uint8 else a


def enc_bc7(rgba):
    import etcpak
    a = pad4(_u8(rgba))
    if a.shape[2] == 3:
        a = np.dstack([a, np.full(a.shape[:2], 255, np.uint8)])
    return etcpak.compress_bc7(np.ascontiguousarray(a).tobytes(), a.shape[1], a.shape[0])


def _chan(a):
    import etcpak
    a = pad4(_u8(a))
    z = np.zeros((a.shape[0], a.shape[1], 4), np.uint8)
    z[..., 3] = 255
    return a, z, etcpak


def enc_bc4(r):
    a, z, e = _chan(r if r.ndim == 2 else r[..., 0])
    for c in range(3):
        z[..., c] = a
    return e.compress_bc4(z.tobytes(), z.shape[1], z.shape[0])


def enc_bc5(rg):
    a, z, e = _chan(rg[..., :2])
    z[..., 0], z[..., 1] = a[..., 0], a[..., 1]
    return e.compress_bc5(z.tobytes(), z.shape[1], z.shape[0])


def down(a):
    h, w = a.shape[:2]
    a = a[:max(1, h // 2 * 2), :max(1, w // 2 * 2)].astype(np.float32)
    if h > 1:
        a = (a[0::2] + a[1::2]) * 0.5
    if w > 1:
        a = (a[:, 0::2] + a[:, 1::2]) * 0.5
    return a


def plain_bc4(a):
    """without etcpak: the two ends are the brightest and the darkest of every block"""
    h, w = a.shape; H, W = (h + 3) // 4 * 4, (w + 3) // 4 * 4; a = np.pad(np.clip(a * 255 + .5, 0, 255).astype(np.int32), ((0, H - h), (0, W - w)), 'edge'); b = a.reshape(H // 4, 4, W // 4, 4).transpose(0, 2, 1, 3).reshape(-1, 16); hi, lo = b.max(1), b.min(1)
    k = np.rint((hi[:, None] - b) * 7 / np.maximum(hi - lo, 1)[:, None]).astype(np.int64); k = np.where(k == 0, 0, np.where(k == 7, 1, k + 1)).astype(np.uint64); k[hi == lo] = 0; bits = np.zeros(len(b), np.uint64)
    for i in range(16): bits |= k[:, i] << np.uint64(3 * i)
    return np.concatenate([np.stack([hi, lo], 1).astype(np.uint8), np.stack([(bits >> np.uint64(8 * i)) & np.uint64(255) for i in range(6)], 1).astype(np.uint8)], 1).tobytes()


def encode(a, fmt):
    if fmt == 'bc6h':
        return enc_bc6h(a)
    if fmt in ('bc7', 'bc7_srgb'):
        return enc_bc7(a)
    if fmt == 'bc5':
        return enc_bc5(a)
    if fmt == 'bc4':
        try: import etcpak
        except ImportError: return plain_bc4(a if a.ndim == 2 else a[..., 0])
        return enc_bc4(a)
    if fmt == 'rgba16f':
        return a.astype(np.float16).tobytes()
    return _u8(a).tobytes()


def write_tex(path, img, fmt, mips=True, layers=1):
    """img: HxWxC array, or list of arrays (layers / cube faces). Layout: header, then per mip all layers."""
    L = img if isinstance(img, list) else [img]
    chain = [[np.asarray(x) if np.asarray(x).dtype != np.uint8 else np.asarray(x).astype(np.float32) / 255 for x in L]]
    bc = fmt.startswith('bc')
    while mips and max(chain[-1][0].shape[:2]) > 1:
        chain.append([down(x) for x in chain[-1]])
    h, w = chain[0][0].shape[:2]
    body = b''
    offs = []
    for m in chain:
        d = b''.join(encode(x, fmt) for x in m)
        offs.append((len(body), len(d)))
        body += d + b'\0' * (-len(d) % 16)
    hdr = struct.pack('<4s7I', b'KTEX', 1, FMT[fmt], w, h, len(chain), len(L), len(body))
    tab = b''.join(struct.pack('<II', *o) for o in offs)
    with open(path, 'wb') as f:
        f.write(hdr + tab + body)
    return len(hdr) + len(tab) + len(body)


def write_tex_mips(path, levels, fmt):
    """levels: list of mips, each a list of layers (already filtered, e.g. a prefiltered cube)."""
    h, w = levels[0][0].shape[:2]
    body, offs = b'', []
    for m in levels:
        d = b''.join(encode(np.asarray(x), fmt) for x in m)
        offs.append((len(body), len(d)))
        body += d + b'\0' * (-len(d) % 16)
    with open(path, 'wb') as f:
        f.write(struct.pack('<4s7I', b'KTEX', 1, FMT[fmt], w, h, len(levels), len(levels[0]), len(body)))
        f.write(b''.join(struct.pack('<II', *o) for o in offs) + body)
