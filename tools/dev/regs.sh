# regs.sh [name:sedscript]: shaders of the working tree through the open Adreno compiler
S=/tmp/claude-0/s/409333587856/scratchpad
for f in shaders/body.frag shaders/body.vert shaders/wound.frag shaders/sleeve.frag shaders/common.glsl shaders/eraser.glsl src/render/gpu_types.h src/render/renderer.cpp; do cmp -s /home/user/KESHII/native/$f $S/snap/native/$f || cp /home/user/KESHII/native/$f $S/snap/native/$f; done
[ -n "$1" ] && cp $1 $S/snap/native/shaders/$2
(cd $S/snap/b && ninja 2>&1 | grep -E "error|FAILED" | head -5); bash $S/ir3.sh $S/snap/b/keshii_host cur > /dev/null 2>&1
echo "$1 $(python3 $S/ir3stat.py $S/ir3/cur.txt | grep -E "FRAG|VERT" | grep -E ' 3[2-7]/[12]' | grep -v BVERT | awk '{print $1,$2,$4,$8}' | tr '\n' ' ')"
