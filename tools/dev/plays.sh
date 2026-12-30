#!/bin/bash
# plays.sh <folder> <scripts…>: each script in its own new folder, nothing is ever removed
S=/tmp/claude-0/s/409333587856/scratchpad; N=/tmp/claude-0/s/078070723035/scratchpad; R=$1; shift; mkdir -p $R/sheet
export S N R MESA_SHADER_CACHE_DIR=$S/mesa_$(grep -m1 "model name" /proc/cpuinfo | cksum | cut -d" " -f1) VK_ICD_FILENAMES=/opt/lavapipe/lvp_icd.json KESHII_ASSETS=${KESHII_ASSETS:-/home/user/KESHII/assets} KESHII_BLIND=1
one() { k=$1; mkdir -p $R/$k $R/data_$k; cd $S/snap/b; KESHII_DATA=$R/data_$k timeout ${LIMIT:-280} ./keshii_host play $R/$k ${SIZE:-900 416} $N/$k.txt > $R/$k.log 2>&1; echo "$k exit $?, $(ls $R/$k | wc -l) pictures, $(grep 'validation errors' $R/$k.log | tail -1)"; }
export -f one; printf '%s\n' "$@" | xargs -P 4 -I{} bash -c 'one {}'
