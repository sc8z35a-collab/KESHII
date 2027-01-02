#!/bin/bash
# strangers.sh <name> [seeds per process=10]: tstrangers on four processors, then the table
S=/tmp/claude-0/s/409333587856/scratchpad; export KESHII_ASSETS=/home/user/KESHII/assets; k=${2:-10}; d=$S/str/$1; mkdir -p $d
for i in 0 1 2 3; do $S/t/tstrangers $((i*k)) $k > $d/$i.txt 2>&1 & done; wait
python3 -I /home/user/KESHII/tools/witness/strangers.py $d/0.txt $d/1.txt $d/2.txt $d/3.txt | tee $d/sum.txt
grep -h ^deeds $d/?.txt | cut -c1-300 | head -2
