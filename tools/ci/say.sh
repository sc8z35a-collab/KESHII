#!/bin/bash
# say.sh <folder of fail files>: everything that failed as notes of the run (at most ten a step, each of them read through the interface without a download) and as result.txt
cd "$1" 2>/dev/null || { echo "ok" > result.txt; exit 0; }
F=$(find . -type f -name '*.txt' ! -name result.txt | sort); n=$(echo "$F" | grep -c .)
{ [ "$n" = 0 ] && echo ok; for f in $F; do echo "== $(basename "$f" .txt)"; cat "$f"; done; } > result.txt; cat result.txt | tee -a "${GITHUB_STEP_SUMMARY:-/dev/null}"
# nine notes of up to 3,500 letters
[ "$n" = 0 ] && { echo "::notice title=result::ok"; exit 0; }
head -c 31000 result.txt | split -C 3400 -d - .part.; for p in .part.*; do t=$(sed 's/%/%25/g' "$p" | tr '\r' ' ' | awk '{printf "%s%%0A", $0}'); echo "::error title=$n failed::$t"; done; exit 1
