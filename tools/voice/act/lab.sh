#!/bin/bash
# what is being tried in lab.yml just now: two dozen recordings as they will be, the source of the decoder
cd "$(dirname "$0")/../../.."; L=tools/voice/act
curl -sSfL -o opus.tgz https://downloads.xiph.org/releases/opus/opus-1.3.1.tar.gz && sha256sum opus.tgz
mkdir -p o && tar xzf opus.tgz -C o --strip-components=1 && (cd o && tar cJf ../opus.txz COPYING include src celt silk *.mk 2>/dev/null); ls -l opus.txz; echo "PICTURE opus.txz"; base64 opus.txz; echo END
pip install -q "dacvae @ git+https://github.com/facebookresearch/dacvae" 2>&1 | tail -3; pip install -q torch==2.10.0 torchaudio==2.10.0 --index-url https://download.pytorch.org/whl/cpu 2>&1 | tail -1
mkdir -p m1; for i in 0 1 3; do tar xf data/voice/voices$i.tar -C m1 --wildcards '*_M1.opus'; done; ls m1 | wc -l
python -u $L/first.py m1 first 2>&1 | grep -v Warn | tail -9
cat > few.py <<'P'
import sys; sys.path[:0] = ['tools/voice/act', 'tools/voice']
import record, random
J = record.jobs(); print(len(J), 'sentences'); random.seed(4); some = random.sample(J, 96); record.jobs = lambda: some
sys.argv = ['record.py', 'first', 'raw', '0/1']; exec(compile(open('tools/voice/act/record.py').read().split("if __name__ == '__main__':")[1].join(['if 1:', '']).replace('J = jobs()', 'J = record.jobs()').replace('jobs()', 'jobs()'), 'r', 'exec'), {**record.__dict__, 'record': record, '__name__': 'x'})
P
time python -u few.py 2>&1 | grep -v Warn | tail -20
cut -f2- raw/0.txt | sort | cut -c1-150 | head -100; du -sb raw
python - <<'P'
import glob, numpy as np, soundfile as sf
R = [l.rstrip('\n').split('\t') for l in open('raw/0.txt')]; pick = {}
for r in R: pick.setdefault(r[1], r)
y = np.concatenate([np.concatenate([sf.read(f'raw/{r[0]}.ogg', dtype='float32')[0], np.zeros(14000, np.float32)]) for r in list(pick.values())[:16]]); sf.write('out/now.mp3', y, 48000, format='MP3', subtype='MPEG_LAYER_III')
P
for f in out/*.mp3; do echo "PICTURE $(basename "$f")"; base64 "$f"; echo END; done
