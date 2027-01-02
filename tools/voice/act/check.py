# Listens to the recordings before they go into the game (REQUIREMENTS 659): check.py <folder of record.py> <part> [seconds it may take]
# A second pair of ears (Whisper small, by faster-whisper) writes down what it hears; both sentences are turned into their sounds and compared.
# What cannot be made out is thrown away, and record.py plays it anew, another way, twice at most. Screams and sobs need not be understood.
#   <part>_heard.txt  name, share of wrong sounds, what was heard          <part>_bad.txt  names that were thrown away, once for each time
import collections, os, re, sys, time
LOOSE = set('scream burn fright wail panic dying fall'.split())
def sounds(t, kks):
    t = re.sub(r'\[[^\]]*\]', '', t); t = ''.join(x['hira'] for x in kks.convert(t))
    t = re.sub(r'[^ぁ-んー]', '', t).replace('ー', '').replace('っ', '')
    return t.translate(str.maketrans('ぁぃぅぇぉゃゅょゎづぢを', 'あいうえおやゆよわずじお'))
def wrong(a, b):
    p = list(range(len(b) + 1))
    for i, x in enumerate(a, 1):
        q = [i]
        for j, y in enumerate(b, 1): q.append(min(p[j] + 1, q[-1] + 1, p[j - 1] + (x != y)))
        p = q
    return p[-1] / max(len(a), 1)
def hear(path):                          # by itself: PyAV, which faster-whisper reads files with, has changed under it
    import numpy, soundfile
    from math import gcd
    from scipy.signal import resample_poly
    a, sr = soundfile.read(path, dtype='float32', always_2d=True); a = a.mean(1); g = gcd(sr, 16000)
    return numpy.asarray(resample_poly(a, 16000 // g, sr // g) if sr != 16000 else a, dtype=numpy.float32)
if __name__ == '__main__':
    import pykakasi
    from faster_whisper import WhisperModel
    raw, part, limit = sys.argv[1], sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 3000
    kks, ear, t0 = pykakasi.kakasi(), WhisperModel('small', device='cpu', compute_type='int8', cpu_threads=4), time.time()
    rows = {}
    for l in open(f'{raw}/{part}.txt'): c = l.rstrip('\n').split('\t'); rows[c[0]] = c
    H, B = f'{raw}/{part}_heard.txt', f'{raw}/{part}_bad.txt'
    done = {l.split('\t')[0] for l in open(H)} if os.path.exists(H) else set()
    bad = collections.Counter(l.strip() for l in open(B)) if os.path.exists(B) else collections.Counter()
    n = out = 0; total = 0.0
    with open(H, 'a') as h, open(B, 'a') as b:
        for name, c in rows.items():
            if name in done or not os.path.exists(f'{raw}/{name}.ogg'): continue
            if time.time() - t0 > limit: break
            seg, _ = ear.transcribe(hear(f'{raw}/{name}.ogg'), language='ja', beam_size=1, without_timestamps=True, condition_on_previous_text=False, temperature=0)
            heard = ''.join(s.text for s in seg).strip(); a = sounds(c[-1], kks); w = wrong(a, sounds(heard, kks)) if len(a) > 3 else 0.0
            n += 1; total += min(w, 1)
            if w > (0.95 if c[1] in LOOSE else 0.55) and bad[name] < 2: bad[name] += 1; out += 1; b.write(name + '\n'); os.remove(f'{raw}/{name}.ogg'); continue      # heard again when it has been played again
            h.write(f'{name}\t{w:.2f}\t{heard}\n')
    print(f'listened to {n}, {100 * total / max(n, 1):.0f}% of the sounds wrong, {out} thrown away')
