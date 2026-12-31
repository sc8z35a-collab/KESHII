# What comes out of a mouth without words: screams, sobs, laughs, groans, in the four voices. python cries.py voices out [n takes]
# Of every sort there are many, short and long, so that nobody cries out twice in the same way. (kind of audio::Voice, manner, sounds, how it is written in)
import os, sys, time, zlib
CRY = dict(
    Scream=('耐えられない恐怖と激痛に、声を限りに絶叫する。声が割れ、裏返る。', 'terrified scream|agonized shriek|screaming in pain', 'ぎゃああああああっ!|うわああああああっ!!|ああああああああっ!|いぎゃああああっ!|うああああっ、ああああっ!|ひぎゃあああっ!|ぐあああああっ!|や、やああああああっ!|うぎゃああああああああっ!|ああっ、ああああああっ!'),
    Yelp=('不意をつかれて、思わず短い悲鳴を上げる。', 'startled yelp|sharp gasp|startled shriek', 'うわっ!|ひっ!|わあっ!|ひゃあっ!|おわっ!|うおっ!|ひいっ!|ぎゃっ!|あうっ!|わっ、わわっ!'),
    Whimper=('こわくて、体を丸めて、のどの奥でかすかに鳴くように震える。', 'whimpering, trembling|frightened whimper|shaky whimper', 'ひっ……ひぃ……|うぅ……うぅぅ……|ひぃぃ……|う、うう……ひっ……|ん、んぅ……ひぅ……|あ、ああ……うぅ……|ひっ、ひっ……|ううっ……ひぐっ……'),
    Sob=('涙が止まらず、しゃくり上げて、声を上げて泣く。', 'sobbing|crying hard|choked sobbing', 'うっ……うえぇ……ひっく……|うわああん……ああん……|ひっく……ひっく……うぅ……|うっ、ううっ……うああ……|えぐっ……うっ……うえええ……|うう……ひっ、ひっ、うあああ……|ああ……ああああ……ひっく……|ぐすっ……うぅ……ぐすっ……'),
    Plead=('命ごいをするように、泣きそうな声ですがりつく。', 'desperate, tearful whine|pleading whimper', 'うああ……やぁ……|ああっ、ああっ……|うぅ……ねぇ……|ああ……ああっ……ううっ……'),
    Angry=('怒りで歯をむき、うなり、どなる。', 'furious growl|enraged roar|angry snarl', 'うがああっ!|ぐるるる……!|このっ……!|うおおおおっ!|ああんっ!?|ぐぬぬぬ……!|うらああっ!|ちいっ!'),
    Taunt=('相手をばかにして、鼻で笑う。', 'mocking laugh|scoffing', 'へっ。|ふふん。|へへーん。|ひひひっ。|はっ!|べえーっ。'),
    Laugh=('おかしくてたまらず、腹の底から笑う。', 'laughing out loud|bursting into laughter|giggling', 'あははははっ!|うははははっ!|ひひひっ、あはははっ!|ふふっ、ふふふっ。|くくくっ……あはははっ!|はははははっ、はあ、はあ……|ぶはっ、ははははっ!|えへへへっ。|あっはっはっは!'),
    Happy=('うれしくて、声がはずむ。', 'delighted, giggling|happy gasp|cheering', 'わあい!|わあっ!|やったあ!|えへへっ。|おおーっ!|うふふっ。|いえーい!|ひゃっほう!'),
    Sigh=('深く、長い、ため息をつく。', 'long weary sigh|heavy sigh|relieved sigh', 'はああ……|ふううう……|はあ……あ……|ふう……|んはあ……|はああああ……'),
    Effort=('重い物を押し、力をふりしぼる。', 'straining grunt|effortful grunt|grunting', 'んぎぎぎ……!|ふんっ!|よいしょっ!|うううんっ!|ぬおおおっ!|せえのっ!|くうううっ!|ふんぬううっ!|えいっ!'),
    Gasp=('息をのみ、荒い息をつく。', 'sharp gasp|panting, breathless|gasping for air', 'はっ……!|はあっ、はあっ、はあっ……|ひゅっ……!|はっ、はっ、はっ……|ぜえ……ぜえ……|はあ……はあ……はあっ……|っはあ!|ふーっ、ふーっ……'),
    Hum=('気分よく、鼻歌を歌う。', 'humming a tune|humming happily', 'ふんふんふーん、ふふーん。|ふーんふふーん、ふんふん。|んんー、んーんー、んんー。|ららら、らーら、ららー。|ふふふんふーん、ふーんふーん。'),
    Disgust=('ひどい臭いに、顔をそむけて、えずく。', 'disgusted groan|gagging|retching', 'うえっ……|おええっ……|うげえっ……|うっ、くっさ……|げえっ……|うぷっ……'),
    Shy=('照れて、もじもじする。', 'shy, flustered|embarrassed giggle', 'え、えへへ……|あ、あぅ……|んもう……|ふ、ふふ……|う、うん……'),
    Moan=('痛みをこらえて、うめく。', 'pained groan|agonized moan|weak groan', 'うう……ぐっ……|いっ……つぅ……|ぐううう……|あ……がっ……|うぐっ……うう……|つっ……はあっ……ぐう……|ああ……うう……あああ……|ん……ぐああ……'),
    Death=('死に際。のどがつまり、息がもれ、声が消えていく。', 'dying gasp|fading, choking|last breath', 'あ……ああ……は……|ぐ、ごふっ……あ……|かはっ……あ……あぁ……|う……ぁ……|が……はっ……ひゅう……|あ……ぁ……'),
    Chew=('夢中で食べる。', 'chewing, munching|eating noisily', 'もぐもぐ、もぐ……んん。|むしゃむしゃ……んぐっ。|はむっ、もぐもぐ……|んむ、んむ……ごくん。'),
    Mutter=('ひとりで、ぶつぶつ言う。', 'muttering|grumbling quietly', 'んん……むにゃ……|うーん……|ぶつぶつ……|んー……ふむ……|むう……'),
    Beg=('泣きながら、助けてもらおうとする。', 'sobbing, begging|tearful wail', 'うわああっ、あああっ……!|ひいっ、ひいいっ……!|ああっ、あああっ、うううっ……!|うううっ、うああっ……'),
    Boast=('得意げに、胸を張って笑う。', 'smug chuckle|boastful laugh', 'ふっふっふ。|へっへーん!|はっはっは!|どうだあ!|えっへん!'),
)
if __name__ == '__main__':
    from actor import *; from record import write, trim, feel
    refs, out = sys.argv[1:3]; n = int(sys.argv[3]) if len(sys.argv) > 3 else 2; os.makedirs(out, exist_ok=True)
    a = actor(int(os.environ.get('THREADS', 4))); J = []
    for k, (whole, ways, sounds) in CRY.items():
        for i, x in enumerate(sounds.split('|')):
            for v in 'cwtp':
                for t in range(n): J.append((k, v, i, t, whole, f"[{ways.split('|')[(i + t) % len(ways.split('|'))]}]{x}"))
    J = [j for j in J if not os.path.exists(f'{out}/{j[0]}_{j[1]}{j[2]}{j[3]}.ogg')]; J.sort(key=lambda j: len(j[5])); print(len(J), flush=True); t0 = time.time()
    with open(f'{out}/cries.txt', 'a') as log:
        for b in range(0, len(J), 16):
            B_ = J[b:b + 16]
            R = a.synthesize_batch([SamplingRequest(text=x, ref_latent=f'{refs}/{v}.pt', style_caption=whole, seed=zlib.crc32(f'{k}{v}{i}{t}'.encode()) & 0x7fffffff) for k, v, i, t, whole, x in B_])
            for (k, v, i, t, whole, x), r in zip(B_, R):
                y = trim(r.audio.squeeze().float().numpy()); f = feel(y); write(f'{out}/{k}_{v}{i}{t}', y, 'scream' if k in ('Scream', 'Angry', 'Beg') else 'talk')
                log.write('\t'.join([f'{k}_{v}{i}{t}', *(f'{q:.2f}' for q in (len(y) / 48000, *f)), x]) + '\n')
            log.flush(); print(b + 16, len(J), int(time.time() - t0), flush=True)
