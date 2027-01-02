# Packs the recordings for the game: pack_takes.py <folder of record.py> <folder for the packs>
#   assets/takes<n>.pack, read by native/src/audio/takes.h. The recordings go in as they are: nothing is coded twice. They are Opus: of the files only
#   the packets are kept, each with its length before it.
import collections, glob, os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.dirname(HERE)]
import numpy as np
import record
from record import VOICES
from takes import key
LOOSE = set('scream burn fright wail panic dying fall'.split())          # as in check.py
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
    return (struct.unpack_from('<q', d, last + 6)[0] - 312) / 48000

def packets(d):
    """an Ogg file with Opus in it: samples to leave out at the beginning, samples on the whole, the packets"""
    at, part, out, end = 0, b'', [], 0
    while at < len(d):
        n = d[at + 26]; lace = d[at + 27:at + 27 + n]; q = at + 27 + n; end = max(end, struct.unpack_from('<q', d, at + 6)[0])
        for v in lace:
            part += d[q:q + v]; q += v
            if v < 255: out.append(part); part = b''
        at = q
    assert out[0][:8] == b'OpusHead' and out[1][:8] == b'OpusTags'; skip = struct.unpack_from('<H', out[0], 10)[0]
    return skip, end - skip, out[2:]
def bare(d):
    skip, n, P = packets(d); assert len(P) < 65536 and max(map(len, P)) < 32768
    return n / 48000, struct.pack('<HHI', skip, len(P), n) + b''.join(bytes([len(p)]) if len(p) < 128 else bytes([128 | len(p) >> 8, len(p) & 255]) for p in P) + b''.join(P)

def small(p):
    """A-80: a small, plain sound is enough; once more through the coder, a third of the size"""
    import soundfile as sf
    x, sr = sf.read(p, dtype='float32')
    if sr != 24000:
        from scipy.signal import resample_poly
        x = resample_poly(x, 1, sr // 24000).astype('float32')
    sf.write(p + '.s', x, 24000, format='OGG', subtype='OPUS', compression_level=1 - (float(os.environ.get('KBPS', 12)) * 1000 - 6000) / 250000); os.replace(p + '.s', p)
if __name__ == '__main__':
    raw, out = sys.argv[1:3]
    if os.environ.get('KBPS'):
        from multiprocessing import Pool
        with Pool(4) as q: q.map(small, sorted(glob.glob(f'{raw}/*.ogg')), 64)
    seen, now, files, size, lost = set(), [], [], 0, 0
    # what the second pair of ears cannot make out even the third time stays out (check.py): the game then takes another sentence
    kind, w = {}, {}
    for p in glob.glob(f'{raw}/*.txt'):
        part = os.path.basename(p)[:-4]
        if part.isdigit():
            for l in open(p): c = l.split('\t'); kind[c[0]] = c[1]
        elif part.endswith('_heard'):
            for l in open(p): c = l.split('\t'); w[c[0]] = float(c[1])
    unclear = {n for n, x in w.items() if x > 0.8 and kind.get(n) not in LOOSE}; mute = set()
    for rank, n, v, text, *_ in record.jobs():
        q = (*key(text), VOICES.index(v))
        if q in seen: continue
        if not os.path.exists(f'{raw}/{n}.ogg'): lost += 1; continue
        if n in unclear: mute.add(n); continue
        try: sec, d = bare(open(f'{raw}/{n}.ogg', 'rb').read()); assert len(d) > 200
        except (IndexError, AssertionError, struct.error): lost += 1; print('broken:', n); continue                  # cut off while it was being written
        if not 0.12 <= sec <= 2.9 + 0.16 * len(text.encode()): mute.add(n); continue              # it ran away, or broke off at once
        seen.add(q)
        if size + len(d) > FILE: files.append(now); now, size = [], 0
        now.append((q, sec, d)); size += len(d)
    files.append(now); print(len(seen), 'recordings,', lost, 'not yet made,', len(mute), 'left out because nobody would understand them')
    for i, now in enumerate(files):
        rows = [(k, end, v, 0, sec, len(d)) for (k, end, v), sec, d in now]; body = [d for *_, d in now]; at = 8 + 32 * len(rows)
        with open(f'{out}/takes{i}.pack.new', 'wb') as f:
            f.write(b'KTK2' + struct.pack('<I', len(rows)))
            for k, end, v, h, sec, n in rows: f.write(struct.pack('<QQIfBBBBI', k, at, n, sec, end, v, 0, h, i)); at += n
            [f.write(b) for b in body]
        os.replace(f'{out}/takes{i}.pack.new', f'{out}/takes{i}.pack')
        print(f'takes{i}.pack', len(rows), round(sum(r[4] for r in rows) / 3600, 2), 'h', os.path.getsize(f'{out}/takes{i}.pack') >> 20, 'MB', flush=True)
