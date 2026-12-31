import sys,glob,collections,os,math
sys.path.insert(0,'/home/user/KESHII/tools/witness')
import watch
W='/tmp/claude-0/s/409333587856/scratchpad/wt/'
def one(name):
    rows={}
    for f in sorted(glob.glob(W+name+'/*.txt')):
        T=watch.Tape(f); h=T.n*T.minutes/600
        talk=[(r[0],r[2]) for r in T.rows if r[1]=='S' and (r[3]>0 or r[4]>0)]       # said to somebody
        inconv={(round(r[0],2),r[2]) for r in T.rows if r[1]=='S' and r[4]>0}
        toone={(round(r[0],2),r[2]) for r in T.rows if r[1]=='S' and r[4]<=0 and r[3]>0}
        says={(round(r[0],2),r[2]) for r in T.rows if r[1]=='S'}
        c=collections.Counter()
        for t,a,k,w in watch.judge(T):
            key=(round(t,2),a); where='talk' if key in inconv else 'call' if key in toone else 'alone' if key in says else 'deed'
            c[k,where]+=1
        n=collections.Counter(talk=len(inconv),call=len(toone),alone=len(says-inconv-toone)); n['deeds']=sum(1 for r in T.rows if r[1]=='D')
        rows[os.path.basename(f)]=(h,c,n)
    return rows
R={n:one(n) for n in sys.argv[1:]}
for n,r in R.items():
    H=sum(x[0] for x in r.values()); C=sum((x[1] for x in r.values()),collections.Counter()); N=sum((x[2] for x in r.values()),collections.Counter())
    print('==',n,'hours/10 %.2f'%H,{k:round(v/H) for k,v in N.items()})
    for w in ('talk','call','alone','deed'):
        s={k:v for (k,ww),v in C.items() if ww==w}; tot=sum(s.values())
        print(f'  {w:6} {tot/H:7.1f} per 10 h', f'({100*tot/max(N[w],1):.2f} per 100 lines)' if w!='deed' else f'({100*tot/max(N["deeds"],1):.2f} per 100 deeds)', {k:round(v/H,1) for k,v in sorted(s.items(),key=lambda x:-x[1])[:9]})
a,b=[R[x] for x in (sys.argv[1],sys.argv[-1])]
for label,num,den in (('all per hour',None,None),('talk','talk','talk'),('call','call','call'),('alone','alone','alone'),('deed','deed','deeds')):
    d=[]
    for f in sorted(set(a)&set(b)):
        x=[]
        for r in (a[f],b[f]):
            t=sum(v for (k,w),v in r[1].items() if num in (None,w)); x.append(t/(r[0] if den is None else max(r[2][den],1)*0.01))
        d.append(x[1]-x[0])
    m=sum(d)/len(d); s=math.sqrt(sum((x-m)**2 for x in d)/(len(d)-1)/len(d)); print(f'{label:14} change {m:+.2f} +- {1.96*s:.2f} (95 %, {len(d)} pairs)')
