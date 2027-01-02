#!/bin/bash
# asan.sh <stage parts>: the stage test with address and bounds checks
S=/tmp/claude-0/s/409333587856/scratchpad; R=${R:-$S/snap/native}; O=$S/build/asan; mkdir -p $O
export R O; one() { o=$O/$(basename $1 .cpp).o; [ $o -nt $1 ] && [ -z "$(find $R/src -name '*.h' -newer $o | head -1)" ] || g++ -std=c++20 -O1 -g1 -fsanitize=address,bounds -fno-omit-frame-pointer -w -I $R/src -I $R/third_party -c $1 -o $o 2>&1 | grep error; }; export -f one
ls $R/src/{sim,game,render,core,audio}/*.cpp $R/src/platform/*.cpp $R/tests/test_stage.cpp 2>/dev/null | grep -v "host_main\|android" | xargs -P 4 -I{} bash -c 'one {}'
g++ -fsanitize=address,bounds $O/*.o $(find $S/snap/b/CMakeFiles/keshii_host.dir -name '*.o' | grep -E 'gfx|third_party|gen') -lvulkan -lz -lpthread -o $S/t/astage 2>&1 | grep -E "undefined|error" | sort -u | head
for p in $@; do ASAN_OPTIONS=detect_leaks=0 KESHII_ASSETS=/home/user/KESHII/assets timeout 900 $S/t/astage $p > $S/t/a_$p.txt 2>&1; echo "asan $p exit $?"; done
