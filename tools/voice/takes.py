# Packs the recordings of all sentences for the game: assets/takes<n>.pack (native/src/audio/takes.h reads them).
#   takes.py <folder with the recordings> <folder for the packs> [list of all sentences in pieces, see pieces.py]
# Nothing is resampled and nothing is bent: 44.1 kHz as it was made, only the silence at both ends is cut off, the level made even within one
# recording as a whole, and coded at the highest quality that makes a difference to a loudspeaker.
import hashlib, os, struct, sys, wave
from concurrent.futures import ProcessPoolExecutor
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from lines import T, NUMBERS, spoken
import talk
from pack import ogg_, split
FILE = 180 << 20                                                       # one file; two of them fit into a package that can be handed over
QUALITY = 7
STYLES = ['Neutral', 'Angry', 'Disgust', 'Fear', 'Happy', 'Sad', 'Surprise']
# How loud a sentence is on the whole. What the game makes of it, near or far, is its own affair.
LEVEL = dict(Neutral=0.085, Angry=0.12, Disgust=0.09, Fear=0.10, Happy=0.10, Sad=0.07, Surprise=0.11)
MARKS = {'、': 4, '。': 0, '？': 1, '！': 2, '…': 3, '「': -1, '」': -1, '　': -1, ' ': -1, '・': -1}


def key(t):
    """the same as Takes::key: what is said, without the marks, and how it ends"""
    h, end, ask, any_ = 1469598103934665603, 0, False, False
    for c in t:
        if c in MARKS:
            if MARKS[c] >= 0: ask = any_ and ask or MARKS[c] == 1; any_ = True; end = 1 if ask else MARKS[c]
            continue
        for b in c.encode(): h = ((h ^ b) * 1099511628211) & (1 << 64) - 1
        end, any_, ask = 0, False, False
    return h, end


def wanted():
    """file, voice, words, style"""
    for t in T:
        for i, (_, text) in enumerate(T[t][3]):
            for v in (0, 1): yield f'{t}_{i:02d}_M{v + 1}.wav', v, text, T[t][0]
    for n in NUMBERS:
        for v in (0, 1): yield f'Name_{n:02d}_M{v + 1}.wav', v, spoken(n) + '、', 'Neutral'
    for m, a, who, st, line, v, f in talk.jobs(): yield f, v, line, st[0]


def clean(job):
    path, style = job
    with wave.open(path) as w: sr, x = w.getframerate(), np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float32) / 32768
    k = sr // 50; e = np.sqrt(np.convolve(x ** 2, np.ones(k) / k, 'same'))
    if not len(x) or e.max() < 0.004: return None
    on = np.where(e > max(e.max() * 0.022, 0.0012))[0]
    x = x[max(0, on[0] - sr // 60):on[-1] + sr // 18].copy()
    loud = np.abs(x) > np.abs(x).max() * 0.05
    g = LEVEL[style] / float(np.sqrt((x[loud] ** 2).mean())); g = min(g, 0.97 / float(np.abs(x).max())); x *= g      # the whole of it by one factor: nothing is squeezed
    n = sr // 200; x[:n] *= np.linspace(0, 1, n); x[-n * 3:] *= np.linspace(1, 0, n * 3)
    c = os.environ.get('KESHII_OGG'); h = c and f'{c}/t{hashlib.sha1(x.tobytes() + repr((sr, QUALITY)).encode()).hexdigest()}'
    if h and os.path.exists(h): d = open(h, 'rb').read()
    else:
        d = ogg_((x, sr, QUALITY))
        if h: open(f'{h}.{os.getpid()}', 'wb').write(d); os.replace(f'{h}.{os.getpid()}', h)
    return len(x) / sr, d


if __name__ == '__main__':
    raw, out = sys.argv[1:3]; seen, jobs, lost = {}, [], 0
    extra = [l.rstrip('\n').split('\t') for l in open(sys.argv[3])] if len(sys.argv) > 3 else []
    for f, v, text, style in list(wanted()) + [(f, int(v), t, s) for f, v, t, s in extra]:
        q = (*key(text), v)
        if q in seen: continue
        if not os.path.exists(f'{raw}/{f}'): lost += 1; continue
        seen[q] = f; jobs.append((q, f'{raw}/{f}', style))
    print(len(jobs), 'recordings,', lost, 'missing', flush=True)
    files, now, size = [], [], 0
    with ProcessPoolExecutor(int(os.environ.get('JOBS', 4))) as p:
        for (q, _, style), r in zip(jobs, p.map(clean, [j[1:] for j in jobs], chunksize=32)):
            if r is None: print('silent:', q); continue
            if size + len(r[1]) > FILE: files.append(now); now, size = [], 0
            now.append((q, style, *r)); size += len(r[1])
    files.append(now)
    for i, now in enumerate(files):
        heads, body, rows = {}, [], []
        for (k, end, v), style, sec, d in now:
            h, d = split(d); rows.append((k, end, v, STYLES.index(style), heads.setdefault(h, len(heads)), sec, len(d))); body.append(d)
        head = b''.join(struct.pack('<I', len(h)) + h for h in heads); at = 8 + 32 * len(rows) + 4 + len(head)
        with open(f'{out}/takes{i}.pack.new', 'wb') as f:
            f.write(b'KTK1' + struct.pack('<I', len(rows)))
            for k, end, v, st, h, sec, n in rows: f.write(struct.pack('<QQIfBBBBI', k, at, n, sec, end, v, st, h, i)); at += n
            f.write(struct.pack('<I', len(heads)) + head); [f.write(b) for b in body]
        os.replace(f'{out}/takes{i}.pack.new', f'{out}/takes{i}.pack')
        print(f'takes{i}.pack', len(rows), round(sum(r[5] for r in rows) / 3600, 2), 'h', os.path.getsize(f'{out}/takes{i}.pack') >> 20, 'MB', flush=True)
