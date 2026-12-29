# Speaks every line of lines.py with two free male voices (Style-Bert-VITS2, JVNV models) on this computer.
#   render.py <models dir> <bert dir> <out dir> [part/parts]
import os, sys, zlib
import torch
if not hasattr(torch.jit, 'script'): torch.jit.script = lambda f=None, **k: f if f else (lambda g: g)
import numpy as np
import wave
from style_bert_vits2.constants import Languages
from style_bert_vits2.nlp import bert_models
from style_bert_vits2.tts_model import TTSModel
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lines import T, NUMBERS, spoken

models, bert, out = sys.argv[1:4]
part, parts = (int(x) for x in (sys.argv[4] if len(sys.argv) > 4 else '0/1').split('/'))
torch.set_num_threads(int(os.environ.get('THREADS', '2')))
bert_models.load_model(Languages.JP, bert)
bert_models.load_tokenizer(Languages.JP, bert)
V = {}
for m in ('M1', 'M2'):
    d = f'{models}/jvnv-{m}-jp'
    V[m] = TTSModel(model_path=__import__('pathlib').Path(d + '/model.safetensors'), config_path=__import__('pathlib').Path(d + '/config.json'),
                    style_vec_path=__import__('pathlib').Path(d + '/style_vectors.npy'), device='cpu')
os.makedirs(out, exist_ok=True)
import talk
jobs = [(f'{t}_{i:02d}_{m}.wav', m, *T[t][:3], T[t][3][i][1]) for t in T for i in range(len(T[t][3])) for m in V]
jobs += [(f'Name_{n:02d}_{m}.wav', m, 'Neutral', 1.0, 1.05, spoken(n) + '、') for n in NUMBERS for m in V]
# the conversations: first one sentence for every meaning in either voice, then the next one, so that a half-finished set already says everything
rank, count = [], {}
for m, a, who, st, line, k, f in sorted(talk.jobs(), key=lambda j: j[2] != '.'):
    c = count[m, a, k] = count.get((m, a, k), 0) + 1
    any_ = count[m, a] = count.get((m, a), 0) + 1
    rank.append((0 if any_ == 1 or m == 'Tale' else c, len(rank), (f, f'M{k + 1}', *st, line)))
jobs += [j for _, _, j in sorted(rank)]
for n, (f, m, style, weight, pace, text) in enumerate(jobs):
    f = f'{out}/{f}'
    if n % parts != part or os.path.exists(f): continue
    seed = zlib.crc32(f.rsplit('/', 1)[1].encode())
    torch.manual_seed(seed); np.random.seed(seed)
    try: sr, a = V[m].infer(text, language=Languages.JP, speaker_id=0, style=style, style_weight=weight, length=1.0 / pace, sdp_ratio=0.35, noise=0.65, noise_w=0.85, line_split=False)
    except Exception as e: print('FAILED', text, e, flush=True); continue
    with wave.open(f'{f}.{part}.part', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr); w.writeframes(np.asarray(a, np.int16).tobytes())
    os.rename(f'{f}.{part}.part', f)
    if n % 20 == part: print(n, len(jobs), round(len(a) / sr, 2), flush=True)
print('DONE', part, flush=True)
