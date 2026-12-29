# Cleans the voices, cuts the wordless cries out of the JVNV corpus and packs every sound of the game into one file.
#   pack.py <voice wavs> <effects> <jvnv_v1 dir> <out dir>       writes sounds.pack; also src/audio/topics.h (without arguments: only that)
import csv, os, re, struct, subprocess, sys, wave
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from scipy import signal as sg
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, '..', '..', 'native', 'src')
sys.path.insert(0, HERE)
from lines import T, NUMBERS
import talk

VSR = 24000
SHOUT = {'Halved', 'TearYou', 'Pinned2', 'Hot', 'HotHelp', 'BaleLost', 'BloodSee', 'PanicBig', 'WarnHand', 'WarnGun', 'Shot', 'CaughtThief', 'EyeGouge', 'EyeLost', 'DontDie', 'GriefNo', 'BoxWar', 'Retreat', 'Vacuum', 'Vow', 'Found', 'Rescue', 'Revenge', 'Thrown', 'Torn', 'Hurt', 'Scissors', 'Press', 'Panic', 'Fight', 'Flee', 'Rebel', 'Passed', 'BoxJoy', 'RoomTake', 'Shake', 'Stabbed', 'Run'}
HUSH = {'BoxWorry', 'BoxCalm', 'Faint', 'Nap', 'Study', 'GriefNumb', 'GriefTalk', 'LastWords', 'AllAlone', 'ShameLong', 'LeadAsk', 'Signal', 'NightCall', 'Lore', 'WrongLore', 'Swindle', 'Inform', 'Rumour', 'RumourBack', 'Plot', 'Pocket', 'Mutter', 'Hum', 'GaveUp', 'Alone', 'Sleepy', 'Dark', 'Calm', 'Boss', 'Old', 'Muddled', 'Lick', 'Queue', 'Memento'}
# what the corpus says -> what an eraser means by it
CRY = dict(Scream='ぎゃあ きゃあ うわあ うおー うぉー わあ', Yelp='ひえ わお あっ おっと うわ', Whimper='うう ぐすん ひい', Sob='えーん うう ぐすん うわあ', Angry='このー おのれ こら おい ああ？ なに', Taunt='ふん はぁ？ へへ',
           Laugh='あはは うふふ えへへ はは ふふ へへ', Happy='わーい やった イエーイ よっしゃ わぁ ヤッホー よし', Sigh='はぁー あーあ', Gasp='ひっ えっ あっ', Disgust='うぇ おえ げっ', Moan='うあ あぁ うう', Death='はぁー うう')
MOOD = dict(Scream=('fear', 'surprise', 'sad'), Yelp=('fear', 'surprise'), Whimper=('sad', 'fear'), Sob=('sad',), Angry=('anger',), Taunt=('anger', 'happy'), Laugh=('happy',), Happy=('happy',), Sigh=('sad',), Gasp=('fear', 'surprise'),
            Disgust=('disgust',), Moan=('disgust', 'sad'), Death=('sad',))
LEVEL = dict(Scream=0.17, Yelp=0.13, Angry=0.13, Happy=0.12, Sob=0.10, Laugh=0.10, Whimper=0.06, Sigh=0.05, Moan=0.07, Death=0.06, Gasp=0.08)


def names(enum):
    src = open(os.path.join(ROOT, 'audio', 'sounds.h')).read() + open(os.path.join(ROOT, 'sim', 'anim.h')).read()
    body = re.search(r'enum class ' + enum + r' : uint8_t \{(.*?)\}', src, re.S).group(1)
    return [x.strip() for x in re.sub(r'//.*', '', body).split(',') if x.strip()]


def read(path):
    with wave.open(path) as w:
        d, k = w.readframes(w.getnframes()), w.getsampwidth()
        if k == 3: b = np.frombuffer(d[:len(d) // 3 * 3], np.uint8).reshape(-1, 3).astype(np.int32); x = ((b[:, 0] << 8 | b[:, 1] << 16 | b[:, 2] << 24) >> 16).astype(np.float32)
        else: x = np.frombuffer(d, '<i2').astype(np.float32)
        return x.reshape(-1, w.getnchannels()) / 32768, w.getframerate()


def voice(x, sr, level):
    x = x.mean(1); g = np.gcd(sr, VSR); x = sg.resample_poly(x, VSR // g, sr // g)
    x = sg.sosfilt(sg.butter(2, 130, 'high', fs=VSR, output='sos'), x)
    e = np.sqrt(np.convolve(x ** 2, np.ones(640) / 640, 'same')); on = np.where(e > max(0.012 * 1.0, e.max() * 0.03))[0]
    if len(on) < 320: return None
    x = x[max(0, on[0] - 480):on[-1] + 1600]; e = np.sqrt(np.convolve(x ** 2, np.ones(960) / 960, 'same')) + 1e-4
    x = x * (e / e.max()) ** -0.35                                    # a little closer to the microphone
    e = np.sqrt((x ** 2)[np.abs(x) > np.abs(x).max() * 0.05].mean()); x = np.tanh(x * level / e * 1.1) / 1.1
    k = 160; x[:k] *= np.linspace(0, 1, k); x[-k * 3:] *= np.linspace(1, 0, k * 3); return x


def pitch(x, sr):
    """The middle of the voice in Hz, 0 when there is none."""
    k = max(1, round(sr / 11025)); a = x[:len(x) // k * k].reshape(-1, k).mean(1); sr = sr / k; n, h, out = int(sr * .05), int(sr * .02), []
    if len(a) < n: return 0
    top = np.sqrt((a ** 2).mean()); lo, hi = int(sr / 500), int(sr / 60); win = np.hanning(n); w = np.fft.irfft(abs(np.fft.rfft(win, 2 * n)) ** 2)[:n]; w = w / w[0] + .05
    y = np.lib.stride_tricks.sliding_window_view(a, n)[::h]; y = y - y.mean(1, keepdims=True); y = y[np.sqrt((y ** 2).mean(1)) >= top * .5]
    if not len(y): return 0
    r = np.fft.irfft(abs(np.fft.rfft(y * win, 2 * n)) ** 2)[:, :n]; r = r / (r[:, :1] + 1e-9) / w; q = r[:, lo:min(hi, n - 1)]; m = q.max(1)
    for q, m in zip(q[m >= .45], m[m >= .45]):
        j = int(np.argmax(q > m * .88))
        while j + 1 < len(q) and q[j + 1] > q[j]: j += 1
        out.append(sr / (lo + j))
    return float(np.median(out)) if len(out) > 2 else 0


HOME = (138.0, 150.0)                                                  # the two men, at rest


def lower(x, sr, fam, loud):
    """The same man in every recording: brought down to his own register, the more excited ones a little above it. The size of his throat stays."""
    f = pitch(x[:, 0], sr)
    if not f: return x
    k = HOME[fam] * (f / HOME[fam]) ** (0.52 if loud else 0.30) / f
    if abs(k - 1) < 0.02: return x
    keep = None
    if CACHE:
        import hashlib; keep = f'{CACHE}/{hashlib.sha1(x.astype("<f4").tobytes() + f"{sr} {k:.4f}".encode()).hexdigest()}.npy'
        if os.path.exists(keep): return np.load(keep)
    p = subprocess.run(['ffmpeg', '-v', 'error', '-f', 'f32le', '-ar', str(sr), '-ac', '1', '-i', '-', '-af', f'apad=pad_dur=0.15,rubberband=pitch={k:.4f}:formant=preserved:pitchq=quality:transients=smooth', '-f', 'f32le', '-'],
                       input=x[:, 0].astype('<f4').tobytes(), stdout=subprocess.PIPE, check=True)
    y = np.frombuffer(p.stdout, '<f4').reshape(-1, 1); y = y if len(y) > 400 else x
    if keep: np.save(f'{keep[:-4]}.{os.getpid()}.npy', y.astype('<f4')); os.replace(f'{keep[:-4]}.{os.getpid()}.npy', keep)
    return y


CACHE = os.environ.get('KESHII_OGG')


def ogg(a):
    if CACHE:                                                          # encoding thousands of clips takes minutes
        import hashlib; k = f'{CACHE}/{hashlib.sha1(np.asarray(a[0], "<f4").tobytes() + repr((a[1:], np.shape(a[0]))).encode()).hexdigest()}'
        if not os.path.exists(k):
            d = ogg_(a); open(k + str(os.getpid()), 'wb').write(d); os.replace(k + str(os.getpid()), k)
        return open(k, 'rb').read()
    return ogg_(a)


def split(d):
    """The three header packets (the same for all clips made alike) and the sound itself."""
    at = done = 0
    while done < 3:
        n = d[at + 26]; lace = d[at + 27:at + 27 + n]; done += sum(v < 255 for v in lace); at += 27 + n + sum(lace)
    return d[:at], d[at:]


def ogg_(a):
    x, sr, q = a; ch = 1 if x.ndim == 1 else x.shape[1]
    p = subprocess.run(['ffmpeg', '-v', 'error', '-f', 'f32le', '-ar', str(sr), '-ac', str(ch), '-i', '-', '-c:a', 'libvorbis', '-q:a', str(q), '-map_metadata', '-1', '-fflags', '+bitexact', '-f', 'ogg', '-'],
                       input=np.clip(x, -0.99, 0.99).astype('<f4').tobytes(), stdout=subprocess.PIPE, check=True); return p.stdout


def one(j):
    kind, id_, fam, who, path, cut, level, q = j
    x, sr = read(path)
    if cut: x = x[int(cut[0] * sr):int(cut[1] * sr)]
    if kind in (2, 4, 5): x = lower(x, sr, fam, level > 0.1)
    if kind >= 2:
        x = voice(x, sr, level); sr = VSR
        if x is None: return None
        if kind >= 4: x = sg.resample_poly(x, 3, 4); sr = 24000            # there are thousands of these
    elif x.shape[1] == 1: x = x[:, 0]
    return (kind, id_, fam, who, len(x) / sr, ogg((x, sr, q)))


def topics():
    with open(os.path.join(ROOT, 'audio', 'topics.h'), 'w') as f:
        k = list(T); f.write('// Written by tools/voice/pack.py: everything they have words for, in the order of tools/voice/lines.py.\n#pragma once\n#include <cstdint>\n\nenum class Topic : uint16_t {\n')
        for i in range(0, len(k), 10): f.write('    ' + ', '.join(k[i:i + 10]) + ',\n')
        f.write('    Count\n};\n')
    with open(os.path.join(ROOT, 'audio', 'moves.h'), 'w') as f:
        f.write('// Written by tools/voice/pack.py from tools/voice/talk.py: what an eraser can say in a conversation. A sentence is a move and an\n// argument; its recordings are filed under BASE[move] + argument.\n#pragma once\n#include <cstdint>\n\nenum class Move : uint8_t {\n')
        k = talk.ORDER
        for i in range(0, len(k), 12): f.write('    ' + ', '.join(k[i:i + 12]) + ',\n')
        f.write('    Count\n};\nnamespace says {\n')
        base = list(np.cumsum([0] + [len(talk.ARGS[m]) for m in k]))
        for name, v in (('BASE', base[:-1]), ('ARGS', [len(talk.ARGS[m]) for m in k])): f.write(f'inline constexpr uint16_t {name}[] = {{{", ".join(map(str, v))}}};\n')
        f.write(f'inline constexpr int MEANINGS = {base[-1]}, TALES = {len(talk.TURNS)};\n')
        f.write('inline constexpr uint8_t TALE_LINES[] = {' + ', '.join(str(len(t)) for t in talk.TURNS) + '};\n')
        f.write('inline constexpr uint8_t TALE_SETTING[] = {' + ', '.join(map(str, talk.SETTING)) + '};\n')
        f.write('inline constexpr const char* NAMES[] = {' + ', '.join(f'"{m}"' for m in k) + '};\n')
        seen = {}
        for m in k:
            a = tuple(talk.ARGS[m])
            if a == ('Any',) or m == 'Tale': continue
            if a in seen: f.write(f'namespace {m} = {seen[a]};\n'); continue
            seen[a] = m; f.write(f'namespace {m} {{ enum : int {{ {", ".join(a)} }}; }}\n')
        f.write('}  // namespace says\n')


if __name__ == '__main__':
    topics()
    if len(sys.argv) < 5: sys.exit()
    raw, sfx, corpus, out = sys.argv[1:5]; jobs = []
    for i, k in enumerate(names('Snd')):
        if k == 'Count': continue
        f = [p for p in (f'{sfx}/{k}_{v}.wav' for v in range(9)) if os.path.exists(p)]
        if not f: print('no sound for', k)
        jobs += [(0, i, 255, 0, p, None, 1, 5) for p in f]
    for i, k in enumerate(names('Loop')):
        if os.path.exists(f'{sfx}/loop_{k}.wav'): jobs.append((1, i, 255, 0, f'{sfx}/loop_{k}.wav', None, 1, 4))
        elif k not in ('Count', 'Heart'): print('no layer for', k)
    lost = 0
    for i, (k, (style, weight, pace, lines)) in enumerate(T.items()):
        for j, (who, text) in enumerate(lines):
            for f, m in enumerate(('M1', 'M2')):
                p = f'{raw}/{k}_{j:02d}_{m}.wav'
                if os.path.exists(p): jobs.append((2, i, f, '.cwtp'.index(who), p, None, 0.15 if k in SHOUT else 0.055 if k in HUSH else 0.09, 1))
                else: lost += 1
    if lost: print(lost, 'lines have no recording yet')
    for i, n in enumerate(NUMBERS):                                    # what they call each other
        for f, m in enumerate(('M1', 'M2')):
            p = f'{raw}/Name_{i:02d}_{m}.wav'
            if os.path.exists(p): jobs.append((5, i, f, 0, p, None, 0.09, 1))
    at = dict(zip(talk.ORDER, np.cumsum([0] + [len(talk.ARGS[m]) for m in talk.ORDER]))); text = {}; lost = 0
    for m, a, who, st, line, v, w in talk.jobs():
        p = f'{raw}/{w}'
        if os.path.exists(p): jobs.append((4, int(at[m]) + a, v, '.cwtp'.index(who), p, None, 0.13 if m in ('BreakOff', 'NoForgive') else 0.09, 0)); text[p] = line
        else: lost += 1
    if lost: print(lost, 'lines of conversation have no recording yet')
    said = {r[0]: r[1] for r in csv.reader(open(f'{corpus}/transcription.csv', encoding='utf-8'), delimiter='|')}
    for i, k in enumerate(names('Voice')):
        if k not in CRY: continue
        for f, m in enumerate(('M1', 'M2')):
            for key, what in said.items():
                mood, typ, num = key.split('_')
                if mood not in MOOD[k] or what not in CRY[k].split(): continue
                a, b = f'{corpus}/nv_label/{m}/{m}_{key}.txt', f'{corpus}/{m}/{mood}/{typ}/{m}_{key}.wav'
                if not (os.path.exists(a) and os.path.exists(b)): continue
                for line in open(a):
                    c = line.split()
                    if len(c) >= 2 and 0.12 < float(c[1]) - float(c[0]) < 4: jobs.append((3, i, f, 0, b, (float(c[0]), float(c[1])), LEVEL.get(k, 0.09), 3))
    with ProcessPoolExecutor(4) as p: got = list(p.map(one, jobs, chunksize=8))
    clips = [c for c in got if c]
    if len(sys.argv) > 5:                                              # what every clip says, to read a conversation
        spoken_ = lambda j: text.get(j[4]) or (T[list(T)[j[1]]][3][int(os.path.basename(j[4]).split('_')[1])][1] if j[0] == 2 else f'<{NUMBERS[j[1]]}>' if j[0] == 5 else f'({names("Voice")[j[1]]})' if j[0] == 3 else '')
        open(sys.argv[5], 'w').write('\n'.join(spoken_(j) for j, c in zip(jobs, got) if c))
    head = struct.pack('<4sI', b'KSN3', len(clips)); idx = b''; parts = []; heads = {}
    cut = [split(c[5]) for c in clips]
    for h, _ in cut: heads.setdefault(h, len(heads))
    assert len(heads) < 256
    shared = struct.pack('<I', len(heads)) + b''.join(struct.pack('<I', len(h)) + h for h in heads); pos = 8 + 20 * len(clips) + len(shared)
    for (kind, id_, fam, who, sec, _), (h, data) in zip(clips, cut):
        idx += struct.pack('<IIfHBBBBH', pos, len(data), sec, id_, kind, fam, who, heads[h], 1000); parts.append(data); pos += len(data)
    os.makedirs(out, exist_ok=True); open(f'{out}/sounds.pack', 'wb').write(head + idx + shared + b''.join(parts))
    cnt = lambda q: sum(c[0] == q for c in clips)
    print(f'{cnt(0)} effects, {cnt(1)} layers, {cnt(2)} spoken, {cnt(3)} cries, {cnt(4)} lines of conversation, {cnt(5)} names, {sum(c[4] for c in clips):.0f} s, {pos / 1e6:.1f} MB')
