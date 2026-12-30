import re
S='/tmp/claude-0/s/409333587856/scratchpad/'
p=S+'snap/native/src/game/dialogue.cpp'; t=open(p).read()
def sub(a,b,n=1):
    global t
    assert a in t,a[:80]; t=t.replace(a,b,n)
# why a talk cannot begin
i=t.index('bool Stage::converse('); j=t.index('Convo c;',i); head=t[i:j]; n=[0]
def r(m): n[0]+=1; return 'return (fprintf(stderr,"CONV refuse %d\\n",%d), false);'%(n[0],n[0])
head=re.sub(r'return false;',r,head)
head=head.replace('fprintf(stderr,"CONV refuse %d\\n",','fprintf(stderr,"CONV refuse %d %s\\n",')
head=re.sub(r'(CONV refuse %d %s\\n",\d+)',r'\1, name(a.will.now.deed)',head)
t=t[:i]+head+t[j:]
sub('    c.over = true, peace_','    fprintf(stderr,"CONV end turns %d budget %d t %.1f outcome %.2f bye %d leaves %d\\n", c.turns, c.budget, c.t, outcome, c.bye, c.leaves);\n    c.over = true, peace_')
sub('        if (broken) {\n','        if (broken) {\n fprintf(stderr,"CONV broken cause %d turns %d t %.1f feel %d dist %.2f who %s panic %.2f ordeal %d\\n", cause, c.turns, c.t, int(broken->heart.feel), length(shoulder(*a) - shoulder(*b)), broken==a?"a":"b", broken->e.mind.emo[PANIC], int(broken->e.mind.ordeal.tier()));\n')
sub('    convos_.push_back(c);\n    (void)fx;','    fprintf(stderr,"CONV begin aim %d budget %d deed %s\\n", aim, c.budget, name(a.will.now.deed));\n    convos_.push_back(c);\n    (void)fx;')
sub('        convos_.push_back(c), taken_++;','        fprintf(stderr,"CONV taken\\n"); convos_.push_back(c), taken_++;')
sub('void Stage::part(Convo& c, float outcome) {\n    if (c.over) return;','void Stage::part(Convo& c, float outcome) {\n    if (c.over) return;\n    { void* fr[5]; int n = backtrace(fr, 5); fprintf(stderr, "CONV from"); for (int i = 1; i < n; i++) fprintf(stderr, " %p", fr[i]); fprintf(stderr, " t %.1f turns %d\\n", c.t, c.turns); }')
t='#include <execinfo.h>\n'+t
open(S+'dbgt/dialogue.cpp','w').write(t)
