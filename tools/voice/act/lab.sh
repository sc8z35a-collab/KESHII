#!/bin/bash
# what is being tried in lab.yml just now
cd "$(dirname "$0")/../../.."; S=$IRODORI/space
ls -R $S | head -60; cat $S/requirements.txt $S/pyproject.toml 2>/dev/null | head -60
echo ==== codec; cat $S/irodori_tts/codec.py
echo ==== request; cat $S/irodori_tts/request.py | head -120
grep -n "ref_wav\|ref_latent\|encode_waveform\|ref_normalize\|max_ref" -r $S/irodori_tts/*.py | head -60
