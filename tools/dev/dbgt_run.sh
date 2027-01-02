#!/bin/bash
# dbgt_run.sh <part> <seeds>: how talks begin, end and why
S=/tmp/claude-0/s/409333587856/scratchpad; cd $S/t; P=$1; shift
for s in $@; do echo $s; done | KESHII_ASSETS=/home/user/KESHII/assets xargs -P 4 -I{} bash -c "./taudit_dbg $P 14 {} 2> $S/dbgt/e{} | head -1 | cut -c1-190"
cat $(for s in $@; do echo $S/dbgt/e$s; done) > $S/dbgt/all
awk '/^CONV/{ if($2=="refuse") k="refuse "$3; else if ($2=="broken") k="broken cause "$4; else if ($2=="end") {k="talks"; t+=$4; n++; h[$4>8?9:$4]++} else if ($2=="begin") k="begin "$8; else if ($2=="taken") k="taken"; else next; c[k]++} END{for(k in c) print c[k],k; printf "turns per talk %.1f:", t/n; for(i=0;i<10;i++) printf " %d", h[i]; print ""}' $S/dbgt/all | sort -rn
grep -h "CONV from" $S/dbgt/all | awk '{print $3}' | sort | uniq -c | sort -rn | head -12 | while read n a; do echo "$n $(addr2line -Cfe $S/t/taudit_dbg $a | head -1 | cut -c1-60)"; done
