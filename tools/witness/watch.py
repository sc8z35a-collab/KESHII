"""Reads what native/tests/test_witness.cpp has written down and judges it by common sense alone.

Nothing in here looks at the game's own tables of what goes with what (src/game/heart.cpp, src/audio/moods.h, tools/voice/feel.py). What a
sentence is about is read off its words, what a face or a gesture says off its name, and everything else off who did what to whom and when.
So a mistake in the game's tables does not hide itself here. (REQUIREMENTS 567 to 573)
"""
import collections, math, os, random, re
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..')

def enum(path, name):
    src = re.sub(r'//[^\n]*', '', open(os.path.join(ROOT, 'native/src', path)).read())
    body = re.search(r'enum (?:class )?' + name + r'\s*:\s*\w+\s*\{(.*?)\}', src, re.S).group(1)
    return [w.strip() for w in body.replace('\n', ' ').split(',') if w.strip()]
STIM, MIEN, ACT, TRAIT = enum('sim/mind.h', 'Stim'), enum('sim/mien.h', 'Mien'), enum('sim/gesture.h', 'Act'), enum('sim/mind.h', 'Trait')
def clips():
    """What every sound of the game says; a cry in brackets."""
    import struct
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); d = open(f'{root}/assets/sounds.pack', 'rb').read(8 + 20 * 4000); n = struct.unpack('<I', d[4:8])[0]
    src = open(f'{root}/native/src/sim/anim.h').read(); names = [x.strip() for x in re.sub(r'//.*', '', re.search(r'enum class Voice : uint8_t \{(.*?)\}', src, re.S).group(1)).split(',') if x.strip()]
    out = []
    for i in range(n): r = struct.unpack('<IIfHBBBBBB', d[8 + 20 * i:28 + 20 * i]); out.append(f'({names[r[3]]})' if r[4] == 3 else '(.)')
    d = open(f'{root}/assets/script.pack', 'rb').read(); n, _ = struct.unpack('<II', d[4:12]); base = 12 + 16 * n
    for i in range(n): at, l = struct.unpack('<IH', d[12 + 16 * i:18 + 16 * i]); out.append(d[base + at:base + at + l].decode())
    return out
TEXT = clips(); KNOWN = {t: i for i, t in reversed(list(enumerate(TEXT)))}
def said(words):
    """The number under which these words are known; new ones are added."""
    if words not in KNOWN: KNOWN[words] = len(TEXT); TEXT.append(words)
    return KNOWN[words]

# ------------------------------------------------------------------------------------------------ what words are about
WORDS = {k: re.compile(v) for k, v in {
    'apology': r'ごめん|すまな|すまん|わるかった|悪かった|もうしわけ|申しわけ|ゆるして',
    'thanks': r'ありがと|助かった|恩に着|感謝',
    'insult': r'ばか|バカ|ざこ|くず|クズ|まぬけ|のろま|よわむし|弱虫|だっさ|だせえ|ダサ|キモ|きもい|ぶさいく|役立たず|不良品|いい気味|ざまあ|ざまみ|なさけねえ|なさけない|うぜ|うざ|ウケる|負け犬|見てられない',
    'threat': r'ただじゃ|おぼえてろ|覚えてろ|おぼえとけ|痛い目|うせろ|消えろ|どけ[!！。]|ぶっとば|ぶんなぐ|なぐるぞ|刺すぞ|やっちまえ|殺してやる|ころしてやる|つぶしてやる',
    'care': r'だいじょうぶ？|大丈夫？|だいじょうぶか|大丈夫か|しっかりし|手当てして|手当てし|そばにいる|無理するな|無理しない|安心し|ついてる|泣くな|泣かない|元気だ[しせ]|心配(し|だ)|守ってや|守るから|いたくない？',
    'pain': r'いたい|痛い|いてえ|いてて|いってえ|いたっ|いてっ',
    'fear': r'こわい(?!の|って|話)|たすけて|助けて(?!く|も|や|も)|死にたくない|来るな|来ないで|ひいっ|やめて(?!お)',
    'sad': r'さみし|さびし|かなし|悲し|会いたい|涙が|つらい|死んじゃ',
    'joy': r'うれしい|たのしい|楽しい|やったー|やった！|わーい|最高|あはは|いえーい|よっしゃ|しあわせ|幸せだ',
    'callous': r'(おれ|ぼく|わたし|自分|こっち)じゃなくて'}.items()}
def about(clip):
    x = TEXT[clip] if clip < len(TEXT) else ''
    return {k for k, r in WORDS.items() if r.search(x)}
FACE = {k: set(v.split()) for k, v in {
    'happy': 'Smile Beam Laugh Hopeful Relieved Proud', 'warm': 'Tender', 'mocking': 'Smug Sneer TongueOut Wink Gloat Scornful Scheming',
    'angry': 'Annoyed Glare Furious Roar Grudge Indignant', 'afraid': 'Uneasy Nervous Wary Dread Terror Panic Frozen Begging Cower Horror',
    'sad': 'Sad Weeping Bawling Grief Despair Hollow Resigned Forlorn', 'pain': 'Wince OneEye Ouch Flinch Grimace Teeth Groan Winded Scream Howl AgonyShut AgonyWide Contorted Choking SpitBlood'}.items()}
def face(m): return next((k for k, v in FACE.items() if m in v), 'plain')
HANDS = {k: set(v.split()) for k, v in {
    'tender': 'Hug Pat StrokeHead HoldHand Tend Bless HeartArms Cradle', 'mocking': 'PointLaugh SlowClap Akanbe HoldSides Flick ThumbDown',
    'hostile': 'ShakeFist CrackFists Fists ShooAway Blow Punch', 'joyful': 'Cheer Dance FistPump Clap HighFive WaveBoth Juggle',
    'grief': 'BawlRub BawlSky FaceBuried WipeTears HeadInHands SmearEyes', 'pained': 'Thrash GripBelly HoldWound ClutchStump ClawWound PressWound SlapFloor', 'begging': 'Beg Grovel Supplicate'}.items()}
def hand(a): return next((k for k, v in HANDS.items() if a in v), 'plain')
# what nobody would believe together: words, then the faces, then the hands
CLASH = {
    'care': ({'mocking', 'angry'}, {'mocking', 'hostile'}), 'apology': ({'mocking', 'angry'}, {'mocking', 'hostile'}), 'thanks': ({'mocking', 'angry'}, {'mocking', 'hostile', 'grief'}),
    'pain': ({'happy', 'mocking', 'warm'}, {'mocking', 'joyful'}), 'fear': ({'happy', 'mocking', 'warm'}, {'mocking', 'joyful'}), 'sad': ({'happy', 'mocking'}, {'mocking', 'joyful'}),
    'joy': ({'sad', 'afraid', 'pain', 'angry'}, {'grief', 'pained', 'hostile', 'begging'}), 'insult': ({'warm', 'sad', 'afraid'}, {'tender', 'grief', 'begging'}),
    'threat': ({'warm', 'happy', 'sad'}, {'tender', 'grief', 'begging', 'joyful'}), 'callous': ({'warm', 'sad', 'afraid'}, {'tender', 'grief'})}
ILL_DEED = set('insult mock shove fight bully skin rob stab threat strike trap gouge humiliate striprob shoot holdarm quarrel grapple burgle loot swindle'.split())
KIND_DEED = set('help comfort share nurse shield hug console free attend save cherish sorry'.split())
ILL = {'S_PUNCHED', 'S_ROBBED', 'S_STABBED', 'S_SHOT', 'S_MOCKED', 'S_HUMILIATED', 'S_BURGLED', 'S_BETRAYED', 'S_HELD_FAST', 'S_GUN_DRAWN'}
BLOW = {'S_PUNCHED', 'S_ROBBED', 'S_STABBED', 'S_SHOT', 'S_HUMILIATED', 'S_BURGLED', 'S_BETRAYED'}
KIND = {'S_HELPED', 'S_COMFORTED', 'S_NURSED', 'S_HUGGED', 'S_RESCUED', 'S_DRESSED_WOUND', 'S_CONSOLED', 'S_PAID', 'S_CALMED'}
HURTS = BLOW | {'S_PUSHED', 'S_IMPACT', 'S_FALL', 'S_TOPPLED', 'S_CUT', 'S_TEAR', 'S_KNIFE_CUT', 'S_POKE', 'S_SQUEEZE', 'S_WOUND_THROB', 'S_FLY_PECK', 'S_PRESSED', 'S_BURN', 'S_STRETCH', 'S_PART_LOST', 'S_SICK', 'S_THROWN', 'S_SHAKE', 'S_FEVER'}
SHOCK = HURTS | ILL | {'S_HAND_NEAR', 'S_GRAB', 'S_LIFT', 'S_SCREAM', 'S_SEE_DEATH', 'S_SEE_FIGHT', 'S_SEE_BLOOD', 'S_SEE_CORPSE', 'S_FRIEND_DEAD', 'S_FRIEND_DYING', 'S_WARNED', 'S_BANG', 'S_AIMED', 'S_NOISE', 'S_GLASS_TAP', 'S_TOUCH', 'S_ACCUSED', 'S_TRESPASS', 'S_KNIFE_NEAR', 'S_STINK', 'S_ORDERED', 'S_SEE_CUT', 'S_SEE_TORN', 'S_SEE_THROWN', 'S_SEE_NAKED', 'S_NAKED', 'S_BLUSH', 'S_VIRUS', 'S_FLY_NEAR'}

class Tape:
    def __init__(s, path):
        s.rows, s.inner, s.traits, s.ties, s.path = [], collections.defaultdict(list), {}, [], path
        s.scene, s.minutes, s.n = 0, 0, 0
        for l in open(path):
            k = l.split()
            if not k: continue
            if k[0] == 'C': s.scene, s.minutes, s.n = int(k[1]), float(k[2]), int(k[3])
            elif k[0] == 'N': s.traits[int(k[1])] = [float(x) for x in k[2:]]
            elif k[0] == 'R': s.ties.append((float(k[1]), int(k[2]), int(k[3]), float(k[4]), float(k[5]), float(k[6]), int(k[7])))
            elif k[0] == '#': s.inner[int(k[2])].append((float(k[1]), int(k[3]), float(k[4]), int(k[5]), float(k[6]), float(k[7]), float(k[8])))
            elif k[0] in 'VDFGSXKH' and len(k) > 2:
                t, a = float(k[1]), int(k[2])
                if k[0] == 'V': s.rows.append((t, 'V', a, int(k[3]), STIM[int(k[4])], float(k[5]), int(k[6])))
                elif k[0] == 'D': s.rows.append((t, 'D', a, int(k[3]), k[4]))
                elif k[0] == 'F': s.rows.append((t, 'F', a, MIEN[int(k[3])]))
                elif k[0] == 'G': s.rows.append((t, 'G', a, ACT[int(k[3])]))
                elif k[0] == 'S': s.rows.append((t, 'S', a, int(k[3]), int(k[4]), said(' '.join(k[7:])) if len(k) > 7 and k[7] else int(k[5]), float(k[6])))
                elif k[0] == 'X': s.rows.append((t, 'X', a, float(k[3])))
                elif k[0] == 'H': s.rows.append((t, 'H', a, int(k[3]), float(k[4])))
            elif k[0] == 'K': s.rows.append((float(k[1]), 'K', int(k[2])))
        s.end = s.minutes * 60
    def bond(s, a, b, t):
        x = (0, 0, 0, 0)
        for r in s.ties:
            if r[0] > t: break
            if r[1] == a and r[2] == b: x = r[3:]
        return x
    def reason(s, a, t):          # looked at only after something has struck the reader as odd
        l = s.inner.get(a, [])
        i = min(range(len(l)), key=lambda i: abs(l[i][0] - t)) if l else -1
        if i < 0: return 'none'
        _, feel, power, second, top, hid, panic = l[i]
        if hid > 0.25: return 'hides'
        if power > 0.2 and top > 0.8 * power: return 'mixed'
        return 'none'

def spoken(clip): return clip < len(TEXT) and not TEXT[clip].startswith('(')

def judge(T):
    """What would strike a stranger as odd: (second, who, kind, in words)."""
    out = []
    faces, hands, deeds, hurt, blows, kinds, said, shock, words, wounds, dead = {}, {}, {}, {}, {}, {}, collections.defaultdict(dict), {}, {}, {}, set()
    facelog = collections.defaultdict(list)
    past = collections.defaultdict(list)
    for r in T.rows:
        if r[1] == 'F': facelog[r[2]].append((r[0], r[3]))
    def shown(a, t0, t1):         # the face it makes for most of a sentence
        l = facelog[a]; best, n = 'Calm', 0
        for i, (t, m) in enumerate(l):
            e = l[i + 1][0] if i + 1 < len(l) else 1e9
            d = min(e, t1) - max(t, t0)
            if d > n: best, n = m, d
        return best
    talk = set()
    for r in T.rows:
        t, k, a = r[0], r[1], r[2]
        if k == 'V':
            _, _, _, b, s, x, ours = r
            if s in HURTS and x > 0.1: hurt[a] = t
            if s in SHOCK: shock[a] = t
            if b > 0 and b != a:
                if s in ILL and x > 0.25:
                    if not ours and (q := kinds.get((b, a))) and t - q[0] < 20 and blows.get((a, b), (-99,))[0] < q[0] and words.get((a, b, 'insult'), -99) < q[0] and words.get((a, b, 'threat'), -99) < q[0]: out.append((t, b, 'cares, then hurts', f'{q[1]} then {s}'))
                    if s in BLOW: blows[b, a] = (t, s)
                if s in KIND and x > 0.25:
                    if not ours and (q := blows.get((b, a))) and t - q[0] < 20 and words.get((b, a, 'apology'), -99) < q[0] and deeds.get(b, ('', -1))[0] not in ('sorry', 'negotiate', 'mediate'): out.append((t, b, 'hurts, then cares', f'{q[1]} then {s}'))
                    kinds[b, a] = (t, s)
        elif k == 'K': dead.add(a)
        elif k == 'H': wounds[a] = r[3] + (r[4] < 0.75)
        elif k == 'F':
            was = faces.get(a, (0, 'Calm'))
            g0, g1 = face(was[1]), face(r[3])
            if {g0, g1} in ({'happy', 'sad'}, {'happy', 'afraid'}, {'mocking', 'sad'}) and t - was[0] < 1.6 and t - shock.get(a, -99) > 3: out.append((t, a, 'face leaps', f'{was[1]} > {r[3]}'))
            faces[a] = (t, r[3])
        elif k == 'G': hands[a] = (t, r[3])
        elif k == 'D':
            d, w = r[4], r[3]
            l = past[a]
            if l and l[-1][1] != '-' and t - l[-1][0] < 1.2 and d != l[-1][1] and t - shock.get(a, -99) > 3: out.append((t, a, 'drops it at once', f'{l[-1][1]} for {t - l[-1][0]:.1f} s, then {d}'))
            seq = [x for x in l if x[1] != '-']
            if len(seq) > 1 and d != '-' and seq[-2][1] == d and seq[-1][1] != d and t - seq[-1][0] < 3 and t - shock.get(a, -99) > 3: out.append((t, a, 'to and fro', f'{d} > {seq[-1][1]} > {d}'))
            l.append((t, d, w)); deeds[a] = (d, w)
            if d in KIND_DEED - {'sorry'} and w > 0 and (q := blows.get((w, a))) and t - q[0] < 10 and words.get((w, a, 'apology'), -99) < q[0]: out.append((t, a, 'loves who has just hurt it', f'{q[1]} then {d}'))
        elif k == 'X':
            if t - shock.get(a, -99) > 1.6: out.append((t, a, 'stops in mid-sentence', f'{r[3]:.1f} s were left'))
        elif k == 'S':
            _, _, _, to, partner, clip, sec = r
            if not spoken(clip): continue
            o = partner if partner > 0 else to
            what = about(clip)
            f, h = face(shown(a, t, t + sec)), hand(hands.get(a, (-9, ''))[1]) if t - hands.get(a, (-9, ''))[0] < 2.5 else 'plain'
            for w in what:
                if f in CLASH[w][0]: out.append((t, a, 'words against face', f'{w}: {f}'))
                if h in CLASH[w][1]: out.append((t, a, 'words against hands', f'{w}: {h}'))
            d, w = deeds.get(a, ('-', -1))
            if d in ILL_DEED and w == o and o > 0 and what & {'care', 'thanks'} and not what & {'insult', 'threat'}: out.append((t, a, 'words against deed', f'{"/".join(what)}: {d}'))
            if d in KIND_DEED and w == o and o > 0 and what & {'insult', 'threat'}: out.append((t, a, 'words against deed', f'{"/".join(what)}: {d}'))
            if o > 0:
                q = blows.get((o, a))
                if q and t - q[0] < 10 and what & {'thanks', 'joy'}: out.append((t, a, 'loves who has just hurt it', f'{q[1]}, says {"/".join(what)}'))
                q = kinds.get((o, a))
                if q and t - q[0] < 10 and what & {'insult', 'threat'}: out.append((t, a, 'kicks who has just helped it', f'{q[1]}, says {"/".join(what)}'))
                q = kinds.get((a, o))
                if q and t - q[0] < 15 and what & {'insult', 'threat'} and blows.get((o, a), (-99,))[0] < q[0]: out.append((t, a, 'cares, then hurts', f'{q[1]}, says {"/".join(what)}'))
                for z in what: words[a, o, z] = t
            if 'pain' in what and t - hurt.get(a, -999) > 60 and not wounds.get(a): out.append((t, a, 'cries out, and nothing has happened', TEXT[clip][:20]))
            if (z := said[a].get(clip)) is not None and t - z < 180: out.append((t, a, 'says the very same again', f'{t - z:.0f} s later: {TEXT[clip][:20]}'))
            said[a][clip] = t
    return out

def questions(T):
    """How many questions get any word at all back from the one who was asked."""
    asked = back = 0
    S = [r for r in T.rows if r[1] == 'S' and spoken(r[5])]
    for i, r in enumerate(S):
        if r[4] <= 0 or not re.search(r'[？?]$', TEXT[r[5]].strip()): continue
        asked += 1
        back += any(q[2] == r[4] and q[0] > r[0] and q[0] < r[0] + r[6] + 6 for q in S[i + 1:i + 40])
    return asked, back

def life(T):
    """Is there as much going on as before?"""
    n, m = max(T.n, 1), max(T.minutes, 1e-3)
    D = [r for r in T.rows if r[1] == 'D']
    S = [r for r in T.rows if r[1] == 'S']
    begun = [r for r in D if r[4] != '-']
    by = collections.defaultdict(list)
    for r in D: by[r[2]].append(r)
    dur, idle, total, quick = [], 0, 0, 0
    for a, l in by.items():
        for i, r in enumerate(l):
            e = l[i + 1][0] if i + 1 < len(l) else T.end
            total += e - r[0]
            if r[4] in ('-', 'rest', 'look'): idle += e - r[0]
            if r[4] != '-': dur.append(e - r[0])
    kinds = collections.Counter(r[4] for r in begun)
    h = -sum(v / len(begun) * math.log2(v / len(begun)) for v in kinds.values()) if begun else 0
    talkS = [r for r in S if spoken(r[5])]
    conv, turns, last = 0, 0, {}
    for r in talkS:
        if r[4] <= 0: continue
        key = tuple(sorted((r[2], r[4])))
        if key not in last or r[0] - last[key][0] > 9: conv += 1
        elif last[key][1] != r[2]: turns += 1
        last[key] = (r[0], r[2])
    dur.sort()
    ev = [r for r in T.rows if r[1] == 'V' and not r[6] and r[3] > 0]
    return collections.OrderedDict(
        deeds=len(begun) / n / m, kinds=len(kinds), bits=h, seconds=dur[len(dur) // 2] if dur else 0, short=sum(d < 1.5 for d in dur) / max(len(dur), 1), idle=idle / max(total, 1),
        lines=len(talkS) / n / m, cries=(len(S) - len(talkS)) / n / m, talks=conv / n / m, turns=turns / max(conv, 1), distinct=len({r[5] for r in talkS}) / max(len(talkS), 1),
        cut=sum(r[1] == 'X' for r in T.rows) / max(len(talkS), 1), faces=sum(r[1] == 'F' for r in T.rows) / n / m, gestures=sum(r[1] == 'G' for r in T.rows) / n / m,
        ill=sum(r[4] in ILL and r[5] > 0.25 for r in ev) / n / m, kind=sum(r[4] in KIND and r[5] > 0.25 for r in ev) / n / m)

def scramble(T, seed=1):
    """The same evening with everything in the wrong place: whoever judges must notice that."""
    r = random.Random(seed); rows = list(T.rows)
    for k in 'SFGD':
        idx = [i for i, x in enumerate(rows) if x[1] == k]
        rest = [rows[i][3:] for i in idx]; r.shuffle(rest)
        for i, q in zip(idx, rest): rows[i] = rows[i][:3] + q
    U = Tape.__new__(Tape); U.__dict__.update(T.__dict__); U.rows = rows
    return U
