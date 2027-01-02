# Writes assets/script.pack: every sentence the erasers have ready, as words, with the mood it is meant in. Nothing of it is recorded; the
# game speaks them itself (native/src/voice). Whatever they put together on the spot does not stand here.
#   script.py            (after changing lines.py, talk.py, world.py, life.py, feel.py, human.py or more.py; pack.py writes the lists for C++)
import os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import numpy as np
from lines import T, NUMBERS, need, spoken
import talk, feel, world, ways
from pack import SHOUT, HUSH
SPOKEN, TALK, NAME = 2, 4, 5
STYLES = ['Neutral', 'Angry', 'Disgust', 'Fear', 'Happy', 'Sad', 'Surprise']


def rows():
    """kind, id, who says it so, need, feeling, style, weight, pace, how loud (0 as usual, 1 shouted, 2 hushed), words"""
    odd = feel.odd()
    for i, (k, (style, weight, pace, lines)) in enumerate(T.items()):
        for who, text in lines: yield SPOKEN, i, '.cwtp'.index(who), need(text), odd.get((k, text), 0), style, weight, pace, 1 if k in SHOUT else 2 if k in HUSH else 0, text
    for i, n in enumerate(NUMBERS): yield NAME, i, 0, 0, 0, 'Neutral', 1, 1.05, 0, spoken(n)
    at = dict(zip(talk.ORDER, np.cumsum([0] + [len(talk.ARGS[m]) for m in talk.ORDER]))); seen = set()
    for m, a, who, (style, weight, pace), text, _ in talk.LINES:
        q = (int(at[m]) + a, who, text)
        if q not in seen: seen.add(q); yield TALK, q[0], '.cwtp'.index(who), 0, int(bool(talk.opens(text))), style, weight, pace, 1 if m in ('BreakOff', 'NoForgive') else 0, text


if __name__ == '__main__':
    table, words, at, n = b'', b'', {}, 0
    for kind, i, who, nd, od, style, weight, pace, loud, text in rows():
        t = text.encode()
        if t not in at: at[t] = len(words); words += t
        table += struct.pack('<IHHBBBBBBBB', at[t], len(t), i, kind, who, nd, od, STYLES.index(style), min(255, round(weight * 20)), round(pace * 100), loud); n += 1
    out = os.path.join(HERE, '..', '..', 'assets', 'script.pack'); open(out, 'wb').write(struct.pack('<4sII', b'KSC1', n, len(words)) + table + words)
    print(n, 'sentences,', len(at), 'different,', len(words) / 1e6, 'MB of words')
