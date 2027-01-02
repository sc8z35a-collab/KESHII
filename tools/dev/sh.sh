#!/bin/bash
# every shader, full and lite: errors only
G=/opt/android-sdk/ndk/30.0.16248370/shader-tools/linux-x86_64/glslc
cd /home/user/KESHII/native/shaders; mkdir -p /tmp/claude-0/s/078070723035/scratchpad/spv
ls *.vert *.frag | xargs -P 4 -I{} sh -c "for l in '' -DLITE; do $G --target-env=vulkan1.3 -O \$l -I . {} -o /tmp/claude-0/s/078070723035/scratchpad/spv/{}\$l.spv 2>&1 | head -6; done"
echo shaders done
