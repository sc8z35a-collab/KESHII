#!/usr/bin/env python3
# known.py [learn <what> <file.spv.txt ...>]: which ways of writing do our drawing programs use that the phone has never accepted?
#
# The driver of the POCO F7 (Adreno 825, 512.800) refuses whole programs because of single things in them, without saying which. So the list of what
# it has accepted is taken from the phone itself: known_vert.txt and known_frag.txt hold every kind of instruction, with the kinds of its operands,
# that occurs in a program seen to run there. The first word says since when: dev4 = accepted by 0.6-dev4 (read off the red numbers of the pause
# screen on 31 December 2026), v05 = in the light versions of 0.5's bodies, arms and rooms, which were seen on the phone too.
# plain and bare versions may use only dev4; everything else both.
import os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__)); SH = os.path.join(HERE, '../../native/shaders')
T = os.environ.get('SHADER_TOOLS', '/opt/android-sdk/ndk/30.0.16248370/shader-tools/linux-x86_64')
KINDS = {'full': [], 'lite': ['-DLITE'], 'plain': ['-DLITE', '-DPLAIN'], 'bare': ['-DLITE', '-DPLAIN', '-DBARE']}
# The way to a value in memory, step by step: S member of a structure, A array, R endless array, v vector, m matrix; DYN = by a number worked out
# at run time. What 0.6-dev5 was refused for on the phone: a component of a vector chosen by such a number (`F.sunTex[k]`), found in every
# program refused and in none accepted.
def path(TY, K, t, steps):
    c, t = TY[t][1][:2]; p = [c[:4]]
    for x in steps:
        k, a = TY[t]; d = '' if x in K else 'DYN'
        if k == 'Struct': p.append('S'); t = a[int(K[x][0])]
        else: p.append({'Array': 'A', 'RuntimeArray': 'R', 'Vector': 'v', 'Matrix': 'm'}[k] + d); t = a[0]
    return 'path ' + ' '.join(p) + ' -> ' + TY[t][0] + (TY[t][1][1] if TY[t][0] == 'Vector' else '')
def feats(p):
    T={}; F=set(); K={}; TY={}
    lines=[l.strip() for l in (open(p) if isinstance(p, str) else p) if 'Op' in l]
    def ty(i): return T.get(i,'?')
    R={}; PT={}
    for l in lines:
        m=re.match(r'(?:(%\S+) = )?Op(\w+)\s*(.*)',l)
        if not m: continue
        r,op,a=m[1],m[2],m[3].split()
        if op in('Name','MemberName','Source','SourceExtension','String','ExtInstImport','EntryPoint','Label','FunctionEnd','MemoryModel','Extension'): continue
        if op.startswith('Type'):
            TY[r]=(op[4:],a)
            if op=='TypeInt': T[r]='i' if a[1]=='1' else 'u'
            elif op=='TypeFloat': T[r]='f'
            elif op=='TypeBool': T[r]='b'
            elif op=='TypeVoid': T[r]='void'
            elif op in('TypeVector','TypeMatrix'): T[r]=('v' if op=='TypeVector' else 'm')+a[1]+ty(a[0])
            elif op=='TypeStruct': T[r]='S'
            elif op=='TypeRuntimeArray': T[r]='R['+ty(a[0])+']'
            elif op=='TypeArray': T[r]='A['+ty(a[0])+']'
            elif op=='TypePointer': T[r]='P'+a[0][:4]+'<'+ty(a[1])+'>'
            elif op=='TypeImage': T[r]='I'+'_'.join(a[1:])
            else: T[r]=op
            F.add('type '+T[r]); continue
        if op in('Decorate','MemberDecorate'):
            b=[x for x in a[1:] if not x.isdigit() and x[0]!='%'] ; F.add('dec '+op[0]+' '+' '.join(b)); 
            continue
        if op=='Capability': F.add('cap '+a[0]); continue
        if op in('Constant','ConstantComposite','ConstantTrue','ConstantFalse','ConstantNull','Undef'):
            R[r]=ty(a[0]); F.add(op+' '+ty(a[0])); K[r]=a[1:] ; continue
        if r and a and a[0] in T:
            R[r]=ty(a[0]); args=a[1:]
        else: args=a
        if op=='ExtInst': F.add('ext '+args[1]+' '+R.get(r,'')); continue
        at=[ (R.get(x,'L') if x[0]=='%' else x if not re.match(r'^-?[\d.]',x) else '#') for x in args]
        if op in('AccessChain','InBoundsAccessChain'): F.add(path(TY,K,PT.get(args[0]),args[1:])); PT[r]=a[0]
        elif r: PT[r]=a[0] if a else None
        if op in('AccessChain','InBoundsAccessChain'): F.add('chain '+R[r]+' from '+at[0]+' '+('dyn' if any(x not in K for x in args[1:]) else 'const')); continue
        if op in('Phi',): F.add('phi '+R[r]); continue
        if op in('Load','Store'):
            F.add(op+' '+(R[r] if op=='Load' else at[1])+' '+at[0].split('<')[0]+' '+' '.join(x for x in args if x[0]!='%')); continue
        if op=='CompositeExtract': F.add('extract '+R[r]+' '+at[0]); continue
        if op=='CompositeConstruct': F.add('construct '+R[r]); continue
        if op=='VectorShuffle': F.add('shuffle '+R[r]+' '+at[0]+' '+at[1]); continue
        F.add(op+' '+R.get(r,'')+' : '+' '.join(at))
    return F
def known(stage):
    k = {}
    for l in open(f'{HERE}/known_{stage}.txt'):
        if l.strip(): a, b = l.rstrip('\n').split(' ', 1); k[b] = a
    return k
def program(job):
    f, kind = job; o = tempfile.mktemp('.spv')
    r = subprocess.run([f'{T}/glslc', '--target-env=vulkan1.3', '-O', *KINDS[kind], '-I', SH, f'{SH}/{f}', '-o', o], capture_output=True, text=True)
    if r.returncode: return f, kind, None, r.stderr[:600]
    x = feats(subprocess.run([f'{T}/spirv-dis', o], capture_output=True, text=True).stdout.split('\n')); n = os.path.getsize(o); os.remove(o)
    return f, kind, x, n
if __name__ == '__main__':
    if len(sys.argv) > 3 and sys.argv[1] == 'learn':
        for p in sys.argv[3:]:
            st = 'vert' if '.vert.' in p else 'frag'; k = known(st) if os.path.exists(f'{HERE}/known_{st}.txt') else {}
            for x in feats(p): k.setdefault(x, sys.argv[2])
            open(f'{HERE}/known_{st}.txt', 'w').write(''.join(f'{v} {x}\n' for x, v in sorted(k.items())))
        sys.exit()
    ok = {s: known(s) for s in ('vert', 'frag')}; bad = {}; n = 0
    jobs = [(f, k) for f in sorted(os.listdir(SH)) if f[-5:] in ('.vert', '.frag') for k in KINDS]
    with ThreadPoolExecutor(4) as pool:
        for f, kind, x, size in pool.map(program, jobs):
            n += 1
            if x is None: print('FAIL', f, kind, size); bad[f, 'does not compile'] = [kind]; continue
            for y in x:
                w = ok[f[-4:]].get(y)
                if w is None or kind in ('plain', 'bare') and w == 'v05': bad.setdefault((f[-4:], y + ('' if w is None else '   (only seen in 0.5)')), []).append(f'{f[:-5]}:{kind}')
    for (s, y), l in sorted(bad.items(), key=lambda t: (t[0][0], -len(t[1]))): print('FAIL', s, '|', y, '<-', ' '.join(l))
    print(n, 'programs,', len(bad), 'ways of writing the phone has never accepted')
    sys.exit(bool(bad))
