# Packs the words an eraser can read into one file: python3 dict.py <open_jtalk_dic_utf_8-1.11> <out>
# What goes in: the NAIST Japanese dictionary as it comes with Open JTalk (see COPYING.naist-jdic), without the names of people, firms and small places.
# Layout, little endian: "KDIC", counts, hash table of the spellings, entries, classes, readings, cost of one class after another, kinds of characters, unknown words.
import sys, numpy as np
D, OUT = sys.argv[1] + '/', sys.argv[2]
def load(n):
    b = open(D + n, 'rb').read(); ds, ts, fs = (int(x) for x in np.frombuffer(b, '<u4', 9)[6:9]); o = 72
    return np.frombuffer(b, '<i4', ds // 4, o).reshape(-1, 2), np.frombuffer(b, np.dtype([('l', '<u2'), ('r', '<u2'), ('p', '<u2'), ('c', '<i2'), ('f', '<u4'), ('x', '<u4')]), ts // 16, o + ds), b[o + ds + ts:o + ds + ts + fs]
def entries(n):                                # walks the double array breadth first
    da, tok, feat = load(n); base, check = da[:, 0], da[:, 1]; N = len(da); B = np.array([base[0]], np.int64); pre = [b'']; out = []
    while len(B):
        ok = B < N; t = np.zeros(len(B), bool); t[ok] = (check[B[ok]] == B[ok]) & (base[B[ok]] < 0)
        for i in np.nonzero(t)[0]:
            v = -int(base[B[i]]) - 1
            for q in tok[v >> 8:(v >> 8) + (v & 255)]: j = int(q['f']); out.append((pre[i], int(q['l']), int(q['r']), int(q['c']), feat[j:feat.index(b'\0', j)].decode()))
        nb, nk = [], []
        for c in range(256):
            p = B + c + 1; ok = p < N; g = np.zeros(len(B), bool); g[ok] = (check[p[ok]] == B[ok]) & (base[p[ok]] >= 0); k = np.nonzero(g)[0]
            if len(k): nb.append(base[p[k]].astype(np.int64)); nk += [pre[i] + bytes([c]) for i in k]
        B = np.concatenate(nb) if nb else np.zeros(0, np.int64); pre = nk
    return out
words = [e for e in entries('sys.dic') if ',固有名詞,' not in e[4] or ',地域,国,' in e[4]]
unk = entries('unk.dic')
classes, cid, feats, fid = [], {}, bytearray(), {}
def cls(l, r, f):
    k = (l, r, ','.join(f.split(',')[:6]))
    if k not in cid: cid[k] = len(classes); classes.append(k)
    return cid[k]
def kana(s): return b''.join(bytes([0x80 + ord(c) - 0x30A0]) if 0x30A0 <= ord(c) < 0x3100 else b'\1' if c == '’' else c.encode() if ord(c) < 128 else b'\2' + c.encode().rjust(3, b' ') for c in s)
def feat(w, f):
    q = f.split(',')[6:]; orig, read, pron, acc, chain = (q + [''] * 5)[:5]
    b = (b'' if orig.encode() == w else orig.encode()) + b'\0' + kana(read) + b'\0' + (b'' if pron == read else kana(pron)) + b'\0' + acc.encode() + b'\0' + chain.encode() + b'\0'
    if b not in fid: fid[b] = len(feats); feats.extend(b)
    return fid[b]
def h64(b):
    h = 0xcbf29ce484222325
    for c in b: h = ((h ^ c) * 0x100000001b3) & 0xffffffffffffffff
    return h ^ h >> 29
keys = {}
for e in words: keys.setdefault(e[0], []).append(e)
toks = []
def put(es):
    at = len(toks); toks.extend((cls(l, r, f), c, feat(w, f)) for w, l, r, c, f in es); assert len(es) < 256; return at << 8 | len(es)
bits = 20; mask = (1 << bits) - 1; assert len(keys) < .6 * (1 << bits)
table = np.zeros((1 << bits, 2), '<u4')
for k in keys:
    h = h64(k); i = h & mask
    while table[i, 1]: i = (i + 1) & mask
    table[i] = (h >> 32, put(keys[k]))
c = open(D + 'char.bin', 'rb').read(); nc = int(np.frombuffer(c, '<u4', 1)[0]); names = [c[4 + 32 * i:36 + 32 * i].split(b'\0')[0] for i in range(nc)]; cmap = np.frombuffer(c, '<u4', 0xffff, 4 + 32 * nc)
kinds, idx = np.unique(cmap, return_inverse=True); assert len(kinds) < 256
u = [put([e for e in unk if e[0] == n]) for n in names]
m = open(D + 'matrix.bin', 'rb').read(); ls, rs = (int(x) for x in np.frombuffer(m, '<u2', 2))
names6 = bytearray(); ctab = []
for l, r, p in classes: ctab.append((l, r, len(names6))); names6 += p.encode() + b'\0'
def pad(b): return bytes(b) + b'\0' * (-len(b) % 8)
parts = [table.tobytes(), pad(np.array([(a, c, f) for a, c, f in toks], np.dtype([('k', '<u2'), ('c', '<i2'), ('f', '<u4')])).tobytes()), pad(np.array(ctab, np.dtype([('l', '<u2'), ('r', '<u2'), ('n', '<u4')])).tobytes()), pad(names6), pad(feats),
         pad(m[4:]), pad(np.array(kinds, '<u4').tobytes()), pad(idx.astype(np.uint8).tobytes() + b'\0'), pad(np.array(u, '<u4').tobytes())]
head = np.array([0x4349444B, 1, bits, len(toks), len(classes), ls, rs, len(kinds), nc, len(parts)] + [len(p) for p in parts], '<u4').tobytes()
open(OUT, 'wb').write(head + b'\0' * (128 - len(head)) + b''.join(parts))
print(len(keys), 'spellings', len(toks), 'entries', len(classes), 'classes', [len(p) >> 10 for p in parts], 'KB')
