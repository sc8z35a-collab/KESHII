"""deeds.py <name>=<tape,...> ... [top]: how long they stay with one thing, seen from outside, and what they spend their time with.
A stretch: the same thing with the same one, even if it pauses for up to two seconds in between."""
import collections, glob, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import watch
def stretches(T):
    by = collections.defaultdict(list)
    for r in T.rows:
        if r[1] == 'D': by[r[2]].append(r)
    for a, l in by.items():
        out = []
        for i, r in enumerate(l):
            e = l[i + 1][0] if i + 1 < len(l) else T.end
            if r[4] == '-': continue
            if out and out[-1][0] == r[4] and out[-1][1] == r[3] and r[0] - out[-1][3] < 2: out[-1][3] = e
            else: out.append([r[4], r[3], r[0], e])
        for d, w, t0, t1 in out: yield a, d, w, t0, t1
def main():
    top = next((int(a) for a in sys.argv[1:] if '=' not in a), 40)
    res = collections.OrderedDict()
    for a in sys.argv[1:]:
        if '=' not in a: continue
        name, pat = a.split('=')
        n, dur, life, kinds = collections.Counter(), collections.defaultdict(list), 0, []
        for f in sorted(glob.glob(pat)):
            T = watch.Tape(f); life += T.n * T.minutes; k = set()
            for who, d, w, t0, t1 in stretches(T): n[d] += 1; dur[d].append(t1 - t0); k.add(d)
            kinds.append(len(k))
        res[name] = (n, dur, life, kinds)
    med = lambda l: sorted(l)[len(l) // 2] if l else 0
    for name, (n, dur, life, kinds) in res.items():
        every = [x for l in dur.values() for x in l]
        print(f'{name}: {len(every) / life:.2f} stretches a minute, median {med(every):.1f} s, under 1.5 s {sum(x < 1.5 for x in every) / len(every):.0%}, over 10 s {sum(x > 10 for x in every) / len(every):.0%}; kinds in one tape {sum(kinds) / len(kinds):.1f}, in all {len(n)}')
    names = list(res); share = collections.Counter()
    for name in names:
        n, dur, life, _ = res[name]
        for d in dur: share[d] = max(share[d], sum(dur[d]) / life / 60)
    print(f'{"":10}' + ''.join(f'| {x:>26} ' for x in names) + '  (share of its life, stretches in an hour of it, median seconds)')
    for d, _ in share.most_common(top):
        print(f'{d:10}' + ''.join(f'| {sum(res[x][1][d]) / res[x][2] / 60:7.1%} {60 * res[x][0][d] / res[x][2]:8.1f} {med(res[x][1][d]):8.1f} ' for x in names))
main()
