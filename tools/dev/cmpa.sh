#!/bin/bash
# cmpa.sh <part> "<seeds>" <exe...>: the audit of one part over several seeds, one line each
P=$1; SEEDS=$2; shift 2
S=/tmp/claude-0/s/409333587856/scratchpad; cd $S/t
for e in "$@"; do for s in $SEEDS; do echo "$e $s"; done; done | KESHII_ASSETS=/home/user/KESHII/assets xargs -P 4 -L 1 bash -c 'r=$(./$0 '$P' 14 $1 | head -1 | cut -c1-190); echo "$0 $1: $r"' | sort
