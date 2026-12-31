"""rows.py < lines "<numbers> <sign> [note]": sets the state of rows in docs/REQUIREMENTS.md and docs/LEDGER.md. Numbers: 541-556,583"""
import re, sys
new = {}
for l in sys.stdin:
    if not l.strip() or l[0] == '#': continue
    n, s, *t = l.split(None, 2)
    for p in n.split(','):
        a, _, b = p.partition('-')
        for i in range(int(a), int(b or a) + 1): new[i] = (s, t[0].strip() if t else '')
count = {}
for f in ('docs/REQUIREMENTS.md', 'docs/LEDGER.md'):
    out, seen = [], set()
    for l in open(f).read().split('\n'):
        m = re.match(r'\| (\d+) \|', l)
        if m and int(m[1]) in new:
            i = int(m[1]); s, t = new[i]; seen.add(i); c = l.rstrip().rstrip('|').split(' | ')
            k = next((j for j in range(len(c) - 1, 0, -1) if re.match(r'\s*[☐◐☑📱]', c[j])), None)
            if k is None: print('?', f, i); out.append(l); continue
            if 'LEDGER' in f: c = c[:k] + [s] + ([t] if t else [x.strip() for x in c[k + 1:]] or [''])
            else: c = c[:k] + [s]
            l = ' | '.join(x.strip() if j else x for j, x in enumerate(c)) + ' |'
        if m and 'REQ' in f: count[l.rstrip(' |')[-1]] = count.get(l.rstrip(' |')[-1], 0) + 1
        out.append(l)
    open(f, 'w').write('\n'.join(out))
    if set(new) - seen: print(f, 'has no', sorted(set(new) - seen)[:20])
print(count)
