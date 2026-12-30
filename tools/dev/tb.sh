#!/bin/bash
# tb.sh [stage|talk|gait|mind|life|game]...: snapshot build of the game's objects, then these test programs, linked against the same objects ($S/t/t<name>). Nothing is compiled twice.
S=/tmp/claude-0/s/409333587856/scratchpad; N=/tmp/claude-0/s/078070723035/scratchpad; B=$S/snap/b/CMakeFiles/keshii_host.dir; R=$S/snap/native
bash $N/build.sh; grep -E 'error|FAILED|undefined' $N/build.log
one() { f=$R/tests/test_$1.cpp; o=$S/t/t$1.o; new=$(find $R/src -name '*.h' -newer $o 2>/dev/null | head -1)
  if [ ! -f $o ] || [ -n "$new" ] || [ $f -nt $o ]; then rm -f $o $S/t/t$1; g++ -std=c++20 -O1 -Wall -Wextra -Wno-switch -Wno-missing-field-initializers -I $R/src -I $R/third_party -c $f -o $o 2>&1 | grep -E "error|warning" | sort -u | head -12; fi
  [ -f $o ] && g++ $o $(find $B -name "*.o" | grep -v host_main) -lvulkan -lz -lpthread -o $S/t/t$1 2>&1 | grep -E "undefined|error" | sort -u | head; }
for k in $@; do one $k & done; wait
