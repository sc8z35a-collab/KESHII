# count.py <native folder of that version> <folder with lines.py and talk.py of it, or -> <what heard wrote>...: how much of what was heard was words, how much
# was said to the human or about him, how much was only a cry; in all, for each thing the player did, and for each five minutes.
import re, sys, collections
HUMAN = set('''HandNear Grabbed Plead Thrown Stroked Wiped Poked Scissors Press Chute GaveUp Passed NotChosen KnowCruel KnowKind Hate Demand Shake Rebel Appeal Cruel EyeGouge
Humiliate GunOut WarnHand WarnGun Shot HumanOw HumanStop HumanWhy HumanSwear HumanSorry SwearKept SwearBroken StripBeg StripHate BareSaw BareDefend BoxHand BoxThanks BoxLid Hurt
SeeNaked Treated Trust HotBeg GiftJoy GiftArmed Trial Pinned Pinned2 AboutKind AboutCruel'''.split())
MOVES = ('Hu', 'OfHuman')
nat, files = sys.argv[1], sys.argv[3:]
topics = re.findall(r'\w+', re.sub(r'//.*', '', re.search(r'enum class Topic : uint16_t \{(.*?)\bCount\b', open(nat + '/src/audio/topics.h').read(), re.S).group(1)))
m = open(nat + '/src/audio/moves.h').read()
moves = re.findall(r'\w+', re.sub(r'//.*', '', re.search(r'enum class Move : uint8_t \{(.*?)\bCount\b', m, re.S).group(1)))
base = [int(x) for x in re.search(r'BASE\[\] = \{(.*?)\}', m, re.S).group(1).split(',')]
def name(kind, i):
    if kind == 2: return topics[i]
    if kind == 4: return next(moves[k] for k in range(len(base) - 1, -1, -1) if base[k] <= i)
    return 'Name' if kind == 5 else 'Cry' if kind == 3 else '?'
DID = ['looks on', 'holds', 'shakes', 'throws', 'pokes', 'hurts']
tot = collections.Counter(); by = collections.defaultdict(collections.Counter); five = collections.defaultdict(collections.Counter); secs = collections.Counter(); top = collections.Counter(); end = 0; cries = collections.Counter()
for f in files:
    last = 0
    for l in open(f):
        t, act, kind, i, h, sec, who, text = l.rstrip('\n').split('\t'); t = float(t); n = name(int(kind), int(i))
        human = n in HUMAN or n.startswith(MOVES) or '人間' in text
        k = 'cry' if n == 'Cry' else 'human' if human else 'words'
        tot[k] += 1; secs[k] += float(sec); by[int(act)][k] += 1; five[int(t // 300)][k] += 1; top[n] += 1; last = t
        if n == 'Cry': cries[int(i)] += 1
    end += max(last, 1)
M = end / 60
def show(c, per=1): w = c['words'] + c['human']; return f"words {w / per:6.1f}  of them to or about the human {c['human'] / per:6.1f}  cries {c['cry'] / per:6.1f}"
print(f'{len(files)} runs, {M:.0f} min; per minute: {show(tot, M)};  seconds of words {(secs["words"] + secs["human"]) / M:.0f}, of cries {secs["cry"] / M:.0f}')
for a in sorted(by): print(f'  {DID[a]:9s}', show(by[a], M))
print('  each five minutes, words/human/cries:', '  '.join(f"{c['words'] + c['human']}/{c['human']}/{c['cry']}" for _, c in sorted(five.items())))
print('  most:', ' '.join(f'{k}:{n}' for k, n in top.most_common(24)), '| cries', dict(cries.most_common(6)))
