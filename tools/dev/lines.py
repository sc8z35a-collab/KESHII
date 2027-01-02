# lines.py <exe> <out> <function>: which lines of that function the time goes to
import sys, subprocess, collections
exe, f, fn = sys.argv[1:4]; L = [l.split() for l in open(f)]; A = sorted({l[0] for l in L if l})
o = subprocess.run(['addr2line', '-f', '-C', '-i', '-a', '-e', exe], input='\n'.join('0x' + a for a in A), capture_output=True, text=True).stdout.split('\n')
N = {}; cur = None
for q in o:
    if q.startswith('0x'): cur = q[2:].lstrip('0'); N[cur] = []
    elif cur is not None and q: N[cur].append(q)
C = collections.Counter(); n = 0
for l in L:
    if not l: continue
    v = N.get(l[0].lstrip('0'), [])
    if any(fn in x for x in v[0::2]):
        n += 1
        # the outermost place inside that function
        for i in range(len(v) - 2, -1, -2):
            if fn in v[i]: C[v[i + 1].split('/')[-1].split(' ')[0]] += 1; break
print(n, 'of', len(L)); print(', '.join(f'{k} {100 * v / len(L):.1f}' for k, v in C.most_common(24)))
