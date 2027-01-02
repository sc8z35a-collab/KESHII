import sys, subprocess, collections
exe, f = sys.argv[1:3]; L = [l.split() for l in open(f)]; A = sorted({a for l in L for a in l}); 
o = subprocess.run(['addr2line', '-f', '-C', '-e', exe], input='\n'.join('0x' + a for a in A), capture_output=True, text=True).stdout.split('\n')
N = {a: o[2 * i].split('(')[0][:60] for i, a in enumerate(A)}
S = collections.Counter(); T = collections.Counter()
for l in L:
    if l: S[N[l[0]]] += 1
    for q in {N[a] for a in l}: T[q] += 1
n = len(L); print(n, 'samples'); print('self :', ', '.join(f'{k} {100*v/n:.1f}' for k, v in S.most_common(28))); print('total:', ', '.join(f'{k} {100*v/n:.0f}' for k, v in T.most_common(45)))
