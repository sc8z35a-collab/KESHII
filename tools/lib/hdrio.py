"""Minimal Radiance .hdr reader (new-style RLE)."""
import numpy as np


def read_hdr(path):
    b = open(path, 'rb').read()
    i = b.index(b'\n\n') + 2
    j = b.index(b'\n', i)
    t = b[i:j].split()
    h, w = int(t[1]), int(t[3])
    p = j + 1
    out = np.empty((h, w, 4), np.uint8)
    for y in range(h):
        if b[p] != 2 or b[p + 1] != 2:
            raise ValueError('flat scanline not supported')
        p += 4
        for c in range(4):
            x = 0
            row = out[y, :, c]
            while x < w:
                n = b[p]
                if n > 128:
                    n -= 128
                    row[x:x + n] = b[p + 1]
                    p += 2
                else:
                    row[x:x + n] = np.frombuffer(b, np.uint8, n, p + 1)
                    p += 1 + n
                x += n
    e = out[..., 3].astype(np.int32)
    s = np.ldexp(1.0, e - 136).astype(np.float32)
    s[e == 0] = 0
    return out[..., :3].astype(np.float32) * s[..., None]
