#!/bin/bash
# test.sh <folder with the t_ programs> <file of pick.py> <share>/<of>: runs them four at a time; what failed goes to fail/<name>.txt, a few lines each
B=$(realpath "$1") L=$2 I=${3%/*} OF=${3#*/}; export B KESHII_ASSETS=$PWD/assets PACK=$PWD/assets/sounds.pack; mkdir -p fail log
one() { n=$1 t=$2; shift 2; d=$(mktemp -d); s=$SECONDS; KESHII_DATA=$d timeout "${LIMIT:-900}" "$B/t_$t" "$@" > "log/$n.txt" 2>&1; c=$?
  echo "$n $((SECONDS - s)) s exit $c"; [ $c = 0 ] || { echo "$n: exit $c$([ $c = 124 ] && echo ' (too slow)')"; grep -aiE "fail|not ok|assert" "log/$n.txt" | sed 's#/[^ ]*tests/##' | cut -c1-260 | head -8; tail -n 1 "log/$n.txt" | cut -c1-200; } > "fail/$n.txt"; [ -s "fail/$n.txt" ] || rm -f "fail/$n.txt"; }
export -f one
awk -v i="$I" -v n="$OF" 'NF && NR % n == i' "$L" | xargs -P 4 -I{} bash -c 'one {}'; true
