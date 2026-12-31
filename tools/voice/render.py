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
from pitch import pitch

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
# Weights are folded in once and for all, and the reader of the text works in eight bits: the same voice in two thirds of the time.
from torch.nn.utils import remove_weight_norm
from torch.nn.utils.parametrize import is_parametrized, remove_parametrizations
def fold(net):
    for x in net.modules():
        try: remove_weight_norm(x)
        except ValueError: pass
        for p in ('weight',):
            if is_parametrized(x, p): remove_parametrizations(x, p)
reader = bert_models.load_model(Languages.JP, bert)
torch.quantization.quantize_dynamic(reader, {torch.nn.Linear}, dtype=torch.qint8, inplace=True)
for v in V.values(): v.load(); fold(v._TTSModel__net_g)
os.makedirs(out, exist_ok=True)
import talk
jobs = [(f'{t}_{i:02d}_{m}.wav', m, *T[t][:3], T[t][3][i][1]) for t in T for i in range(len(T[t][3])) for m in V]
names = [(f'Name_{n:02d}_{m}.wav', m, 'Neutral', 1.0, 1.05, spoken(n) + '、') for n in NUMBERS for m in V]
# the conversations: first one sentence for every meaning in each of the two voices, then the next one, so that a half-finished set already lets everybody say everything in his own voice
rank, count = [], {}
for m, a, who, st, line, k, f in sorted(talk.jobs(), key=lambda j: j[2] != '.'):
    c = count[m, a, k] = count.get((m, a, k), 0) + 1
    rank.append((min(c, 6) if m.startswith('Reel') else c if m in talk.LATEST or m == 'Tale' else c + 6, len(rank), (f, f'M{k + 1}', *st, line)))      # what is new comes first
rank = sorted(rank); fresh = [j for c, _, j in rank if c < 7]
# LEAD="OfHuman HuWish": these moves before everything else
lead = os.environ.get('LEAD', '').split(); lead = {f for m, *_, f in talk.jobs() if m in lead}
jobs = [j for _, _, j in rank if j[0] in lead] + jobs
jobs += fresh + names + [j for c, _, j in rank if c >= 7]
# The first voices (0.2) are the measure: nobody speaks higher than those did in the same mood. A take that comes out too high is spoken again, never bent afterwards.
CEILING = dict(Neutral=(218, 232), Sad=(228, 212), Disgust=(200, 222), Angry=(205, 262), Happy=(262, 255), Surprise=(245, 235), Fear=(330, 310))
FIRST = set(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'first.txt')).read().split())   # recordings of 0.2, which stay as they are
done = f'{out}/takes_{part}.txt'; judged = set()
for i in range(parts):
    if os.path.exists(f'{out}/takes_{i}.txt'): judged |= set(open(f'{out}/takes_{i}.txt').read().split())
def take(m, text, style, weight, pace, seed):
    torch.manual_seed(seed); np.random.seed(seed)
    sr, a = V[m].infer(text, language=Languages.JP, speaker_id=0, style=style, style_weight=weight, length=1.0 / pace, sdp_ratio=0.35, noise=0.65, noise_w=0.85, line_split=False)
    return sr, np.asarray(a, np.int16)
only = os.environ.get('ONLY')
for n, (f, m, style, weight, pace, text) in enumerate(jobs):
    if n % parts != part or f in judged or f in FIRST and os.path.exists(f'{out}/{f}') or only and not f.startswith(tuple(only.split(','))): continue
    judged.add(f); path = f'{out}/{f}'; top = CEILING[style][m == 'M2'] * (0.95 if f.startswith('Name_') else 1); best = None
    if os.path.exists(path):
        with wave.open(path) as w: best = (pitch(np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float32) / 32768, w.getframerate()), None, None)
    for k in range(5):
        if best and best[0] <= top: break
        try: sr, a = take(m, text, style, weight, pace, zlib.crc32(f.encode()) + k * 7919)
        except Exception as e: print('FAILED', text, e, flush=True); break
        p = pitch(a.astype(np.float32) / 32768, sr)
        if not best or p and p < best[0]: best = (p, sr, a)
    if best and best[1]:
        with wave.open(f'{path}.{part}.part', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(best[1]); w.writeframes(best[2].tobytes())
        os.rename(f'{path}.{part}.part', path)
    if best: open(done, 'a').write(f + '\n')
    if n % 20 == part: print(n, len(jobs), round(best[0]) if best else None, flush=True)
print('DONE', part, flush=True)
