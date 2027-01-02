"""Turns a tape into ordinary sentences: only what happened, how the two stand to each other, what was said and what was done.
tell.py <tape> <from> <to>            one stretch of it
tell.py blind <out> <n> <name>=<tapes> ...   n stretches of each version and as many of a shuffled one, mixed, without saying which is which;
                                       the key goes to <out>.key and is only opened when every one has been judged"""
import collections, glob, json, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import watch
N = lambda i: '人間' if i == -1 else 'なにか' if i < 0 else 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'[(i - 1) % 26]
DEED = {
 'rest': '休む', 'look': 'あたりを見る', 'wander': '歩き回る', 'go': 'わけがあって、そこへ行く', 'greet': '{b}にあいさつしに行く', 'chat': '{b}と話す', 'rumour': '{b}にうわさを話す', 'insult': '{b}をののしる', 'mock': '{b}をからかう', 'shove': '{b}を突き飛ばしに行く',
 'fight': '{b}とけんかする', 'bully': '{b}をいじめる', 'skin': '{b}の服をはぎに行く', 'rob': '{b}から物を取りに行く', 'flee': '{b}から逃げる', 'hide': 'かくれる', 'help': '{b}を助けに行く', 'comfort': '{b}をなぐさめに行く', 'share': '{b}に食べ物を分ける',
 'eat': '食べる', 'seek': '食べ物をさがす', 'hoard': '物をためこむ', 'toll': '{b}から通行料を取る', 'claim': '場所を自分のものにする', 'hold': '場所を守る', 'hire': '{b}をやとう', 'borrow': '{b}に借りる', 'escape': '逃げ道をさがす', 'plot': '{b}とたくらむ', 'rally': '仲間を集める',
 'lick': '自分の粉をなめる', 'groom': '身づくろいをする', 'scrub': 'あたりをそうじする', 'sleep': '眠る', 'play': '遊ぶ', 'hum': '鼻歌を歌う', 'sulk': 'すねる', 'glare': '{b}をにらむ', 'mourn': '死をいたむ', 'swat': 'ハエをはらう', 'eatfly': 'ハエを食べる',
 'pick': '武器を拾う', 'stab': '{b}を刺しに行く', 'threat': '{b}をおどす', 'wall': '壁のそばへ行く', 'beg': '{b}に命ごいする', 'strike': '{b}になぐりかかる', 'bolt': '走りだす', 'knock': 'ガラスをたたく', 'trap': '{b}を穴へ落とそうとする', 'nurse': '{b}の手当てをする', 'shield': '{b}をかばって前に立つ',
 'offer': '{b}を身代わりに差しだす', 'drag': '{b}を引きずって助ける', 'stroll': 'ぶらぶらする', 'explore': '探検する', 'patrol': '見回りをする', 'strut': 'いばって歩く', 'pant': '息を切らす', 'checkup': '自分の体を調べる', 'lickwound': '傷をなめる', 'dress': '傷に布をまく', 'sob': '泣く', 'tellon': '{b}のことを言いつける',
 'mediate': '{b}のけんかを止めに入る', 'command': '{b}に指図する', 'negotiate': '{b}と話をつける', 'retreat': '{b}から距離を取る', 'watch': '{b}の様子を見る', 'sorry': '{b}にあやまる', 'stake': 'なわばりのしるしをつける', 'stash': '物をかくす', 'burgle': '{b}の部屋に盗みに入る', 'striprob': '{b}の服をうばう', 'loot': '死体から物を取る',
 'gouge': '{b}の目をねらう', 'humiliate': '{b}をさらし者にする', 'free': '{b}を放してやる', 'appeal': '人間にうったえる', 'board': '固定台へ連れていく', 'hug': '{b}を抱きしめる', 'adventure': '{b}と冒険に行く', 'attend': '死にかけの{b}につきそう', 'check': '{b}が生きているか確かめる', 'haul': '死体を運ぶ', 'vow': '死んだ仲間にちかう',
 'console': '{b}によりそう', 'putty': '傷を粉でふさぐ', 'shoot': '{b}を撃つ', 'craft': '道具を作る', 'invent': '工夫をためす', 'asklead': '{b}に指示をあおぐ', 'teach': '{b}に教える', 'warn': '{b}に危険を知らせる', 'seekhand': '人間の手に近よる', 'bale': 'わらを集める', 'nest': 'わらで休む', 'feast': 'みかんを食べる', 'pee': '用を足す',
 'holdarm': '{b}の腕をおさえる', 'hauloff': '{b}を引きはなす', 'quarrel': '{b}と言いあらそう', 'grapple': '{b}とつかみあう', 'dig': '穴を掘る', 'slip': '抜けだす', 'web': 'クモの糸を集める', 'swindle': '{b}をだます', 'body': '死体のそばに行く', 'make': '物を作る', 'court': '裁きに集まる', 'return': '帰る', 'warm': '暖まる',
 'cherish': '大事なものをながめる', 'reclaim': 'なくした物を取りもどしに行く', 'keep': '大事なものを守る', 'defend': '{b}を守る', 'server': 'サーバーを使う', 'journey': '遠くへ出かける', 'council': '集まって話しあう', 'beghome': '人間に帰りたいとたのむ', 'fend': '敵に立ち向かう', 'raid': '人間におそいかかる', 'save': '{b}を救いだす'}
EVENT = {
 'S_PUNCHED': '{b}が{a}をなぐった', 'S_PUSHED': '{b}が{a}にぶつかった(押した)', 'S_HELPED': '{b}が{a}を助けた', 'S_COMFORTED': '{b}が{a}をなぐさめた', 'S_MOCKED': '{b}が{a}をばかにした', 'S_ROBBED': '{b}が{a}の物をうばった', 'S_STABBED': '{b}が{a}を刺した', 'S_SHOT': '{b}が{a}を撃った',
 'S_PAID': '{b}が{a}に粉をわたした', 'S_HUGGED': '{b}が{a}を抱きしめた', 'S_NURSED': '{b}が{a}の手当てをした', 'S_RESCUED': '{b}が{a}を助けだした', 'S_CALMED': '{b}が{a}をなだめた', 'S_HUMILIATED': '{b}が{a}をさらし者にした', 'S_DRESSED_WOUND': '{a}の傷に布がまかれた', 'S_CONSOLED': '{b}が{a}によりそった',
 'S_BETRAYED': '{b}が{a}を裏切った', 'S_ACCUSED': '{b}が{a}を責めた', 'S_BURGLED': '{a}は、{b}に部屋を荒らされたと気づいた', 'S_ORDERED': '{b}が{a}に指図した', 'S_TRESPASS': '{b}が{a}の場所に入ってきた', 'S_STROKE': '人間が{a}をなでた', 'S_WIPED': '人間が{a}をふいてきれいにした', 'S_POKE': '人間が{a}をつついた',
 'S_CUT': '{a}が切られた', 'S_TEAR': '{a}の体がさけた', 'S_IMPACT': '{a}が体を打った', 'S_FALL': '{a}が落ちた', 'S_TOPPLED': '{a}が倒れた', 'S_WARNED': '{b}が{a}に危険を知らせた', 'S_SEE_DEATH': '{a}は、だれかが死ぬのを見た', 'S_FRIEND_DEAD': '{a}の友だちが死んだ', 'S_FRIEND_DYING': '{a}の友だちが死にかけている',
 'S_GUN_DRAWN': '{b}が{a}に銃を向けた', 'S_WON_FIGHT': '{a}がけんかに勝った', 'S_HELD_FAST': '{b}が{a}の腕をおさえた', 'S_NAKED': '{a}は服がなくなった', 'S_FLY_PECK': 'ハエが{a}をつついた', 'S_HAND_NEAR': '人間の手が{a}に近づいた', 'S_FORGIVEN': '{b}が{a}をゆるした', 'S_THROWN': '人間が{a}を投げた', 'S_PLAYED': None}
FACES = {'happy': 'うれしそうな顔', 'warm': 'やさしい顔', 'mocking': 'ばかにした顔', 'angry': '怒った顔', 'afraid': 'こわがっている顔', 'sad': '悲しい顔', 'pain': '痛そうな顔', 'plain': 'ふつうの顔'}
HANDS = {'tender': 'やさしく手をそえる', 'mocking': '指をさして笑うようなしぐさをする', 'hostile': 'こぶしをにぎる', 'joyful': '手をあげてよろこぶ', 'grief': '手で涙をぬぐう', 'pained': '傷をおさえる', 'begging': '手を合わせてたのむ'}
TRAITS = dict(GREED='欲ばり', TEMPER='短気', COWARD='おくびょう', EMPATHY='思いやりがある', CRUEL='残酷', SOCIAL='人なつこい', PRIDE='プライドが高い', TEARFUL='泣き虫', LAZY='なまけ者', DOMINANT='しきりたがり', GRUDGE='根に持つ', CURIOUS='好奇心が強い', HUMOUR='ふざけ好き', POLITE='礼儀正しい', LOYAL='仲間思い', DECEIT='うそつき', JEALOUS='やきもちやき', CLEVER='かしこい', BRAVADO='強がり', PATIENT='がまん強い')

def tell(T, t0, t1, only=None):
    """Sentences for one stretch; only: just these and whom they deal with."""
    rows = [r for r in T.rows if t0 <= r[0] < t1 and (not only or r[2] in only or (r[1] == 'V' and r[3] in only))]
    cast = sorted({r[2] for r in rows} | {r[3] for r in rows if r[1] in 'VDS' and r[3] > 0})
    if only: cast = [c for c in cast if c in only]
    out = []
    for a in cast:
        v = T.traits.get(a)
        if v: out.append(f'{N(a)}は' + '、'.join(TRAITS[k] for _, k in sorted(((-v[watch.TRAIT.index(k)], k) for k in TRAITS))[:3]) + '。')
    for i, a in enumerate(cast):
        for b in cast[i + 1:]:
            x, y = T.bond(a, b, t0), T.bond(b, a, t0)
            l, d = x[0] + y[0], x[1] + y[1]
            fear = '、' + N(a) + 'は' + N(b) + 'をこわがっている' if x[2] > 0.4 else '、' + N(b) + 'は' + N(a) + 'をこわがっている' if y[2] > 0.4 else ''
            w = '家族' if x[3] else '親友' if d > 1.1 else '友だち' if d > 0.6 or l > 0.7 else 'きらいあっている' if l < -0.6 else '仲がよくない' if l < -0.25 else ''
            if w or fear: out.append(f'{N(a)}と{N(b)}は{w or "ただの知りあい"}{fear}。')
    out.append('')
    face, hand, deed, heard, last = {}, {}, {}, collections.defaultdict(lambda: -99), None
    for r in T.rows:            # how they look when it begins
        if r[0] >= t0: break
        if r[1] == 'F': face[r[2]] = watch.face(r[3])
        if r[1] == 'D' and r[4] != '-': deed[r[2]] = (r[4], r[3])
    for r in rows:
        t, k, a = r[:3]; x = None
        if k == 'V':
            s = EVENT.get(r[4])
            if s and r[5] > 0.2 and t - heard[a, r[3], r[4]] > 6 and not (r[3] == -1 and '{b}' in s) and r[3] != a: x = s.format(a=N(a), b=N(r[3])); heard[a, r[3], r[4]] = t
        elif k == 'K': x = f'{N(a)}が死んだ'
        elif k == 'D' and r[4] != '-' and deed.get(a) != (r[4], r[3]):
            x = f'{N(a)}は' + DEED.get(r[4], r[4]).format(b=N(r[3]) if r[3] > 0 else '相手'); deed[a] = (r[4], r[3])
        elif k == 'F':
            g = watch.face(r[3])
            if face.get(a) != g and g != 'plain' : x = f'{N(a)}は{FACES[g]}になった'
            face[a] = g
        elif k == 'G':
            g = watch.hand(r[3])
            if g != 'plain' and (hand.get(a, ('', -99))[0] != g or t - hand[a][1] > 8): x = f'{N(a)}は{HANDS[g]}'
            if g != 'plain': hand[a] = (g, t)
        elif k == 'S':
            w = watch.TEXT[r[5]]; o = r[4] if r[4] > 0 else r[3]
            x = f'{N(a)}' + (f'→{N(o)}' if o > 0 and o != a else '') + ('「' + w + '」' if watch.spoken(r[5]) else {'(Laugh)': ' (笑い声)', '(Sob)': ' (泣き声)', '(Scream)': ' (悲鳴)'}.get(w, ' (声)'))
        elif k == 'X' and r[3] > 0.8: x = f'{N(a)}は話すのを途中でやめた'
        if x: out.append(f'{t - t0:5.1f}秒 {x}'); last = x
    return out

def lively(T, r, sec):
    """A stretch with something in it: two who speak or do something to each other."""
    best = None
    for _ in range(40):
        t = r.uniform(5, max(6, T.end - sec - 1))
        c = collections.Counter()
        for q in T.rows:
            if not t <= q[0] < t + sec: continue
            if q[1] == 'S' and watch.spoken(q[5]): c[q[2]] += 2
            elif q[1] == 'D' and q[3] > 0: c[q[2]] += 1; c[q[3]] += 1
            elif q[1] == 'V' and q[3] > 0 and (q[4] in watch.ILL or q[4] in watch.KIND): c[q[2]] += 2; c[q[3]] += 2
        two = [a for a, _ in c.most_common(3)]
        n = sum(c[a] for a in two)
        if best is None or n > best[0]: best = (n, t, two)
        if n > 14: break
    return best[1], set(best[2])

if __name__ == '__main__':
    if sys.argv[1] != 'blind': print('\n'.join(tell(watch.Tape(sys.argv[1]), float(sys.argv[2]), float(sys.argv[3])))); sys.exit()
    out, n = sys.argv[2], int(sys.argv[3]); r = random.Random(int(os.environ.get('SEED', '5'))); all_ = []
    for a in sys.argv[4:]:
        name, files = a.split('='); files = sorted(glob.glob(files))
        for i in range(n):
            f = r.choice(files); T = watch.Tape(f); t, two = lively(T, r, 40); all_.append((name, f, t, tell(T, t, t + 40, two)))
            if i < (n + 1) // 2: f = r.choice(files); T = watch.scramble(watch.Tape(f), i); t, two = lively(T, r, 40); all_.append(('shuffled', f, t, tell(T, t, t + 40, two)))
    r.shuffle(all_)
    open(out, 'w').write('\n\n'.join(f'=== {i + 1}\n' + '\n'.join(x[3]) for i, x in enumerate(all_)) + '\n')
    json.dump([x[:3] for x in all_], open(out + '.key', 'w'))
    print(len(all_), 'stretches')
