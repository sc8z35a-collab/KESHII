#!/bin/bash
# make.sh <work dir> <font dir> [scale]: draws all plates of the anatomical chart into docs/anatomy
# game1.png and game2.png (cuts through a body, drawn by the game: keshii_host inside / inside2) have to lie in the work dir.
set -e
R=$(cd "$(dirname "$0")/../.." && pwd)
W=$1
F=$2
K=${3:-1}
mkdir -p "$W" "$R/docs/anatomy"
C="g++ -std=c++20 -O3 -march=native -ffast-math -I$R/native/src"
if [ ! "$W/organs3d" -nt "$R/tools/anatomy/organs3d.cpp" ] || [ ! "$W/organs3d" -nt "$R/native/src/sim/anatomy.cpp" ]; then
  $C "$R/tools/anatomy/organs3d.cpp" "$R/native/src/sim/anatomy.cpp" -lpthread -o "$W/organs3d"
fi
if [ ! "$W/cells" -nt "$R/tools/anatomy/cells.cpp" ]; then $C "$R/tools/anatomy/cells.cpp" -lpthread -o "$W/cells"; fi
cd "$W"
./organs3d table table.json
while read -r n s; do
  if [ ! $n.png -nt organs3d ]; then ./organs3d $n $n.rgba $((s * K)); python3 -I "$R/tools/anatomy/topng.py" $n.rgba $n.png; fi
done <<< "front 15
deep 14
side 14
blood 16
nerves 14
bones 14
muscles 14
back 14
food 17
water 16
breath 16
brain 24
heart 21"
for c in skin muscle heart nerve sheath blood bone lung liver kidney bowel vessel cartilage retina cell; do
  if [ ! c_$c.png -nt cells ]; then ./cells $c c_$c.rgba $((400 * K)); python3 -I "$R/tools/anatomy/topng.py" c_$c.rgba c_$c.png; fi
done
python3 "$R/tools/anatomy/chart.py" "$W" "$W" "$F"
if [ -z "$NOSHOOT" ]; then node "$R/tools/anatomy/shoot.js" "$W/chart.html" "$R/docs/anatomy"; fi
