# lab.py <references> <first recordings> <out>: some sentences in several ways; how near each comes to the first voice
import glob, os, random, sys, time, zlib
import numpy as np, torch, torchaudio, soundfile as sf
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, os.path.dirname(HERE)]
from actor import *; from record import feel, trim
from direct import direct, S
refs, m1, out = sys.argv[1:4]
OF = dict(fright='Fear', beg='Fear', fall='Fear', burn='Fear', scream='Fear', ache='Sad', panic='Fear', hush='Neutral', uneasy='Neutral', weep='Sad', wail='Sad', sorrow='Sad', fury='Angry', anger='Angry', sneer='Angry', joy='Happy', glad='Happy', chat='Neutral', talk='Neutral', start='Surprise', foul='Disgust')
SAY = [('HandNear', 'w', 'Fear', 'やめて……こないで、おねがいだから！'), ('Torn', '.', 'Fear', 'ぎゃああっ！腕が、おれの腕が！'), ('GriefCry', '.', 'Sad', 'いやだ、いくな……目をあけてくれよ！'), ('Fight', 't', 'Angry', 'ふざけるな、てめえ、ぶっとばすぞ！'),
       ('Chat', '.', 'Neutral', 'なあ、きのうの夜、なにか音がしなかったか。'), ('BoxJoy', 'c', 'Happy', 'やった、箱に入れたぞ！外に出られるんだ！'), ('Insult', 'c', 'Angry', 'おまえの頭、もう半分しかないじゃないか。'), ('Filth', '.', 'Disgust', 'うわ、くさい。さわるなよ、きたないな。'), ('Death', '.', 'Sad', 'もう、あいつはうごかない。うごかないんだ。')]
import transformers
E = transformers.WavLMForXVector.from_pretrained('microsoft/wavlm-base-plus-sv').eval(); X = transformers.AutoFeatureExtractor.from_pretrained('microsoft/wavlm-base-plus-sv')
@torch.inference_mode()
def who(x, sr):
    y = torchaudio.functional.resample(torch.from_numpy(np.asarray(x, np.float32)), sr, 16000).numpy(); e = E(**X(y, sampling_rate=16000, return_tensors='pt')).embeddings[0]; return e / e.norm()
random.seed(5); F = sorted(glob.glob(m1 + '/*_M1.opus')); some = random.sample(F, 60); V = torch.stack([who(*sf.read(p, dtype='float32')) for p in some]); mid = V[:40].mean(0); mid /= mid.norm()
print('first voice to itself', [round(float(mid @ v), 3) for v in V[40:]], flush=True)
a = actor(4); W = {}
for how in ('feeling', 'neutral', 'voiceless'):
    t = time.time(); R = []
    for topic, w, style, text in SAY:
        x, whole, pace = direct('line', topic, '.', style, text, 0, 0); s = __import__('direct').scene('line', topic, style, text)
        ref = f"{refs}/{OF.get(s, style) if how != 'neutral' else 'Neutral'}.pt"
        R.append(SamplingRequest(text=x, ref_latent=ref, style_caption=whole if how != 'voiceless' else None, seed=zlib.crc32(text.encode()) & 0x7fffffff, duration_scale=pace))
    got = []
    for r in R: got.append(a.synthesize(r).audio.squeeze().float().numpy())
    for (topic, w, style, text), y in zip(SAY, got):
        y = trim(y); e = who(y, 48000); f = feel(y); print(how, topic, 'like the first %.3f' % float(mid @ e), 'height %.0f melody %.1f loud %.1f breath %.2f' % f, '%.1f s' % (len(y) / 48000), flush=True)
    W[how] = np.concatenate([np.concatenate([trim(y) / max(1e-3, np.abs(y).max()) * 0.8, np.zeros(16000, np.float32)]) for y in got]); print(how, round(time.time() - t), 's')
    sf.write(f'{out}/{how}.wav', W[how], 48000); os.system(f'ffmpeg -v error -y -i {out}/{how}.wav -ac 1 -b:a 48k {out}/{how}.mp3; rm {out}/{how}.wav')
y = np.concatenate([np.concatenate([torchaudio.functional.resample(torch.from_numpy(sf.read(f'{m1}/{t}_00_M1.opus', dtype="float32")[0]), 48000 if sf.info(f'{m1}/{t}_00_M1.opus').samplerate == 48000 else 44100, 48000).numpy(), np.zeros(16000, np.float32)]) for t in ('HandNear', 'Fight', 'Chat', 'BoxJoy', 'Insult', 'Filth', 'Death') if os.path.exists(f'{m1}/{t}_00_M1.opus')])
sf.write(f'{out}/first.wav', y, 48000); os.system(f'ffmpeg -v error -y -i {out}/first.wav -ac 1 -b:a 48k {out}/first.mp3; rm {out}/first.wav')
