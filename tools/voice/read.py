# Turns the output of native/tests/test_talk.cpp into sentences, to check that what they say to each other makes sense.
import random, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import talk, lines as situations
by = {}
for m, a, who, st, line, v in talk.LINES: by.setdefault((talk.ORDER.index(m), a), []).append((who, line))
topics = [t for t in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../native/src/audio/topics.h')).read().split('{')[1].split('}')[0].replace('\n', ' ').replace(' ', '').split(',') if t]
r = random.Random(3)
name = lambda i: 'ABCDEFGHIJ'[i - 1] if 0 < i < 11 else str(i)
deeds = '-d' in sys.argv
for row in sys.stdin:
    k = row.split()
    if not k: continue
    if k[0] == 'L':
        t, a, o, m, g, ab, topic, p = float(k[1]), *map(int, k[2:9])
        link, subj, spot, so = map(int, k[9:13]) if len(k) > 12 else (-1,) * 4
        if topic < len(topics) - 1: print(f'{t:6.1f} {name(a)}>{name(o)} <{topics[topic]}>'); continue
        if m >= len(talk.ORDER): print('??', row); continue
        pool = by.get((m, g))
        if not pool: print(f'{t:6.1f} {name(a)}>{name(o)} !! NO LINE {talk.ORDER[m]} {talk.ARGS[talk.ORDER[m]][g] if g < len(talk.ARGS[talk.ORDER[m]]) else g}'); continue
        mine = [l for w, l in pool if w == talk.WHO[p]] or [l for w, l in pool if w == '.'] or [l for w, l in pool]
        if link >= 0 or ab >= 0 or subj >= 0 or spot >= 0: mine = [l for l in mine if not talk.opens(l)] or mine
        def bit(move, i):
            if i < 0: return ''
            q = by.get((talk.ORDER.index(move), i), [])
            return r.choice([l for w, l in q if w == talk.WHO[p]] or [l for w, l in q if w == '.'] or ['?'])
        print(f'{t:6.1f} {name(a)}>{name(o)} {bit("Link", link)}{name(ab) + "、" if ab >= 0 else bit("Who", subj)}{bit("At", spot)}{r.choice(mine)}{bit("So", so)}   [{talk.ORDER[m]} {talk.ARGS[talk.ORDER[m]][g]}]')
    elif k[0] == 'D':
        if deeds: print(f'{float(k[1]):6.1f}      {name(int(k[2]))}: {k[3]} {name(int(k[4])) if int(k[4]) > 0 else ""}')
    else: print(row.strip())
