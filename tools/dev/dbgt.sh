#!/bin/bash
# dbgt.sh <test>: the test linked with a dialogue.cpp that says on stderr how every talk begins and ends -> t/<test>_dbg
S=/tmp/claude-0/s/409333587856/scratchpad; B=$S/snap/b/CMakeFiles/keshii_host.dir; R=$S/snap/native
python3 $S/dbgt.py && g++ -std=c++20 -O1 -w -I $R/src/game -I $R/src -I $R/third_party -c $S/dbgt/dialogue.cpp -o $S/dbgt/dialogue.o && g++ -no-pie $S/t/t$1.o $S/dbgt/dialogue.o $(find $B -name "*.o" | grep -v "host_main\|/dialogue.cpp.o") -lvulkan -lz -lpthread -o $S/t/t$1_dbg
