# Cleans the voices, cuts the wordless cries out of the JVNV corpus and packs every sound of the game into one file.
#   pack.py <voice wavs> <effects> <jvnv_v1 dir> <out dir>       writes sounds.pack; also src/audio/topics.h (without arguments: only that)
import csv, os, re, struct, subprocess, sys, wave
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from scipy import signal as sg
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, '..', '..', 'native', 'src')
sys.path.insert(0, HERE)
from lines import T, NUMBERS, NEED, need
import talk, feel, human, world, ways

VSR = 32000
SHOUT = {'HumanOw', 'HumanStop', 'HumanWhy', 'HumanSwear', 'HumanSorry', 'Writhe', 'StripWail', 'BareDefend', 'Halved', 'TearYou', 'Pinned2', 'Hot', 'HotHelp', 'BaleLost', 'BloodSee', 'PanicBig', 'WarnHand', 'WarnGun', 'Shot', 'CaughtThief', 'EyeGouge', 'EyeLost', 'DontDie', 'GriefNo', 'BoxWar', 'Retreat', 'Vacuum', 'Vow', 'Found', 'Rescue', 'Revenge', 'Thrown', 'Torn', 'Hurt', 'Scissors', 'Press', 'Panic', 'Fight', 'Flee', 'Rebel', 'Passed', 'BoxJoy', 'RoomTake', 'Shake', 'Stabbed', 'Run'}
HUSH = {'StripHide', 'SwearKept', 'BoxWorry', 'BoxCalm', 'Faint', 'Nap', 'Study', 'GriefNumb', 'GriefTalk', 'LastWords', 'AllAlone', 'ShameLong', 'LeadAsk', 'Signal', 'NightCall', 'Lore', 'WrongLore', 'Swindle', 'Inform', 'Rumour', 'RumourBack', 'Plot', 'Pocket', 'Mutter', 'Hum', 'GaveUp', 'Alone', 'Sleepy', 'Dark', 'Calm', 'Boss', 'Old', 'Muddled', 'Lick', 'Queue', 'Memento'}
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
    if kind >= 2:
        x = voice(x, sr, level); sr = VSR
        if x is None: return None
    elif x.shape[1] == 1: x = x[:, 0]
    return (kind, id_, fam, who, len(x) / sr, ogg((x, sr, q)))


def topics():
    with open(os.path.join(ROOT, 'audio', 'topics.h'), 'w') as f:
        k = list(T); f.write('// Written by tools/voice/pack.py: everything they have words for, in the order of tools/voice/lines.py.\n#pragma once\n#include <cstdint>\n\nenum class Topic : uint16_t {\n')
        for i in range(0, len(k), 10): f.write('    ' + ', '.join(k[i:i + 10]) + ',\n')
        f.write('    Count\n};\n// What must be so for a sentence to be true (Stage::holds).\nenum class Claim : uint8_t { None, ' + ', '.join(NEED) + ' };\n')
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
        f.write('// What moves it to speak to the human, by feeling (HuCall); the wishes that go with it are twice that number and one more.\ninline constexpr uint8_t HU_FEELING[] = {' + ', '.join(map(str, human.FEELING)) + '};\n')
        seen = {}
        for m in k:
            a = tuple(talk.ARGS[m])
            if a == ('Any',) or m == 'Tale': continue
            if a in seen: f.write(f'namespace {m} = {seen[a]};\n'); continue
            seen[a] = m; f.write(f'namespace {m} {{ enum : int {{ {", ".join(a)} }}; }}\n')
        f.write('}  // namespace says\n')
    with open(os.path.join(ROOT, 'audio', 'words.h'), 'w') as f:
        first = min(k.index(m) for m, _ in world.WORDS); order = [(m, a) for m in k[first:] for a in range(len(talk.ARGS[m]))]
        assert set(order) == set(world.WORDS), 'the moves of world.py must come last'
        f.write('// Written by tools/voice/pack.py from tools/voice/world.py: what every one of these meanings comes out of, how it is answered and by whom.\n#pragma once\n#include "audio/moves.h"\n\nnamespace says {\n')
        f.write(f'// tone: one of "{world.TONES}"; who answers so: one of "{world.COND}"\nstruct Reply {{ char who; Move move; uint8_t arg; }};\nstruct Word {{ char tone; uint8_t n; uint16_t first; }};\n')
        f.write(f'inline constexpr Move WORD_FIRST = Move::{k[first]};\n'); rep = []; words = []
        for q in order:
            tone, to = world.WORDS[q]; words.append(f"{{'{tone}', {len(to)}, {len(rep)}}}"); rep += [f"{{'{w}', Move::{m}, {talk.ARGS[m].index(a)}}}" for w, m, a in to]
        for name, t, v in (('WORDS', 'Word', words), ('REPLIES', 'Reply', rep)):
            f.write(f'inline constexpr {t} {name}[] = {{\n'); f.write(''.join('    ' + ', '.join(v[i:i + 10]) + ',\n' for i in range(0, len(v), 10))); f.write('};\n')
        f.write('// What there is to report. where: the kinds of places it can happen at (letters, see world.py); own: it happens to somebody; so: what follows from it\nstruct Event { const char* where; char tone; bool own; int8_t so[6]; const char* fact; };\ninline constexpr Event EVENTS[] = {\n')
        for n, s, tone, places, so, own in world.TIDES: f.write(f'    {{"{places}", \'{tone}\', {str(own).lower()}, {{{", ".join(str(talk.ARGS["So"].index(x)) for x in so + ["Near"] * 0)}{", -1" * (6 - len(so))}}}, "{s.replace("、", "")}"}},      // {n}\n')
        f.write('};\n}  // namespace says\n')
    with open(os.path.join(ROOT, 'audio', 'moods.h'), 'w') as f:
        base, kinds = feel.topics(), feel.kinds()
        f.write('// Written by tools/voice/pack.py from tools/voice/feel.py: what a sentence comes out of (bits in the order of heart::Feel), what it\n// does (heart::Speech) and to whom it is said: 0 somebody 1 himself 2 all 3 the human 4 the one it fights with. FEELS is by situation;\n// ODD holds the sentences that differ from the rest of theirs, Clip::odd says which. cold: only from one who does not care.\n#pragma once\n#include <cstdint>\n\nnamespace moods {\nstruct Mood { uint32_t feel; uint8_t act, to, cold; };\n')
        for name, v in (('FEELS', [base[k] for k in T]), ('ODD', [(0, 0, 0, 0)] + kinds)):
            f.write(f'inline constexpr Mood {name}[] = {{\n')
            for i in range(0, len(v), 8): f.write('    ' + ', '.join('{%s}' % ', '.join(map(str, x)) for x in v[i:i + 8]) + ',\n')
            f.write('};\n')
        f.write('}  // namespace moods\n')


if __name__ == '__main__':
    topics()
    if len(sys.argv) < 5: sys.exit()
    raw, sfx, corpus, out = sys.argv[1:5]; jobs = []
    for i, k in enumerate(names('Snd')):
        if k == 'Count': continue
        f = [p for p in (f'{sfx}/{k}_{v}.wav' for v in range(12)) if os.path.exists(p)]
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
                if os.path.exists(p): jobs.append((2, i, f, '.cwtp'.index(who), p, None, 0.15 if k in SHOUT else 0.055 if k in HUSH else 0.09, 0.5))
                else: lost += 1
    if lost: print(lost, 'lines have no recording yet')
    for i, n in enumerate(NUMBERS):                                    # what they call each other
        for f, m in enumerate(('M1', 'M2')):
            p = f'{raw}/Name_{i:02d}_{m}.wav'
            if os.path.exists(p): jobs.append((5, i, f, 0, p, None, 0.09, 2))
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
    needs = [need(list(T.values())[j[1]][3][int(os.path.basename(j[4]).split('_')[1])][1]) if j[0] == 2 else 0 for j, c in zip(jobs, got) if c]
    odd = feel.odd(); odds = [odd.get((list(T)[j[1]], list(T.values())[j[1]][3][int(os.path.basename(j[4]).split('_')[1])][1]), 0) if j[0] == 2 else 0 for j, c in zip(jobs, got) if c]
    odds = [int(bool(talk.opens(text[j[4]]))) if j[0] == 4 else k for (j, c), k in zip([(j, c) for j, c in zip(jobs, got) if c], odds)]
    if len(sys.argv) > 5:                                              # what every clip says, to read a conversation
        spoken_ = lambda j: text.get(j[4]) or (T[list(T)[j[1]]][3][int(os.path.basename(j[4]).split('_')[1])][1] if j[0] == 2 else f'<{NUMBERS[j[1]]}>' if j[0] == 5 else f'({names("Voice")[j[1]]})' if j[0] == 3 else '')
        open(sys.argv[5], 'w').write('\n'.join(spoken_(j) for j, c in zip(jobs, got) if c))
    head = struct.pack('<4sI', b'KSN4', len(clips)); idx = b''; parts = []; heads = {}
    cut = [split(c[5]) for c in clips]
    for h, _ in cut: heads.setdefault(h, len(heads))
    assert len(heads) < 256
    shared = struct.pack('<I', len(heads)) + b''.join(struct.pack('<I', len(h)) + h for h in heads); pos = 8 + 20 * len(clips) + len(shared)
    for (kind, id_, fam, who, sec, _), (h, data), nd, od in zip(clips, cut, needs, odds):
        idx += struct.pack('<IIfHBBBBBB', pos, len(data), sec, id_, kind, fam, who, heads[h], nd, od); parts.append(data); pos += len(data)
    os.makedirs(out, exist_ok=True); data = head + idx + shared + b''.join(parts); size = 90 << 20
    for i in range(9):                                                 # a repository takes no file above 100 MB: sounds.pack, sounds1.pack, ...
        p = f'{out}/sounds{i or ""}.pack'
        if i * size < len(data) or not i: open(p, 'wb').write(data[i * size:(i + 1) * size])
        elif os.path.exists(p): os.remove(p)
    cnt = lambda q: sum(c[0] == q for c in clips)
    print(f'{cnt(0)} effects, {cnt(1)} layers, {cnt(2)} spoken, {cnt(3)} cries, {cnt(4)} lines of conversation, {cnt(5)} names, {sum(c[4] for c in clips):.0f} s, {pos / 1e6:.1f} MB')
