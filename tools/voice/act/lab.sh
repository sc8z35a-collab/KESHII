#!/bin/bash
# what is being tried in lab.yml just now: the first voice through the actor
cd "$(dirname "$0")/../../.."; L=tools/voice/act
pip install -q "dacvae @ git+https://github.com/facebookresearch/dacvae" 2>&1 | tail -3; pip install -q torch==2.10.0 torchaudio==2.10.0 --index-url https://download.pytorch.org/whl/cpu 2>&1 | tail -1
mkdir -p m1; for i in 0 3; do tar xf data/voice/voices$i.tar -C m1 --wildcards '*_M1.opus'; done; ls m1 | wc -l
python -u $L/first.py m1 first || exit 1
python -u $L/lab.py first m1 out 2>&1 | tail -80
for f in out/*.mp3; do echo "PICTURE $(basename "$f")"; base64 "$f"; echo END; done
