#!/bin/bash
# at.sh <folder> <git rev> <test>...: the program as it was at that revision in $S/<folder>, with today's tests <test> built against it as $S/t/<folder>_<test>
S=/tmp/claude-0/s/409333587856/scratchpad; d=$S/$1; rev=$2; n=$1; shift 2
if [ ! -f $d/b/build.ninja ]; then mkdir -p $d; git -C /home/user/KESHII archive $rev native tools/witness | tar x -C $d; ln -sfn /home/user/KESHII/assets $d/assets
  cmake -S $d/native -B $d/b -G Ninja -DCMAKE_BUILD_TYPE=Release > $d/cmake.log 2>&1; fi
(cd $d/b && ninja 2>&1 | grep -E "error|FAILED" | head -5)
for k in $@; do g++ -std=c++20 -O1 -w -I $d/native/src -I $d/native/third_party ${T:-$d/native/tests}/test_$k.cpp $(find $d/b/CMakeFiles/keshii_host.dir -name "*.o" | grep -v host_main) -lvulkan -lz -lpthread -o $S/t/${n}_$k 2>&1 | grep -E " error|undefined" | head -5 & done; wait
