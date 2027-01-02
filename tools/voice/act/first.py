# The first voice (REQUIREMENTS 277, 579, 689): everybody speaks with the one voice of the first recordings, M1 of data/voice.
#   first.py <folder with *_M1.opus> <out folder>      one reference for each feeling, as the actor's codec hears it: <feeling>.pt, and what it was made of
import glob, os, random, sys
import numpy as np, torch, soundfile as sf
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.dirname(HERE)]
FEEL = 'Neutral Angry Disgust Fear Happy Sad Surprise'.split()
def load(p):
    x, sr = sf.read(p, dtype='float32', always_2d=True); return x.mean(1), sr
def lively(x, sr):
    """long enough, no silence inside, a melody that moves"""
    from record import feel
    import torchaudio
    y = torchaudio.functional.resample(torch.from_numpy(x), sr, 48000).numpy(); f = feel(y); return f, len(y) / 48000
def pick(folder, want=8, seed=3):
    """those of each feeling that are in the middle of it: no odd ones"""
    from lines import T
    by = {k: [] for k in FEEL}
    for p in sorted(glob.glob(folder + '/*_M1.opus')):
        t = os.path.basename(p).rsplit('_', 2)[0]
        if t in T: by[T[t][0]].append(p)
    out = {}
    for k, v in by.items():
        r = random.Random(seed); r.shuffle(v); c = []
        for p in v[:140]:
            x, sr = load(p); f, sec = lively(x, sr)
            if 1.6 < sec < 5.0 and f[0] > 0: c.append((p, f, sec))
        m = np.median([np.log(f[0]) for _, f, _ in c]); c = [q for q in c if abs(np.log(q[1][0]) - m) < 0.16]; c.sort(key=lambda q: -q[1][1]); c = c[:max(want * 3, 1)]; r.shuffle(c)
        out[k] = [q[0] for q in c[:want]]
    return out
if __name__ == '__main__':
    import irodori_codec; folder, out = sys.argv[1:3]; os.makedirs(out, exist_ok=True); co = irodori_codec.load()
    for k, v in pick(folder).items():
        z = []
        for p in v:
            x, sr = load(p); q = co.encode_waveform(torch.from_numpy(x)[None, None], sr)[0]; z.append(q[:int(len(x) / sr * 25) + 1])
        z = torch.cat(z)[:700].float().cpu(); torch.save(z.clone(), f'{out}/{k}.pt'); print(k, len(v), round(len(z) / 25, 1), 's', [os.path.basename(p)[:-8] for p in v], flush=True)
    # and what it is like on the whole, for comparing (record.py, Ear)
    from record import Ear
    e = Ear(None); r = random.Random(5); F = sorted(glob.glob(folder + '/*_M1.opus')); r.shuffle(F); V = torch.stack([e.who(*load(p)) for p in F[:240]]); mid = V[:160].mean(0); mid /= mid.norm(); torch.save(mid, f'{out}/mid.pt')
    q = sorted(float(mid @ v) for v in V[160:]); print('its own recordings are like it:', 'least %.3f, a tenth below %.3f, middle %.3f' % (q[0], q[8], q[40]))
