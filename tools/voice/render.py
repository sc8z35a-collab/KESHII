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
jobs = [(t, i, m) for t in T for i in range(len(T[t][3])) for m in V] + [('Name', n, m) for n in NUMBERS for m in V]
for n, (t, i, m) in enumerate(jobs):
    if n % parts != part: continue
    f = f'{out}/{t}_{i:02d}_{m}.wav'
    if os.path.exists(f): continue
    if t == 'Name': style, weight, pace, text = 'Neutral', 1.0, 1.05, spoken(i) + '、'
    else: style, weight, pace, text = *T[t][:3], T[t][3][i][1]
    seed = zlib.crc32(f.rsplit('/', 1)[1].encode())
    torch.manual_seed(seed); np.random.seed(seed)
    sr, a = V[m].infer(text, language=Languages.JP, speaker_id=0, style=style, style_weight=weight, length=1.0 / pace, sdp_ratio=0.35, noise=0.65, noise_w=0.85, line_split=False)
    with wave.open(f + '.part', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr); w.writeframes(np.asarray(a, np.int16).tobytes())
    os.rename(f + '.part', f)
    print(n, len(jobs), f, round(len(a) / sr, 2), flush=True)
print('DONE', part, flush=True)
