import sys,os
sys.path.insert(0,'/home/user/KESHII/tools/voice')
from lines import T, NUMBERS
import talk
from collections import Counter
raw=set(os.listdir('/tmp/claude-0/s/409333587856/scratchpad/tts/raw'))
V=('M1','M2')
jobs=[f'{t}_{i:02d}_{m}.wav' for t in T for i in range(len(T[t][3])) for m in V]
n=[f'Name_{x:02d}_{m}.wav' for x in NUMBERS for m in V]
J=list(talk.jobs())
print('topics',len(jobs),'missing',sum(x not in raw for x in jobs),'| names missing',sum(x not in raw for x in n),'| talk',len(J),'missing',sum(x[-1] not in raw for x in J))
c=Counter(x[0] for x in J if x[-1] not in raw); print(c.most_common(70))
r=[x for x in J if x[0].startswith('Reel')]; print('reel takes',len(r),'different',len({x[4] for x in r}))
