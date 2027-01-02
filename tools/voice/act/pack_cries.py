# The cries of the one voice take the place of the old ones: pack_cries.py <folder of cries.py> <folder of sounds*.pack> <out>
# Noises and layers stay as they are, byte for byte; so do the old cries of a sort that there are no new ones of.
import collections, glob, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.dirname(HERE)]
from pack import names, split
from pack_takes import even, seconds, small
CRY = 3
raw, old, out = sys.argv[1:4]
d = b''.join(open(f'{old}/sounds{i or ""}.pack', 'rb').read() for i in range(9) if os.path.exists(f'{old}/sounds{i or ""}.pack'))
n = struct.unpack_from('<I', d, 4)[0]; assert d[:4] == b'KSN4'
rows = [struct.unpack_from('<IIfHBBBBBB', d, 8 + 20 * i) for i in range(n)]; at = 8 + 20 * n; k = struct.unpack_from('<I', d, at)[0]; at += 4; heads = []
for _ in range(k): m = struct.unpack_from('<I', d, at)[0]; heads.append(d[at + 4:at + 4 + m]); at += 4 + m
if os.environ.get('KBPS'):
    for f in glob.glob(raw + '/*.ogg'): small(f)
V = names('Voice'); new, there, heads_ = [], collections.defaultdict(set), {}
for f in sorted(glob.glob(raw + '/*.ogg')):
    m = re.match(r'([A-Za-z]+)_(m)\d', os.path.basename(f))
    if not m or m[1] not in V: continue
    o = even(open(f, 'rb').read()); s = seconds(o)
    if 0.12 < s < 6:
        h, body = split(o); q = h.index(b'OpusHead'); h = heads_.setdefault(h[q:q + 19], h)                  # the same kind of stream: one beginning will do for all of them
        new.append((V.index(m[1]), s, h, body)); there[V.index(m[1])].add(0)
full = set(there)
clips = [(r[4], r[3], r[5], r[6], r[2], heads[r[7]], d[r[0]:r[0] + r[1]], r[8], r[9]) for r in rows if not (r[4] == CRY and r[3] in full)]
clips += [(CRY, i, 0, 0, s, h, b, 0, 0) for i, s, h, b in new]
H = {}
for c in clips: H.setdefault(c[5], len(H))
assert len(H) < 256
shared = struct.pack('<I', len(H)) + b''.join(struct.pack('<I', len(h)) + h for h in H); pos = 8 + 20 * len(clips) + len(shared); idx = b''
for kind, i, fam, who, s, h, b, nd, od in clips: idx += struct.pack('<IIfHBBBBBB', pos, len(b), s, i, kind, fam, who, H[h], nd, od); pos += len(b)
data = b'KSN4' + struct.pack('<I', len(clips)) + idx + shared + b''.join(c[6] for c in clips); size = 90 << 20
for i in range(0, len(data), size): open(f'{out}/sounds{i // size or ""}.pack', 'wb').write(data[i:i + size])
print(len([1 for c in clips if c[0] == CRY]), 'cries,', len(full), 'sorts, the old ones stay for', [V[r] for r in sorted({r[3] for r in rows if r[4] == CRY} - full)], f'{len(data) / 1e6:.1f} MB')
