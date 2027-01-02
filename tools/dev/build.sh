S=/tmp/claude-0/s/409333587856/scratchpad; N=/tmp/claude-0/s/078070723035/scratchpad
mkdir -p $S/snap && python3 $N/snap.py /home/user/KESHII/native $S/snap/native
[ -f $S/snap/b/build.ninja ] || cmake -S $S/snap/native -B $S/snap/b -G Ninja -DCMAKE_BUILD_TYPE=Release > $N/cmake.log 2>&1
(cd $S/snap/b && ninja 2>&1 | grep -E "error|FAILED|undefined|warning:" | grep -v Wswitch | head -30) > $N/build.log; echo built >> $N/build.log
export MESA_SHADER_CACHE_DIR=$S/mesa_$(grep -m1 "model name" /proc/cpuinfo | cksum | cut -d" " -f1) VK_ICD_FILENAMES=/opt/lavapipe/lvp_icd.json KESHII_ASSETS=$S/dev_assets
bash /tmp/claude-0/s/409333587856/scratchpad/devlink.sh
for k in $@; do (mkdir -p $S/shots/$k $S/data_$k; rm -f $S/data_$k/save.bin $S/data_$k/film?.bin; cd $S/snap/b; KESHII_DATA=$S/data_$k KESHII_BLIND=1 timeout ${LIMIT:-500} ./keshii_host play $S/shots/$k ${SZ:-900 416} $N/$k.txt > $N/$k.log 2>&1; echo "exit $?" >> $N/$k.log) & done; wait; echo done >> $N/build.log
