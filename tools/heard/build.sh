#!/bin/bash
# build.sh <native folder> <objects of its host build> <output> [old]: old = the state of 0.5, where a recording was chosen by its number and had no words with it
set -e
R=$1 B=$2 O=$3 H=$(cd "$(dirname "$0")" && pwd)
if [ "$4" = old ]; then D=('-DMOUTH=0.f' '-DWORDY(r)=(r.clip>=0)' '-DSEC(r)=(g->bank[r.clip].sec)' '-DTEXT(r)=(std::string())')
else D=('-DMOUTH=Mouth{}' '-DWORDY(r)=(r.line||r.clip>=0)' '-DSEC(r)=(r.line?r.line->sec:g->bank[r.clip].sec)' '-DTEXT(r)=(r.line?r.line->text:std::string())'); fi
g++ -std=c++20 -O2 -w -I "$R/src" -I "$R/tests" -I "$R/third_party" "${D[@]}" -c "$H/heard.cpp" -o "$O.o"
g++ "$O.o" $(find "$B" -name '*.o' | grep -v host_main) -lvulkan -lz -lpthread -o "$O"
