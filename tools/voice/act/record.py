# Records everything they say, acted, by the one voice that all of them have, the first one (first.py): record.py <folder of references, *.pt> <out folder> [part/parts]
# What is needed first comes first: occasions (pain, fear, the hand), then what they say to and about people, then all other conversations, one
# sentence of every meaning before the next one of it. Every sentence is played in up to four ways; the one stays that lives and is most like the first
# voice. It can be stopped at any time and goes on where it was.
#   out/<name>.ogg  the recording as the game plays it, 48 kHz, only the silence at both ends cut off, as loud as that is said       out/<part>.txt  one line each: name, what it measured
import collections, io, os, re, sys, time, zlib
import numpy as np, torch, soundfile as sf
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.dirname(HERE)]
import script, talk
from lines import T, NUMBERS, spoken
from direct import direct, scene
VOICES = 'm'                                                          # one voice for everybody (REQUIREMENTS 689); who of them says it changes the words, not the voice
TAKES = dict.fromkeys('fright beg scream burn ache panic weep wail fury dying fall'.split(), 2)
HUMAN = 'OfHuman OfHumanBack HuCall HuWhy HuWish Pain Dread Alarm Echo Mourn MournBack Odd'.split()

# which feeling of the first recordings is the nearest to a scene
OF = dict(fright='Fear', beg='Fear', fall='Fear', burn='Fear', scream='Fear', panic='Fear', ache='Sad', weep='Sad', wail='Sad', sorrow='Sad', numb='Sad', dying='Sad', ill='Sad', sorry='Sad', fury='Angry', anger='Angry', threat='Angry', sneer='Angry', urge='Angry',
          foul='Disgust', joy='Happy', glad='Happy', fond='Happy', proud='Happy', fun='Happy', song='Happy', start='Surprise', wonder='Surprise')
WILD = set('fright beg scream burn panic weep wail fury dying fall start spent toil hush plan song'.split())      # a throat that screams, sobs or whispers is no longer quite itself

def name(text, v): return f'{zlib.crc32(text.encode()):08x}{len(text):02x}_{v}'

def jobs():
    """rank, name, voice, words, how it is played"""
    said = {}
    def add(rank, kind, topic, who, style, text, loud):
        n = name(text, VOICES)
        if n not in said or rank < said[n][0]: said[n] = (rank, n, VOICES, text, kind, topic, '.', style, loud)
    names = list(T)
    for kind, i, who, nd, od, style, w, p, loud, text in script.rows():
        who = '.'
        if kind == script.SPOKEN:
            s = scene('line', names[i], style, text); add((0 if s in TAKES or names[i].startswith('Human') else 1, i % 7), 'line', names[i], who, style, text, loud)
        elif kind == script.NAME: add((2, 0), 'name', 'Name', '.', 'Neutral', text, 0)
    n = collections.Counter()
    for m, a, who, st, text, _ in talk.LINES:
        n[m, a, who] += 1; k = n[m, a, who]
        add((3 if m in HUMAN and k < 5 else 4 + (k + 1) // 2, k), 'talk', m, who, st[0], text, 1 if m in ('BreakOff', 'NoForgive') else 0)
    return sorted(said.values())

def trim(x, sr=48000):
    k = sr // 50; e = np.sqrt(np.convolve(x ** 2, np.ones(k) / k, 'same')); on = np.where(e > max(e.max() * 0.012, 0.0008))[0]
    if not len(on): return x[:0]
    x = x[max(0, on[0] - sr // 50):on[-1] + sr // 12].copy(); n = sr // 200; x[:n] *= np.linspace(0, 1, n); x[-n * 4:] *= np.linspace(1, 0, n * 4)
    return x

# How loud a sentence is on the whole; what is near or far, behind a wall or in the hand is the game's own affair.
LOUD = dict(scream=0.17, burn=0.15, fright=0.14, fury=0.15, panic=0.13, wail=0.13, fall=0.14, start=0.13, beg=0.11, anger=0.11, urge=0.11, toil=0.11, ache=0.10, glad=0.095, joy=0.11, fun=0.10, proud=0.10,
            vow=0.095, weep=0.08, spent=0.08, foul=0.09, uneasy=0.07, sorrow=0.065, shame=0.065, muse=0.055, ill=0.055, plan=0.05, numb=0.05, sleepy=0.05, dying=0.045, hush=0.042)
RATE = 24000                                                          # bits a second: speech over the whole range of hearing, a third of what it took before (REQUIREMENTS 695)
def write(path, y, s, opus=True):
    loud = np.abs(y) > np.abs(y).max() * 0.05; g = LOUD.get(s, 0.085) / float(np.sqrt((y[loud] ** 2).mean())); y = y * min(g, 0.97 / float(np.abs(y).max()))      # the whole of it by one factor: nothing is squeezed
    sf.write(path + '.tmp', y, 48000, format='OGG', **(dict(subtype='OPUS', compression_level=1 - (RATE - 6000) / 250000) if opus else dict(subtype='VORBIS', compression_level=0.6))); os.replace(path + '.tmp', path + '.ogg')

def feel(x, sr=48000):
    """without ears: median pitch, how far the melody moves (semitones), loudness in motion (dB), share of breath"""
    y = x[:len(x) // 4 * 4].reshape(-1, 4).mean(1); r = sr // 4; w, h = int(r * 0.032), int(r * 0.010); f, e, br = [], [], []
    if len(y) < w * 3: return 0, 0, 0, 0
    lo, hi = r // 600, r // 70; win = np.hanning(w)
    for i in range(0, len(y) - w, h):
        q = y[i:i + w] * win; p = float(np.sqrt((q ** 2).mean())); e.append(p)
        s = np.fft.rfft(q, 1024); a = np.fft.irfft(np.abs(s) ** 2)[:hi + 2]; a = a / (a[0] + 1e-12); k = lo + int(np.argmax(a[lo:hi])); f.append(r / k if a[k] > 0.42 else 0); br.append(a[k] < 0.25)
    e = np.array(e); on = e > e.max() * 0.03; f = np.array(f); v = (f > 0) & on
    if v.sum() < 4: return 0, 0, float(np.std(20 * np.log10(e[on] + 1e-9))), 1
    st = 12 * np.log2(f[v] / 100); m = np.median(st); st = st[np.abs(st - m) < 14]
    return float(np.median(f[v])), float(st.std()), float(np.std(20 * np.log10(e[on] + 1e-9))), float((np.array(br) & on).sum() / on.sum())

class Ear:
    """how much like the first voice a recording sounds: 1 is that voice itself; its own recordings among each other come to 0.86 and more"""
    def __init__(s, mid):
        import transformers
        s.m = transformers.WavLMForXVector.from_pretrained('microsoft/wavlm-base-plus-sv').eval(); s.x = transformers.AutoFeatureExtractor.from_pretrained('microsoft/wavlm-base-plus-sv'); s.mid = mid
    @torch.inference_mode()
    def who(s, y, sr=48000):
        import torchaudio
        q = torchaudio.functional.resample(torch.from_numpy(np.asarray(y, np.float32)), sr, 16000).numpy(); q = np.pad(q, (0, max(0, 8000 - len(q)))); e = s.m(**s.x(q, sampling_rate=16000, return_tensors='pt')).embeddings[0]; return e / e.norm()
    def like(s, y): return float(s.mid @ s.who(y))

if __name__ == '__main__':
    from actor import *
    refs, out = sys.argv[1:3]; part, parts = (int(x) for x in (sys.argv[3] if len(sys.argv) > 3 else '0/1').split('/')); os.makedirs(out, exist_ok=True)
    N = int(os.environ.get('BATCH', 16)); a = actor(int(os.environ.get('THREADS', 4))); J = jobs(); have = {f[:-4] for f in os.listdir(out) if f.endswith('.ogg')}
    J = [j for i, j in enumerate(J) if i // 64 % parts == part and j[1] not in have]; print(len(J), 'to record', flush=True)
    bad = collections.Counter(open(f'{out}/{part}_bad.txt').read().split()) if os.path.exists(f'{out}/{part}_bad.txt') else collections.Counter()      # could not be understood (check.py): another try
    dec = a.codec.decode_latent; ear = Ear(torch.load(f'{refs}/mid.pt'))
    log = open(f'{out}/{part}.txt', 'a'); t0, sec = time.time(), 0.0
    PART = 96
    # Every sentence is played once. Where that came out flat, or ran away, it is played again, up to three times, and the one that lives most stays.
    def play(some, best):
        some.sort(key=lambda j: (j[0], j[1], j[8]))
        for b in range(0, len(some), N):
            B_ = some[b:b + N]; got = []
            a.codec.decode_latent = lambda z: (got.append(z[0].clone()), dec(z))[1]
            try: R = a.synthesize_batch([SamplingRequest(text=x, ref_latent=f"{refs}/{OF.get(s, 'Neutral')}.pt", style_caption=whole, seed=zlib.crc32(n.encode()) + (k + 3 * bad[n]) * 7919 & 0x7fffffff, duration_scale=pace) for _, n, v, _, s, x, whole, pace, k in B_])
            except Exception as e: print('FAILED', B_[0][3], repr(e)[:200], flush=True); continue
            for (_, n, v, text, s, x, whole, pace, k), r, z in zip(B_, R, got):
                y = trim(r.audio.squeeze().float().numpy()); f = feel(y); syl = max(2, len(re.sub(r'[、。…！？ー\s]', '', text)))
                if len(y) < 48000 * 0.12: continue
                odd = len(y) / 48000 > 1.6 + syl * 0.42 or len(y) / 48000 < syl * 0.045
                like = ear.like(y) if len(y) > 24000 else 0.9          # a cry of half a second says nothing about who it is
                score = min(f[1], 6.0) + 0.35 * f[2] + 3.0 * min(f[3], 0.3) + 60 * min(like, 0.93 if s not in WILD else 0.86) - 100 * odd
                if n not in best or score > best[n][0]: best[n] = (score, y, like, s, text, f, odd)
    for at in range(0, len(J), PART):
        def take(k):
            for rank, n, v, text, kind, topic, who, style, loud in J[at:at + PART]:
                s = scene(kind, topic, style, text) if kind != 'name' else 'talk'
                if k and n in best and not best[n][6] and best[n][2] >= (0.80 if s in WILD else 0.89) and best[n][5][1] >= (4.4 if s in TAKES else 2.6 if kind != 'name' else 0): continue
                x, whole, pace = direct(kind, topic, who, style, text, loud, k); yield len(text), n, v, text, s, x, whole if k != 2 else None, pace, k      # the third time nobody tells him how: that is nearest to the voice itself
        best = {}
        for k in range(4): play(list(take(k)), best)
        for n, (score, y, like, s, text, f, odd) in best.items():
            write(f'{out}/{n}', y, s); sec += len(y) / 48000
            log.write('\t'.join([n, s, *(f'{q:.2f}' for q in (len(y) / 48000, *f)), str(int(odd)), f'{like:.3f}', text]) + '\n')
        log.flush()
        print(at + PART, len(J), f'{sec / 60:.1f} min of voice, {(time.time() - t0) / max(sec, 1):.2f} s for a second of it', flush=True)
    print('DONE', part, flush=True)
