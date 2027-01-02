#!/bin/bash
# wit.sh <old|new> : builds the witness against that version
S=/tmp/claude-0/s/409333587856/scratchpad
if [ $1 = old ]; then R=$S/old/native; B=$S/old/b/CMakeFiles/keshii_host.dir; elif [ $1 = new ]; then R=$S/snap/native; B=$S/snap/b/CMakeFiles/keshii_host.dir; else R=$S/$1/native; B=$S/$1/b/CMakeFiles/keshii_host.dir; fi
g++ -std=c++20 -O1 -Wall -Wno-switch -Wno-missing-field-initializers -I $R/src -I $R/third_party /home/user/KESHII/native/tests/test_witness.cpp $(find $B -name "*.o" | grep -v host_main) -Wl,--wrap=_ZN4mind4Mind4feelERKNS_5EventE -lvulkan -lz -lpthread -o $S/t/wit_$1 2>&1 | grep -E "error|undefined" | sort -u | head -20
