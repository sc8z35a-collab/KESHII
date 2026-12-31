# The cast: four voices that exist nowhere else, each described in words, found by listening to several of each and kept as what the model heard.
#   cast.py <out folder> try <voice> <seeds from> <to>       candidates: <voice>_<seed>.wav and .pt
import os, sys, torch, soundfile as sf
VOICES = dict(
    c='二十代前半の男性。やや鼻にかかった、軽くてはりのある、いたずらっぽい中音の声。',
    w='二十代の男性。細くて息が多く、かすれやすい、気の弱そうなやや低めの声。',
    t='三十代後半の男性。太くて低く、ざらついてしゃがれた、荒っぽい声。',
    p='三十代の男性。低めでやわらかく、落ち着いた、ひかえめで上品な声。')
TEXT = ('[calm, conversational]おれは、この工場で生まれた。[pause]毎日、同じ机の上で、同じ天井を見ている。[soft exhale]……'
        '[worried]となりのやつは、きのう、いなくなった。[tense, trembling]つぎは、おれの番かもしれない。[relieved, warm]でも、きみが来てくれて、うれしいよ。')
if __name__ == '__main__':
    from actor import *
    out, _, v, a, b = sys.argv[1:6]; m = actor(int(os.environ.get('THREADS', 2))); os.makedirs(out, exist_ok=True)
    f, last = m.codec.decode_latent, []
    m.codec.decode_latent = lambda z: (last.append(z.clone()), f(z))[1]
    for s in range(int(a), int(b)):
        r = m.synthesize(SamplingRequest(text=TEXT, voice_caption=VOICES[v], style_caption='気持ちをこめて、表情ゆたかに自然に語る。', seed=s))
        x = r.audio.squeeze().float().numpy(); sf.write(f'{out}/{v}_{s}.wav', x, 48000); torch.save(last[-1][0, :len(x) // 1920].clone(), f'{out}/{v}_{s}.pt')
        print(v, s, round(len(x) / 48000, 1), flush=True)
