"""count.py <name>=<tape,...> ...: what a stranger finds odd in each of these versions, and how much goes on in them. CLIPS: what every recording says.
Beside each version stands the same evening shuffled: if that is not found much odder, the counting is worth nothing."""
import collections, glob, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import watch
sets = collections.OrderedDict((a.split('=')[0], sorted(glob.glob(a.split('=')[1]))) for a in sys.argv[1:] if '=' in a)
show = [a for a in sys.argv[1:] if '=' not in a]
res = collections.OrderedDict()
for name, files in sets.items():
    odd, plain, reason, hours, lives, asked, back = collections.Counter(), collections.Counter(), collections.Counter(), 0, [], 0, 0
    mess = collections.Counter(); samples = collections.defaultdict(list)
    for f in files:
        T = watch.Tape(f); hours += T.n * T.minutes / 60
        for t, a, k, w in watch.judge(T):
            odd[k] += 1; q = T.reason(a, t); reason[k, q] += 1; samples[k].append(f'{os.path.basename(f)} {t:.0f}s {"ABCDEFGHIJKLMNOPQRSTUVWXYZ"[(a - 1) % 26]}: {w}  [{q}]')
        for t, a, k, w in watch.judge(watch.scramble(T)): mess[k] += 1
        lives.append(watch.life(T)); x, y = watch.questions(T); asked += x; back += y
    res[name] = dict(odd=odd, mess=mess, reason=reason, hours=hours, lives=lives, asked=asked, back=back, samples=samples, files=len(files))
names = list(res)
kinds = sorted({k for n in names for k in list(res[n]['odd']) + list(res[n]['mess'])})
print('odd things in 10 hours of one life' + ''.join(f' | {n:>22}' for n in names) + '     (in brackets: with a reason inside / the same shuffled)')
for k in kinds + ['ALL']:
    row = f'{k:34}'
    for n in names:
        r = res[n]; h = r['hours'] / 10
        o = sum(r['odd'].values()) if k == 'ALL' else r['odd'][k]; m = sum(r['mess'].values()) if k == 'ALL' else r['mess'][k]
        w = sum(v for (kk, q), v in r['reason'].items() if q != 'none' and (k == 'ALL' or kk == k))
        row += f' | {o / h:7.1f} ({w / h:5.1f}/{m / h:6.1f})'
    print(row)
print('and how much goes on')
for k in res[names[0]]['lives'][0] if res[names[0]]['lives'] else []:
    print(f'{k:34}' + ''.join(f' | {sum(l[k] for l in res[n]["lives"]) / max(len(res[n]["lives"]), 1):22.3f}' for n in names))
print(f'{"questions with a word back":34}' + ''.join(f' | {res[n]["back"]:12d} of {res[n]["asked"]:6d}' for n in names))
print(f'{"hours of one life, tapes":34}' + ''.join(f' | {res[n]["hours"]:14.1f} {res[n]["files"]:7d}' for n in names))
for k in show:
    for n in names:
        print(f'-- {k}, {n}'); print('\n'.join('  ' + x for x in res[n]['samples'].get(k, [])[:12]))
