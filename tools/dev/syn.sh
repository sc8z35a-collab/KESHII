#!/bin/bash
# syntax check of files in parallel: errors only, each once. Headers are compiled once (pch), and files that have not changed since they last passed are skipped
cd /home/user/KESHII/native; P=/tmp/claude-0/s/078070723035/scratchpad/pch; mkdir -p $P/game $P/ok
F="-std=c++20 -Wall -Wextra -Wno-switch -Wno-missing-field-initializers -Ithird_party -I../third_party"
new=$(find src -name '*.h' -printf '%T@ %p\n' | sort -rn | head -1 | cut -d' ' -f2)
one() { g++ $F -x c++-header src/game/$1.h -Isrc -o $P/game/$1.h.gch 2>&1 | grep -E "error" | sort -u | head -8; }
for h in game stage; do [ $P/game/$h.h.gch -nt $new ] || { rm -f $P/game/$h.h.gch; one $h & }; done; wait
[ $# -eq 0 ] && set -- src/game/*.cpp src/render/*.cpp src/sim/*.cpp src/audio/*.cpp
export F P new
chk() { k=$P/ok/$(echo $1 | tr / _); [ $k -nt $1 ] && [ $k -nt $new ] && return; o=$(g++ -fsyntax-only -I$P $F -Isrc $1 2>&1 | grep -E "error|warning" | sort -u | head -12); [ -z "$o" ] && touch $k || echo "$o"; }; export -f chk
printf '%s\n' "$@" | xargs -P 4 -I{} bash -c 'chk {}' | sort | uniq -c | sort -rn | head -40
echo syn done
