# Packs the recordings for the game: pack_takes.py <folder of record.py> <folder for the packs>
#   assets/takes<n>.pack, read by native/src/audio/takes.h. The recordings go in as they are: nothing is coded twice.
import collections, os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.dirname(HERE)]
import numpy as np
import record
from record import VOICES
from takes import key
from pack import split
FILE = 95 << 20                                                        # one file: a repository takes none above 100 MB, a package holds four of them

def crc_table():
    t = []
    for i in range(256):
        r = i << 24
        for _ in range(8): r = (r << 1 ^ 0x04c11db7 if r & 0x80000000 else r << 1) & 0xffffffff
        t.append(r)
    return t
CRC = crc_table()
def even(d):
    """the number of the stream is by chance; made 0, the first 4 kB of all of them are the same and are kept once"""
    d = bytearray(d); at = 0
    while at < len(d):
        n = d[at + 26]; size = 27 + n + sum(d[at + 27:at + 27 + n]); d[at + 14:at + 18] = b'\0' * 4; d[at + 22:at + 26] = b'\0' * 4; at += size      # the game does not look at the sums
    return bytes(d)
def seconds(d):
    """the last page says how many samples there are"""
    at = last = 0
    while at < len(d): last = at; at += 27 + d[at + 26] + sum(d[at + 27:at + 27 + d[at + 26]])
    return struct.unpack_from('<q', d, last + 6)[0] / 48000

if __name__ == '__main__':
    raw, out = sys.argv[1:3]; seen, now, files, size, lost = set(), [], [], 0, 0
    for rank, n, v, text, *_ in record.jobs():
        q = (*key(text), VOICES.index(v))
        if q in seen: continue
        if not os.path.exists(f'{raw}/{n}.ogg'): lost += 1; continue
        seen.add(q); d = even(open(f'{raw}/{n}.ogg', 'rb').read())
        if size + len(d) > FILE: files.append(now); now, size = [], 0
        now.append((q, seconds(d), d)); size += len(d)
    files.append(now); print(len(seen), 'recordings,', lost, 'not yet made')
    for i, now in enumerate(files):
        heads, body, rows = {}, [], []
        for (k, end, v), sec, d in now: h, d = split(d); rows.append((k, end, v, heads.setdefault(h, len(heads)), sec, len(d))); body.append(d)
        assert len(heads) < 256, len(heads)
        head = b''.join(struct.pack('<I', len(h)) + h for h in heads); at = 8 + 32 * len(rows) + 4 + len(head)
        with open(f'{out}/takes{i}.pack.new', 'wb') as f:
            f.write(b'KTK1' + struct.pack('<I', len(rows)))
            for k, end, v, h, sec, n in rows: f.write(struct.pack('<QQIfBBBBI', k, at, n, sec, end, v, 0, h, i)); at += n
            f.write(struct.pack('<I', len(heads)) + head); [f.write(b) for b in body]
        os.replace(f'{out}/takes{i}.pack.new', f'{out}/takes{i}.pack')
        print(f'takes{i}.pack', len(rows), round(sum(r[4] for r in rows) / 3600, 2), 'h', os.path.getsize(f'{out}/takes{i}.pack') >> 20, 'MB', flush=True)
