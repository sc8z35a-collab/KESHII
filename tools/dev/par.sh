#!/bin/bash
# par.sh <program> <seconds> <tail> <part>...: the parts of one test side by side, each with a folder of its own
S=/tmp/claude-0/s/409333587856/scratchpad; export KESHII_ASSETS=/home/user/KESHII/assets; p=$1 t=$2 n=$3; shift 3
for i in $@; do mkdir -p $S/t/d_$p$i; (KESHII_DATA=$S/t/d_$p$i timeout $t $S/t/t$p $i > $S/t/r_$p$i.txt 2>&1; echo "exit $?" >> $S/t/r_$p$i.txt) & done; wait
for i in $@; do echo "== $p $i"; sed "s#/tmp/claude-0[^ ]*tests/##" $S/t/r_$p$i.txt | cut -c1-280 | tail -n $n; done
