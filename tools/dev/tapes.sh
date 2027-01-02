#!/bin/bash
# tapes.sh <version> <minutes> "<scenes>" "<seeds>" [hz] : tapes into $S/wt/<version>/<scene>_<seed>.txt, 4 at a time
S=/tmp/claude-0/s/409333587856/scratchpad; export KESHII_ASSETS=/home/user/KESHII/assets
v=$1; o=$S/wt/$v${5:+_$5}; mkdir -p $o
for c in $3; do for s in $4; do echo "$c $s"; done; done | xargs -P ${P:-4} -L1 bash -c 'd='$S'/t/d_w'$v'$0_$1; mkdir -p $d; KESHII_DATA=$d timeout 580 '$S'/t/wit_'$v' $0 '$2' $1 '${5:-60}' > '$o'/$0_$1.txt 2>/dev/null || echo failed $0 $1'
