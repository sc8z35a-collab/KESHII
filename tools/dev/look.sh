# look.sh <mode> <w> <h>: only the shaders have changed; build and one picture
S=/tmp/claude-0/s/409333587856/scratchpad; N=/tmp/claude-0/s/078070723035/scratchpad
bash $N/build.sh; cd $S/snap/b; MESA_SHADER_CACHE_DIR=$S/mesa_$(grep -m1 "model name" /proc/cpuinfo | cksum | cut -d" " -f1) VK_ICD_FILENAMES=/opt/lavapipe/lvp_icd.json KESHII_ASSETS=$S/dev_assets timeout 200 ./keshii_host $1 $S/shots/$1.png $2 $3 2>&1 | grep -v "^gpu\|^render"
