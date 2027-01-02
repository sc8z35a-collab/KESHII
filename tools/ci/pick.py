#!/usr/bin/env python3
"""Which tests does a change need?  pick.py [all] < changed files, one a line      prints one line a run: <name> <test> [arguments]"""
import re, sys
N = dict(carry=0, gait=0, talk=0, mind=0, life=0, walk=0, game=11, nature=0, physics=0, marks=0, laws=0, ways=0, dreams=0, voice=0, world=14, stage=36, raids=4, audit=4, state=3, clean=4, town=3, drops=5)
MIND = 'stage talk audit marks dreams'.split()
# file name (without folder) begins with -> tests
WAYS = [('nature|physics|fluids|gas|film|heat|laws', 'nature laws physics stage gait'), ('marks', 'ways marks talk stage'), ('gait|stride|climb', 'gait stage world'), ('eraser|anim|face|anatomy', 'life mind stage'), ('will|heads|aims|dear|soul|heart|mind|wish|minds|marks|duty|moods', ' '.join(MIND)),
        ('dialogue|talk|speech|phrase|script|words', 'talk voice audit'), ('takes|bank|mixer|utter|hearing', 'voice laws'), ('clean', 'clean'), ('raid', 'raids'), ('state|save|archive', 'state carry'), ('folk|road|parked|fauna|wild', 'town world'),
        ('path|guide|den|commune|server|hunters|garden', 'world stage'), ('game|flow|look|shop|work', 'game'), ('stage|society', 'stage gait world talk')]
def pick(files):
    got = set()
    for f in files:
        b = f.rsplit('/', 1)[-1]
        if m := re.match(r'test_(\w+)\.cpp', b): got |= {m[1]} & set(N)
        elif f.startswith('native/tests/'): got |= {'stage'}
        elif f.startswith(('native/src/sim', 'native/src/game', 'native/src/audio', 'native/src/voice', 'native/src/core')):
            t = next((t for r, t in WAYS if re.match(r, b)), 'stage game'); got |= set(t.split())
        elif f == 'native/CMakeLists.txt': got |= {'nature', 'game'}
    return got
def runs(names):
    for n in sorted(names):
        if N[n]:
            for i in range(N[n]): yield f'{n}{i} {n} {i + (n == "town")}'
        elif n == 'dreams':
            for i in (0, 2, 3, 4, 5): yield f'{n}{i} {n} {i}'
        else: yield f'{n} {n}' + (' native/tests' if n == 'carry' else '')
if __name__ == '__main__': print('\n'.join(runs(N if 'all' in sys.argv[1:] else pick(sys.stdin.read().split()))))
