#!/bin/bash
# all.sh [names]: build once, then every test at once (4 in parallel, those that took longest last time first); summary of failures in $S/t/all.txt
S=/tmp/claude-0/s/409333587856/scratchpad; export S KESHII_ASSETS=/home/user/KESHII/assets PACK=/home/user/KESHII/assets/sounds.pack
[ "$NOBUILD" ] || bash $S/tb.sh stage gait game talk mind life world state clean raids audit carry > $S/t/all_build.txt 2>&1
run() { n=$1; shift; mkdir -p $S/t/d_$n; export KESHII_DATA=$S/t/d_$n; t0=$(date +%s.%N); timeout ${LIMIT:-400} "$@" > $S/t/r_$n.txt 2>&1; c=$?; echo "$(date +%s.%N) - $t0" | bc > $S/t/sec_$n; [ $c = 0 ] || { echo "== $n exit $c"; grep -iE "fail|not ok|assert" $S/t/r_$n.txt | sed "s#/tmp/claude-0.*tests/##" | cut -c1-250 | head -12; tail -n 1 $S/t/r_$n.txt | cut -c1-200; }; }
export -f run
( echo "carry $S/t/tcarry /home/user/KESHII/native/tests"; echo "gait $S/t/tgait"; echo "talk $S/t/ttalk"; echo "mind $S/t/tmind"; echo "life $S/t/tlife"; echo "game $S/t/tgame"; for i in $(seq 0 13); do echo "w$i $S/t/tworld $i"; done; for i in $(seq 0 35); do echo "s$i $S/t/tstage $i"; done; for i in 0 1 2 3; do echo "r$i $S/t/traids $i"; done; for i in 0 1 2 3; do echo "a$i $S/t/taudit $i"; done; for i in 0 1 2; do echo "e$i $S/t/tstate $i"; echo "c$i $S/t/tclean $i"; done ) | { [ -n "$1" ] && grep -E "^($(echo $@ | tr ' ' '|')) " || cat; } | while read n c; do echo "$(cat $S/t/sec_$n 2>/dev/null || echo 60) $n $c"; done | sort -rn | cut -d' ' -f2- | xargs -P 4 -I{} bash -c 'run {}' > $S/t/${O:-all}.txt
echo tests done >> $S/t/${O:-all}.txt
