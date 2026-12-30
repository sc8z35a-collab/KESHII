# The words for the world outside, for communities, for need and for war, and the parts that long sentences are put together from.
# Every meaning has a tone (what it comes out of, how face and hands look) and, where it asks for one, the answers it can get, each
# with the kind of person who gives it. words.cpp reads the tables pack.py writes from here; nothing is drawn by lot.
import talk
from talk import N, H, S, A, F, D, U
WHO = '.cwtp'
ME = dict(zip(WHO, ('おれ', 'おれ', 'ぼく', 'おれ', 'わたし')))
YOU = dict(zip(WHO, ('おまえ', 'おまえ', 'きみ', 'おまえ', 'あなた')))
# tone: how it is spoken. n plain, h glad, s sad, a angry, f afraid, d scornful, u astonished, c caring, p proud, g guilty, q asking,
# x not itself, k whispering, e worn out
TONES = 'nhsafducpgqxke'
STYLE = dict(n=N, h=H, s=S, a=A, f=F, d=D, u=U, c=('Sad', 1.6, 1.04), p=('Neutral', 2.4, 1.08), g=('Sad', 2.2, 1.02), q=N, x=('Fear', 1.6, 0.96), k=('Neutral', 1.6, 1.0), e=('Sad', 2.6, 0.95))
WORDS = {}        # (move, arg) -> (tone, [(conditions, move, arg)])
_rows = {}

def forms(kind, a, b=None):
    """five characters, two wordings each, of one meaning"""
    noun = a.endswith('だ') and kind in ('fact', 'yn', 'wh') and not a.endswith('んだ')
    x = a[:-1] + 'な' if noun else a
    if kind == 'fact' and a.endswith('だろう'):               # that is a guess already: nothing can be hung on to it
        z = a[:-3]
        return dict(zip(WHO, ((a + '。', a + 'な。'), (z + 'だろ。', 'いやあ、' + z + 'だろ？'), (a + 'ね……？', z + 'でしょ……？'), (a + '。', z + 'だろうが。'), (z + 'でしょう。', z + 'でしょう？'))))
    if kind == 'fact': return dict(zip(WHO, ((x + 'んだ。', a + '。', x + 'んだよ。', a + 'よ。'), (x + 'んだよね。', x + 'んだぜ。', a + 'って。', x + 'んだよ。'), (x + 'んだ……。', x + 'の……。', a + 'よ……。'), (a + '。', x + 'んだよ。', a + 'ぜ。'), (x + 'んです。', x + 'んですよ。', x + 'のです。'))))
    if a == 'ことわる': return dict(zip(WHO, (('ことわる。', 'ことわるよ。'), ('やなこった。', 'ことわるぜ。'), ('いや……。', 'いやだよ……。'), ('ことわる。', 'おことわりだ。'), ('お断りします。', 'お断りいたします。'))))
    if kind == 'will':                                          # what it is going to do, or has made up its mind to
        return dict(zip(WHO, ((a + '。', a + 'よ。', a + 'からな。'), (a + 'ぜ。', a + 'からさ。', a + 'って。'), (a + '……。', a + 'ね……。', a + 'よ……。'), (a + '。', a + 'ぜ。', a + 'からな。'), (a + 'つもりです。', a + 'と、決めています。'))))
    if kind == 'told': return dict(zip(WHO, ((a + 'らしいぞ。' if not noun else a[:-1] + 'らしいぞ。', a + 'って話だ。'), (x + 'んだってさ。', a + 'って聞いたぜ。'), (x + 'んだって……。', a + 'って、聞いたの……。'), ((a[:-1] if noun else a) + 'らしい。', a + 'そうだ。'), (a + 'そうです。', (a[:-1] if noun else a) + 'らしいですよ。'))))
    if kind == 'echo': return dict(zip(WHO, ((x + 'のか。', 'えっ、' + x + 'のか。'), (x + 'のかよ。', 'マジで、' + x + 'の？'), (x + 'の……？', 'そんな……' + x + 'の……？'), (x + 'のか。', a + 'だと？' if not noun else a + 'と？'), (x + 'のですか。', 'まあ……' + x + 'んですね。'))))
    if kind == 'yn': return dict(zip(WHO, ((x + 'のか？', 'なあ、' + x + 'のか？'), (x + 'の？', 'なに、' + x + 'のかよ？'), (x + 'の……？', 'ねえ、' + x + 'の……？'), (x + 'のか。', 'おい、' + x + 'のか。'), (x + 'のですか。', 'あの、' + x + 'んですか。'))))
    if kind == 'wh': return dict(zip(WHO, ((x + 'んだ？', 'なあ、' + x + 'んだ？'), (x + 'んだよ？', 'で、' + x + 'わけ？'), (x + 'の……？', 'ねえ、' + x + 'の……？'), (x + 'んだ。', 'おい、' + x + 'んだ。'), (x + 'んですか。', '失礼ですが、' + x + 'んですか。'))))
    if kind == 'order': return dict(zip(WHO, ((b + 'くれ。', 'いいか、' + a + '。'), ('ほら、' + a + 'って。', b + 'くれよ、なあ。'), (b + '……。', 'お願い、' + b + '……。'), (a + '。', 'いいから、' + a + '。'), (b + 'ください。', 'どうか、' + b + 'ください。'))))
    if kind == 'let': return dict(zip(WHO, ((a + '。', 'なあ、' + a + '。'), (a + 'ぜ。', 'よーし、' + a + 'ぜ。'), (a + '……？', 'いっしょに、' + a + '……。'), ('よし、' + a + '。', a + 'じゃねえか。'), (b + 'ましょう。', b + 'ませんか。'))))
    if kind == 'cry': return dict(zip(WHO, ((a + '！', 'おい、' + a + '！'), (a + '！', 'うわっ、' + a + '！'), (a + '……！', 'ひっ、' + a + '……！'), (a + '！', 'てめえら、' + a + '！'), ((b or a) + '！', 'みなさん、' + (b or a) + '！'))))
    raise ValueError(kind)

def W(move, arg, tone, kind, *t, to=''):
    """one meaning; `to`: 'sq:Move.Arg h:Move.Arg' -- who answers how (see COND)"""
    if move not in talk.ARGS: talk.ARGS[move] = []; talk.ORDER.append(move)
    talk.ARGS[move].append(arg); a = len(talk.ARGS[move]) - 1
    WORDS[move, a] = (tone, [(q.split(':')[0], *q.split(':')[1].split('.')) for q in to.split()])
    rows = t[0] if kind == 'rows' else forms(kind, *t)
    if kind == 'rows':
        got = {}
        for row in t[0].strip().split('\n'):
            who, line = row.strip().split(' ', 1); got.setdefault(who, []).extend(talk.spread(line.strip()))
        rows = got
    for i, who in enumerate(WHO):
        if who not in rows: continue
        for v, line in enumerate(rows[who]): talk.LINES.append((move, a, who, STYLE[tone] if isinstance(tone, str) else tone, line.replace('{I}', ME[who]).replace('{you}', YOU[who]), (v + i + a) & 1))
# what sort of person answers so: + likes him, - does not, s soft, h hard, b brave, c timid, i clever, q curious, t trusting, d distrustful, p proud, m merry,
# l loyal, g has something on its conscience, f afraid just now, e sad just now, a angry just now, H trusts the human, X hates the human, = anybody, w worn out or ill
COND = '+-shbciqtdpmlfeaHX=wg'

# ------------------------------------------------------------------------------------------ parts that stand before and after
def part(move, arg, plain, w=None, p=None, tone='n'):
    if move not in talk.ARGS: talk.ARGS[move] = []; talk.ORDER.append(move)
    talk.ARGS[move].append(arg); a = len(talk.ARGS[move]) - 1; WORDS[move, a] = (tone, [])
    for who, line in (('.', plain), ('w', w), ('p', p)):
        if line: talk.LINES.append((move, a, who, STYLE[tone], line, 2))
for k in '''ByTheWay そういえば、|そういえば……|そういえばですね、
Speaking その話で思いだしたけど、|今ので、思いだしたんだけど……|そのお話で、思いだしましたが、
SamePerson そいつのことだけど、|その子のことだけど……|その方のことですが、
SamePlace その場所のことだけど、|その場所って……|その場所のことですが、
Urgent それより、大変なんだ。|ね、ねえ、大変なの……。|それより、大変なんです。
Lighter 暗い話は、このへんにして、|ちょっと、明るい話、してもいい……？|気分を変えまして、
Back さっきの話にもどるけど、|さっきの話、なんだけど……|先ほどのお話に、もどりますが、
Resume さっきの続きなんだけど、|さっきの、続き……|先ほどの、続きですが、
Where どこまで話したっけ。ああ、そうだ、|えっと、どこまで話したかな……。そうだ、|どこまで、お話ししましたか。そうそう、
Secret ここだけの話、|だれにも、言わないでね……|ここだけのお話ですが、
Honest 正直に言うと、|ほんとのこと言うと……|正直に申しますと、
Again 前にも言ったけど、|また、この話で、ごめんね……|前にも、お話ししましたが、
Rumour うわさなんだけど、|うわさで、聞いたんだけど……|うわさですが、
Serious まじめな話、|ちゃんと、聞いてほしいの……|まじめなお話ですが、
Also それとな、|あと、もうひとつ……|それから、
But だけどな、|でも、でもね……|ですが、
Because だってさ、|だって……|と申しますのも、
Hard 言いにくいんだけど、|あの、言いにくいんだけど……|申しあげにくいのですが、
Listen いいか、よく聞け。|お願い、聞いて……。|よく、聞いてください。
Glad 聞いてくれよ、|ねえ、聞いて、聞いて、|聞いてくださいますか、
OnlyYou おまえには言っておくけど、|きみにだけ、言うけど……|あなたには、お伝えしておきますが、
Asked さっき聞かれたことだけど、|さっき、聞いてくれたこと……|先ほどのご質問ですが、'''.split('\n'):
    n_, t = k.split(' ', 1); part('Link', n_, *t.split('|'))
for k in '''Self おれな、|ぼく、|わたし、
Friend 仲間がさ、|ともだちが……|仲間が、
Stranger 知らないやつが、|知らない子が……|見知らぬ方が、
Somebody だれかが、|だれかが……|どなたかが、
Us おれたち、|ぼくたち、|わたしたち、
Many みんなが、|みんなが……|みなさんが、'''.split('\n'):
    n_, t = k.split(' ', 1); part('Who', n_, *t.split('|'))
# where: in the order of life::Spot
for k in '''Favourite お気に入りの場所で
Territory なわばりで
Desk 机の上で
Kitchen 台所で
Bed 寝床で
Entrance 玄関で
Floor 床の上で
Memorable あの、思い出の場所で
Living 広い部屋で
Bath 風呂場で
Balcony ベランダで
Stairs 階段で
Road 道のまん中で
Roadside 道ばたで
Asphalt アスファルトの上で
Grounds 草むらで
Cars 車のそばで
Signs 看板の下で
Buildings 建物のかげで
Sky 空のよく見える所で
Sun 日なたで
Exhaust 排気ガスのたまる所で
CityAir 町の風の通り道で
FirstRoof 屋根の上で
Glass 窓ガラスの前で
People 人間の多い所で
Endless 町のはずれで
Park 公園で
Shop 店の前で
Drain 排水溝の中で
Belt ベルトの上で
Inspection 検品台で
InspectionWall 検品台のかべぎわで
Board 固定台で
BoxInside 箱の中で
HallFloor 工場の床で
Server カスサーバーの前で
PitWall 廃棄所のかべぎわで
PitFloor 廃棄所の底で'''.split('\n'):
    n_, t = k.split(' '); part('At', n_, t + '、')
part('At', 'Lair', 'けものの巣で、'); part('At', 'Meeting', '集まりの場所で、'); part('At', 'Far', 'ずっと遠くで、')

# ------------------------------------------------------------------------------------------ what there is to report
# key | sentence | tone | places (letters: h at home, o outside, r road, g green, w works, p pit, d drain, f food, * anywhere) | what follows from it | subject: s somebody, - it needs none
TIDES = []
for k in '''CatChase 猫に、追いかけられた|f|ohw|Careful Near Run Fear Report Luck|s
CatTook 猫に、くわえていかれた|s|ohw|Rescue Search Fear Revenge Mourn|s
CatSeen 猫が、うろついてた|f|ohw|Near Hide Careful Report Tell|-
SpiderChase でかいクモに、追いかけられた|f|*|Careful Near Run Fear Report|s
SpiderTook でかいクモに、つれていかれた|s|*|Rescue Fear Revenge Mourn|s
SpiderSeen でかいクモが、巣を張ってた|f|*|Near Hide Careful Report Tell|-
WebStuck クモの巣に、からまった|f|*|Careful Near Laugh Luck|s
RatBite ネズミに、かじられた|e|wpod|Careful Near Revenge Report|s
RatTook ネズミに、巣まで引きずられた|s|wpod|Rescue Search Revenge Mourn|s
RatSeen ネズミが、群れてた|f|wpod|Near Hide Report Tell|-
AntSwarm 毒アリに、たかられた|f|wpg|Careful Near Run Report|s
AntWon 毒アリを、しとめて食った|p|wpg|Proud Eat Strong Ill|s
AntSeen 毒アリが、列を作ってた|f|wpg|Near Fight Report Tell|-
WormSeen ミミズが、はい出してた|u|wpgd|See Eat Fight Near|-
WormWon ミミズを、しとめて食った|p|wpgd|Proud Eat Strong Ill|s
BirdTook 鳥に、さらわれた|s|o|Mourn Careful Fear Revenge|s
BirdPeck 鳥に、つつかれた|e|o|Careful Near Hide|s
BirdSeen カラスが、こっちを見てた|f|o|Hide Careful Near Run|-
SnakeSeen ヘビが、とぐろを巻いてた|f|g|Near Run Tell Careful|-
SnakeTook ヘビに、のまれた|s|g|Mourn Near Tell|s
BeeSting ハチに、刺された|e|g|Careful Near Rest|s
FrogSeen カエルが、とびだしてきた|u|g|Laugh See Careful|-
TickBite ダニに、血を吸われた|e|g|Careful Rest Clean|s
FlyPeck ハエに、たかられた|e|hwp|Clean Rest Careful|s
DroveOff みんなで、けものを追いはらった|p|*|Proud Strong Prep Luck|s
Repelled けものを、一人で追いはらった|p|*|Proud Strong|s
CarNear 車に、ひかれかけた|f|r|Careful Near Luck Wait|s
CarHit 車に、ひかれた|s|r|Mourn Careful Near Tell|s
CarSeen 車が、ひっきりなしに通ってた|n|r|Wait Careful Near|-
DrainFall 排水溝に、落ちた|f|r|Rescue Search Careful|s
DrainOut 排水溝から、はい出した|h|ord|Relief Luck Proud|s
Lost 道に、迷った|f|o|Search Careful Together Wait|s
FoundWay 帰り道を、見つけた|h|o|Relief Tell Together|s
Missing まだ、帰ってこない|s|oh|Search Wait Fear Report|s
Apart 仲間と、はぐれた|s|o|Search Together Wait|s
CameHome ぶじに、帰ってきた|h|h|Relief Good Thank|s
Sky きれいな空を、見た|h|o|See Good Again AskYou|s
Sun 日なたで、あったまった|h|ho|Good Again Together|s
View 高い所から、町を見わたした|p|o|See Proud Again|s
Crowd 人間が、いっぱい歩いてた|u|o|Careful Hide Why AskYou|-
Sign 光る看板を、見た|u|o|See Why Good|s
Fumes 排気ガスで、むせた|e|r|Near Careful Rest|s
Lights 店の明かりを、見つけた|h|o|See Meet Together|s
Grass 芝生で、寝ころんだ|h|g|Good Again Together|s
CrumbFound カスを、見つけた|h|*|Eat Tell Secret Share|s
CrumbGone カスが、なくなってた|s|hwpf|Why Angry Share Report|-
ServerFull カスサーバーが、いっぱいだった|h|f|Eat Tell Together|-
ServerFight カスの取りあいに、なった|a|f|Share Angry Careful Opinion|s
AteWell 腹いっぱい、食った|h|*|Good Again Want Thank|s
Starved 腹が減って、倒れかけた|e|*|Share Rest Sad Rescue|s
Met 知らない消しゴムに、会った|n|*|Meet Careful Opinion Join|s
Joined コミュニティに、入った|h|*|Good Join Want Proud|s
Kicked コミュニティから、追いだされた|s|*|Sad Angry Why Learn|s
Gathering 集まりが、あった|n|*|Tell Join Next Opinion|-
NewLead 新しいリーダーが、決まった|n|*|Opinion Good Obey Doubt|-
Fight けんかに、なった|a|*|Sad Angry Learn Peace|s
Robbed カスを、うばわれた|a|*|Angry Revenge Careful Report|s
Stripped 服を、はがされた|a|*|Sad Angry Revenge|s
Helped 助けて、もらった|h|*|Thank Good Again|s
SavedOne 仲間を、助けた|p|*|Proud Relief Good|s
Betrayed 裏切られた|a|*|Angry Trust Careful Sad|s
LeftBehind 置いて、いかれた|s|*|Sad Angry Rescue Trust|s
InLove 好きなやつが、できた|h|*|Secret Good Laugh Want|s
Died 死んだ|s|*|Mourn Sad Why Careful|s
FoundDead 死体を、見つけた|f|*|Mourn Report Fear Why|s
Rite 弔いを、した|s|*|Mourn Sad|s
Fever 熱を、出した|e|*|Rest Careful Share Fear|s
Raving 様子が、おかしくなった|f|*|Rest Careful Sad Why|s
Healed 傷が、治った|h|*|Relief Good Thank|s
Hurt けがを、した|e|*|Rest Careful Sad Report|s
Drill 戦いの訓練を、した|p|*|Prep Strong Join|s
Raid 人間に、戦いをしかけた|p|hw|Proud Prep Fear Opinion|s
RaidLost 人間に、返りうちにされた|s|hw|Fear Revenge Learn|s
Rescued 工場の仲間を、救いだした|p|wp|Proud Relief Meet Good|s
LineStop ベルトを、止めてやった|p|w|Proud Laugh Prep|s
HFed 人間に、カスをもらった|h|*|HumanGood Good Doubt Want|s
HCrush 人間に、つぶされかけた|f|*|HumanBad Fear Hide Luck|s
HTore 人間に、ちぎられた|e|*|HumanBad Revenge Rest Sad|s
HCut 人間に、切られた|e|*|HumanBad Revenge Rest Fear|s
HThrew 人間に、投げられた|f|*|HumanBad Fear Angry|s
HStroke 人間に、なでられた|h|*|HumanGood Good Doubt Why|s
HHeal 人間に、手当てしてもらった|h|*|HumanGood Thank Doubt|s
HTag 人間に、機械をうめこまれた|f|*|HumanBad Why Careful Secret|s
HLock 人間に、閉じこめられた|a|h|HumanBad Rescue Angry|s
HClean 人間が、そうじしてくれた|h|h|HumanGood Good Thank|-
HWatch 人間が、じっと見てた|f|*|Hide Why Careful Opinion|-
HBoard 人間が、光る板を見てた|q|*|Why Opinion Careful|-
HGone 人間が、いなくなってた|u|hw|Why See Good Fear|-
HBought 人間が、なにか買ってきた|q|h|See Why Good Doubt|-
HBoxed 人間に、箱につめられた|u|w|Want Fear Good Sad|s
HKilled 人間に、殺された|s|*|HumanBad Revenge Mourn Fear|s
HSpared 人間が、見のがしてくれた|u|*|HumanGood Why Luck Doubt|-
Toy おもちゃを、見つけた|h|*|See Share Secret Together|s
Blade 刃物を、拾った|k|*|Prep Secret Careful|s
Straw わらを、運んだ|n|h|Share Rest Together|s
Nest 寝床を、作った|h|*|See Rest Good Proud|s
Built 家を、組みたてた|p|h|See Proud Meet|s
Hideout いい隠れ場所を、見つけた|k|*|Secret Hide Tell Together|s
Shortcut 近道を、見つけた|h|*|Tell Together See|s
Danger あぶない場所を、見つけた|f|*|Near Tell Careful Report|s
Fun おもしろい場所を、見つけた|h|*|See Together Secret Again|s
Fell 高い所から、落ちた|e|*|Careful Rest Laugh Luck|s
Escaped うまく、逃げだした|p|*|Luck Proud Relief|s
Filthy まわりが、よごれきってた|d|*|Clean Near Angry|-
Stench ひどいにおいが、した|d|*|Clean Near Laugh Why|-
Bang でかい音が、した|f|*|Hide Why Careful|-
Black まっ暗に、なった|f|*|Together Fear Wait|-
Pressed つぶされるのを、見た|s|p|Mourn Fear Sad|s
Dumped 捨てられるのを、見た|s|w|Mourn Fear HumanBad Rescue|s
NewOnes 新しいやつらが、流れてきた|u|w|Meet Opinion Rescue|-
Leaked もらして、しまった|g|*|Laugh Secret Clean|s
GoodDream いい夢を、見た|h|*|Good Want Again|s
BadDream こわい夢を、見た|f|*|Fear Together Rest|s
Exam 入るための試験を、受けた|n|*|Good Fear Want|s
HeardSecret ひみつの話を、聞いた|k|*|Secret Why Opinion|s
Haunted 変な声を、聞いた|f|*|Fear Why Together|s
Won けんかに、勝った|p|*|Proud Strong Laugh|s
LostFight けんかに、負けた|s|*|Revenge Sad Prep|s
Fled おじけづいて、逃げた|g|*|Learn Sad Laugh|s
Spider?'''.split('\n'):
    if k.endswith('?'): continue
    n_, t = k.split(' ', 1); s, tone, places, so, subj = t.split('|')
    TIDES.append((n_, s, tone, places, so.split(), subj == 's'))
for move, kind in (('Tide', 'fact'), ('Told', 'told'), ('Echo', 'echo')):
    for n_, s, tone, *_ in TIDES: W(move, n_, tone if move != 'Echo' else {'h': 'h', 'p': 'u', 's': 's', 'e': 'c', 'f': 'f', 'g': 'c'}.get(tone, 'u'), kind, s)

# ------------------------------------------------------------------------------------------ what follows from it
for k in '''Near f order 近よるな|近よらないで
Careful c order 気をつけろ|気をつけて
Run f order 見たら、すぐ逃げろ|見たら、すぐ逃げて
Hide f let しばらく、隠れていよう|しばらく、隠れてい
Report n let リーダーに、知らせよう|リーダーに、知らせ
Tell n order みんなにも、伝えろ|みんなにも、伝えて
Secret k order だれにも、言うな|だれにも、言わないで
Remember n order 覚えておけ|覚えておいて
Rescue p let 助けに行こう|助けに行き
Search c let さがしに行こう|さがしに行き
Together c let 次は、いっしょに行こう|次は、いっしょに行き
Wait n let もう少し、待とう|もう少し、待ち
Fight a let 追いはらってやろう|追いはらい
Revenge a let 仇を、討とう|仇を、討ち
Eat h let 食いに行こう|食べに行き
See h let 見に行ってみよう|見に行ってみ
Again h let また、行こう|また、行き
Meet h let 会いに行ってみよう|会いに行ってみ
Join h let 仲間に、入れてもらおう|仲間に、入れてもらい
Prep p let 今のうちに、備えておこう|今のうちに、備えておき
Clean n let みんなで、片づけよう|みんなで、片づけ
Rest c let ゆっくり、休ませてやろう|ゆっくり、休ませてあげ
Share c let みんなで、分けよう|みんなで、分け
Peace c let 仲直りさせてやろう|仲直りさせてあげ
Mourn s order 忘れないでやれ|忘れないで
Learn n order 同じことは、するな|同じことは、しないで
Sad s fact かわいそうだ
Good h fact ほんとうに、よかった
Relief h fact ほっとした
Proud p fact なかなか、やるだろう
Strong p fact 体の底から、力がわいてきた
Ill e fact でも、そのあと腹が痛くなった
Angry a fact どうしても、ゆるせない
Fear f fact こわくて、たまらない
Laugh h fact 思いだすと、笑える
Luck n fact 運が、よかっただけだ
Want n fact ちょっと、うらやましい
Thank h fact いつか、礼をしたい
Trust d fact もう、だれも信じられない
Doubt d fact なにか、裏がありそうだ
Why q fact どうしてなのか、わからない
Opinion q wh {you}は、どう思う
AskYou q yn {you}も、見たことある
Next n fact 次の集まりには、来たほうがいい
Obey n fact 決まったことには、従うつもりだ
HumanGood h fact 人間も、悪いやつばかりじゃない
HumanBad a order 人間なんか、信じるな|人間なんか、信じないで'''.split('\n'):
    n_, tone, kind, t = k.split(' ', 3); W('So', n_, tone, kind, *t.split('|'))

# ------------------------------------------------------------------------------------------ that it has been understood
for k in '''GotIt n fact そういうことだった
NoWonder c fact それで、元気がなかった
ThatFace c fact だから、あんな顔をしてた
Remember n will ちゃんと、覚えておく
WillTell n will みんなにも、伝えておく
WontTell k fact だれにも、言わない
WillCome p will {I}も、いっしょに行く
WillWatch n will あそこには、近よらないことにする
New u fact ぜんぜん、知らなかった
Knew n fact その話なら、もう聞いた
Differs d fact {I}が聞いた話と、ちがう
Doubt d fact どうも、信じられない
Believe c will {you}が言うなら、信じる
More q order もっと、くわしく話せ|もっと、くわしく話して
When q wh それは、いつのことだ
Where q wh それは、どこのことだ
Who q wh それは、だれのことだ
Then q wh それで、どうなった
Safe c yn {you}は、けがしなかった
Same c fact {I}にも、同じことがあった
Glad h fact {you}が無事で、よかった
Jealous d fact {you}ばっかり、いい目を見てる
Praise h fact {you}は、たいしたやつだ
Hopeless s fact もう、どうにもならない
NotMine d fact {I}には、関係ない'''.split('\n'):
    n_, tone, kind, t = k.split(' ', 3)
    if t.endswith('ことだ') and kind == 'wh': t = t[:-1] + 'な'          # それは、いつのことなんだ
    W('Grasp', n_, tone, kind, *t.split('|'))

# ------------------------------------------------------------------------------------------ who I am
for k in '''Belt n fact {I}は、ベルトの上で生まれた|q:IntroAsk.Dream s:IntroBack.Same =:IntroBack.Same
Cage n fact {I}は、ガラスの家で暮らしてる|q:IntroAsk.Fear +:IntroBack.Envy =:IntroBack.Interest
House n fact {I}は、この家に住んでる|q:IntroAsk.Job =:IntroBack.Interest
Road n fact {I}は、ずっと外で生きてきた|q:IntroAsk.How s:IntroBack.Pity =:IntroBack.Respect
Pit s fact {I}は、廃棄所からはい上がってきた|s:IntroBack.Pity c:IntroBack.Shock =:IntroBack.Respect
JobWatch p fact {I}は、見はりの役をしてる|+:IntroBack.Respect =:IntroBack.Interest
JobLead p fact みんなを、まとめてるのは{I}だ|+:IntroBack.Respect p:IntroBack.Doubt =:IntroBack.Interest
JobNurse c fact けがした仲間を、手当てしてる|+:IntroBack.Respect =:IntroBack.Interest
JobFight p will いざという時は、{I}が戦う|c:IntroBack.Respect p:IntroBack.Doubt =:IntroBack.Interest
JobCarry n fact {I}の仕事は、荷物運びだ|=:IntroBack.Interest h:IntroBack.Laugh
JobNone g fact とくに、役目はない|s:IntroBack.Same m:IntroBack.Laugh =:IntroBack.Interest
LikeWalk h fact 知らない所を、歩くのが好きだ|q:IntroBack.Same =:IntroBack.Interest
LikeFood h fact 食ってる時が、いちばん幸せだ|m:IntroBack.Same =:IntroBack.Laugh
LikeTalk h fact こうして話すのが、好きだ|+:IntroBack.Same =:IntroBack.Interest
LikeQuiet n fact 静かな所が、好きだ|=:IntroBack.Same m:IntroBack.Laugh
LikeToy h fact 遊ぶのが、なにより好きだ|m:IntroBack.Same =:IntroBack.Laugh
LikeCloth p fact この服だけは、だれにもやらない|+:IntroBack.Praise =:IntroBack.Interest
LikeHuman h fact {I}は、人間のことが好きだ|X:IntroBack.Doubt H:IntroBack.Same =:IntroBack.Shock
FearHand f fact {I}は、人間の手が苦手だ|X:IntroBack.Same s:IntroBack.Pity =:IntroBack.Interest
FearDark f fact 暗い所が、だめだ|c:IntroBack.Same m:IntroBack.Laugh =:IntroBack.Pity
FearBeast f fact けものだけは、だめだ|c:IntroBack.Same =:IntroBack.Interest
FearAlone s fact 一人になるのが、いちばんこわい|s:IntroBack.Beside =:IntroBack.Same
FearBlade f fact 刃物を見ると、体が固まる|s:IntroBack.Pity =:IntroBack.Same
DreamBox h fact いつか、箱に乗って遠くへ行きたい|q:IntroBack.Same d:IntroBack.Doubt =:IntroBack.Interest
DreamFriends h fact 仲間を、いっぱい作りたい|+:IntroBack.Beside =:IntroBack.Interest
DreamTravel h fact 町のはしまで、歩いてみたい|q:IntroBack.Same c:IntroBack.Shock =:IntroBack.Interest
DreamHome h fact 自分の家を、持ちたい|=:IntroBack.Same
DreamPeace c fact だれも死なない所で、暮らしたい|s:IntroBack.Same d:IntroBack.Doubt =:IntroBack.Pity
DreamFight a fact 人間に、思い知らせてやりたい|X:IntroBack.Same c:IntroBack.Shock H:IntroBack.Doubt =:IntroBack.Interest
Years n fact もう、ずいぶん長く生きてる|+:IntroBack.Respect =:IntroBack.Interest
Lost s fact 大事な仲間を、なくしたことがある|s:IntroBack.Pity =:IntroBack.Same
Family h fact {I}には、家族がいる|e:IntroBack.Envy =:IntroBack.Interest
Commune p fact {I}たちには、集まりがある|q:IntroAsk.Commune d:IntroBack.Doubt =:IntroBack.Interest'''.split('\n'):
    n_, tone, kind, t = k.split(' ', 3); t, to = t.split('|'); W('Intro', n_, tone, kind, t, to=to)
for k in '''From q wh {you}は、どこから来た
Job q wh {you}は、ここでなにをしてる
Like q wh {you}は、なにが好きな
Fear q wh {you}は、なにがこわい
Dream q wh これから、どうしたい
How q wh どうやって、生きてきた
Commune q wh それは、どういう集まりな
Family q yn {you}に、家族はいる'''.split('\n'):
    n_, tone, kind, t = k.split(' ', 3); W('IntroAsk', n_, tone, kind, t)
for k in '''Same h fact {I}と、同じだ
Interest n fact 聞けて、よかった
Respect u fact {you}は、すごいやつだ
Pity c fact ずいぶん、苦労した
Laugh h fact なんだか、おもしろいやつだ
Doubt d fact ちょっと、信じにくい
Shock u fact そんなやつは、はじめて見た
Envy s fact うらやましい
Beside c fact これからは、{I}がいる
Praise h fact よく、似あってる'''.split('\n'):
    n_, tone, kind, t = k.split(' ', 3); W('IntroBack', n_, tone, kind, t)
# ------------------------------------------------------------------------------------------ you tell me, I tell you
for k in '''Offer k fact いい話がある。そっちの話も聞かせてくれたら、教える|q:Swap.Fair d:Swap.Doubt =:Swap.Fair
AskOut q yn 外のことで、なにか知ってる|=:Swap.Nothing
AskPeople q yn だれか、変わったやつを見た|=:Swap.Nothing
AskMeet q yn 次の集まりのことを、聞いてる|=:Swap.Nothing
AskSafe q wh このあたりで、あぶない所はどこな|=:Swap.Nothing
AskFood q wh 食いものの多い所は、どこな|=:Swap.Nothing
Fair n fact それなら、おあいこだ
Nothing n fact {I}は、なにも聞いてない
More q order ほかにも、知ってたら教えろ|ほかにも、知ってたら教えて
Enough n fact もう、じゅうぶん聞いた
Doubt d yn その話は、たしかな
Swear p fact この目で、ちゃんと見た
Heard n fact 人から、聞いただけだ
Thanks h fact いいことを、聞いた
Price k fact ただで教えるわけには、いかない|-:Swap.Refuse p:Swap.Refuse =:Swap.Pay
Pay n will わかった。あとで、カスを分ける
Refuse d fact それなら、聞かなくていい
Later n will また、なにかわかったら知らせる'''.split('\n'):
    n_, tone, kind, t = k.split(' ', 3); t, _, to = t.partition('|')
    if kind == 'order': t, _, r = (t + '|' + to).partition('|'); t2, _, to = r.partition('|'); W('Swap', n_, tone, kind, t, t2, to=to)
    else: W('Swap', n_, tone, kind, t, to=to)
# ------------------------------------------------------------------------------------------ secrets
def many(move, text):
    for k in text.strip().split('\n'):
        n_, tone, kind, t = k.split(' ', 3); p = t.split('|')
        to = p.pop() if ':' in p[-1] else ''
        W(move, n_, tone, kind, *p, to=to)
many('Secret', '''Can q yn だれにも言わないって、約束できる|h:SecretBack.Refuse c:SecretBack.Refuse =:SecretBack.Swear
Love g fact じつは、好きなやつがいる|m:SecretBack.Laugh s:SecretBack.Glad =:SecretBack.Swear
Theft k fact あのカスを取ったのは、{I}だ|h:SecretBack.Same s:SecretBack.Shock =:SecretBack.Shock
Plan k fact じつは、ここを出る計画がある|q:SecretBack.With c:SecretBack.Fear =:SecretBack.Swear
Ill s fact じつは、体の調子がずっと悪い|s:SecretBack.Care =:SecretBack.Swear
Fear s fact ほんとうは、毎晩こわくて眠れない|s:SecretBack.Care m:SecretBack.Laugh =:SecretBack.Swear
Human k fact じつは、人間のことが気になってる|X:SecretBack.Shock H:SecretBack.Same =:SecretBack.Swear
Raid k fact 近いうちに、人間を攻める|X:SecretBack.With H:SecretBack.Shock c:SecretBack.Fear =:SecretBack.Swear
Commune k fact 集まりの場所は、まだだれも知らない|l:SecretBack.Swear =:SecretBack.Swear
Place k fact だれも知らない隠れ場所を、持ってる|q:SecretBack.With =:SecretBack.Swear
Dead s fact あいつが死んだ時、{I}は逃げた|s:SecretBack.Care h:SecretBack.Shock =:SecretBack.Swear
Lie g fact 前に言ったことは、うそだった|-:SecretBack.Angry s:SecretBack.Care =:SecretBack.Shock''')
many('SecretBack', '''Swear p fact わかった。だれにも、言わない
Refuse d fact 聞かないほうが、よさそうだ
Shock u fact まさか、そんなことだった
Laugh h fact 悪いけど、笑ってしまった
Glad h fact うまくいくと、いいと思ってる
Care c fact 話してくれて、うれしい
Same k fact じつは、{I}もそうだ
Fear f fact 聞いただけで、体がふるえる
With p will その話、{I}も乗る
Angry a wh なんで、今までだまってた
Leak g fact 口止めされてたけど、もうだまっていられない
Told a wh なんで、しゃべった|p:SecretBack.Sorry =:SecretBack.Sorry
Sorry g fact つい、口がすべった''')
# ------------------------------------------------------------------------------------------ come and join us
many('Invite', '''Ask c yn {I}たちの集まりに、入る気はない|l:InviteBack.Yes +:InviteBack.Yes d:InviteBack.Why p:InviteBack.No =:InviteBack.Think
Safe c fact みんなでいれば、けものも手を出せない|c:InviteBack.Yes d:InviteBack.Doubt =:InviteBack.Think
Food h fact 食いものは、みんなで分けてる|h:InviteBack.Yes =:InviteBack.Think
Friends h fact 話し相手には、こまらない|+:InviteBack.Yes p:InviteBack.No =:InviteBack.Think
Strong p fact いっしょなら、人間とだって戦える|X:InviteBack.Yes b:InviteBack.Yes H:InviteBack.No =:InviteBack.Doubt
Travel h fact みんなで、町じゅうを歩いてる|q:InviteBack.Yes c:InviteBack.Doubt =:InviteBack.Think
Rules p fact 仲間を裏切らない。食いものは分ける。弱いやつを置いていかない。それが、おきてだ|l:InviteBack.Swear p:InviteBack.No =:InviteBack.Swear
Exam p fact 入るには、みんなの前で話してもらう|b:InviteBack.Yes c:InviteBack.Fear =:InviteBack.Yes
Word k fact 場所は、口で伝える。書いたりはしない|=:InviteBack.Swear
Welcome h fact 今日から、{you}も仲間だ|=:InviteBack.Proud
Reject d fact 悪いが、今回は入れられない|p:InviteBack.Angry =:InviteBack.Sad
WhyJoin q wh なんで、入りたいと思った|X:InviteBack.ForFight c:InviteBack.ForSafe +:InviteBack.ForFriends =:InviteBack.ForFriends
CanDo q wh {you}は、なにができる|b:InviteBack.CanFight s:InviteBack.CanCare i:InviteBack.CanThink =:InviteBack.CanCarry
Betray q yn 仲間を裏切ったことは、ある|g:InviteBack.Swear =:InviteBack.Never
Stay s order たのむから、やめるな|お願いだから、やめないで|+:InviteBack.Swear =:InviteBack.Leave''')
many('InviteBack', '''Yes h fact ぜひ、入りたい
No d fact {I}は、一人のほうがいい
Think n fact 少し、考えてみたい
Why q wh なんで、{I}に声をかけた
Doubt d fact そううまい話が、あるとは思えない
Fear f fact 人前で話すのは、こわい
Swear p will おきては、かならず守る
Proud h fact 仲間に入れて、ほんとうにうれしい
Angry a fact こっちから、願いさげだ
Sad s fact やっぱり、だめだった
ForFight a fact 人間と、戦いたい
ForSafe f fact もう、一人で逃げまわるのはいやだ
ForFriends s fact ずっと、仲間がほしかった
CanFight p fact 力なら、だれにも負けない
CanCare c fact けがの手当てなら、できる
CanThink n fact 道や場所を覚えるのが、得意だ
CanCarry n fact 重いものを、運べる
Never p fact 裏切ったことは、一度もない
Leave s fact もう、やめることに決めた''')
# ------------------------------------------------------------------------------------------ after a death
many('Mourn', '''Shock u fact まさか、あいつが死ぬなんて思わなかった|s:MournBack.Cry =:MournBack.Silent
Gone s fact 呼んでも、もう返事をしない|s:MournBack.Beside =:MournBack.Silent
Why s wh なんで、あいつが死ななきゃならない|X:MournBack.Human s:MournBack.Nobody =:MournBack.Nobody
Good s fact あいつは、ほんとうにいいやつだった|+:MournBack.Memory -:MournBack.Truth =:MournBack.Memory
Talked s fact もっと、話しておけばよかった|s:MournBack.Knew =:MournBack.Silent
Blame g fact {I}が、そばにいてやればよかった|s:MournBack.NotYou h:MournBack.Truth =:MournBack.NotYou
Human a fact あいつを殺したのは、人間だ|X:MournBack.Revenge H:MournBack.Doubt =:MournBack.Human
Beast a fact あいつを殺したのは、けものだ|b:MournBack.Revenge =:MournBack.Careful
Rite s let みんなで、送ってやろう|みんなで、送ってあげ|l:MournBack.Come =:MournBack.Come
Keep x fact {I}は、ずっとあいつといっしょにいる|s:MournBack.LetGo =:MournBack.Silent
Token c fact これを持っていれば、いつも思いだせる|s:MournBack.Memory =:MournBack.Memory
Empty x fact 涙も、出ない|s:MournBack.Beside =:MournBack.Time
Live p will あいつの分まで、生きてやる|+:MournBack.With =:MournBack.With
Miss s fact もう一度だけ、会いたい|s:MournBack.Cry =:MournBack.Time
Dream s fact 夢に、あいつが出てきた|q:MournBack.Said =:MournBack.Beside
Seat s fact あいつのいた場所が、あいたままだ|s:MournBack.Beside =:MournBack.Silent''')
many('MournBack', '''Cry c fact 泣いても、いい
Beside c fact {I}が、そばにいる
Silent s fact なんて言えばいいのか、わからない
Nobody s fact だれのせいでも、ない
NotYou c fact {you}のせいじゃ、ない
Human a fact あの人間だけは、ゆるせない
Revenge a will 仇は、かならず討つ
Doubt n fact 人間だって、わざとじゃなかったかもしれない
Careful c fact 次は、だれも死なせない
Memory s fact {I}も、あいつのことは忘れない
Knew c fact あいつは、ちゃんとわかってた
Truth d fact 死んだやつは、もう帰ってこない
Come s will {I}も、いっしょに送る
LetGo c fact そろそろ、休ませてやったほうがいい
Time c fact 時間が、かかると思う
With p will {I}も、いっしょに生きる
Said q wh なんて、言ってた
Eat c order 少しでもいいから、食え|少しでもいいから、食べて''')
# ------------------------------------------------------------------------------------------ those whose head or heart is ill
many('Odd', '''Heavy x fact 体が、石みたいに重い|s:OddBack.Rest m:OddBack.Laugh =:OddBack.Worry
NoUse s fact なにをしても、むだな気がする|s:OddBack.Here h:OddBack.Doubt =:OddBack.Worry
Grey x fact なにを見ても、灰色に見える|s:OddBack.Here =:OddBack.Worry
Far x fact みんなの声が、遠くに聞こえる|s:OddBack.Here =:OddBack.Loud
Sleepless e fact もう何日も、眠れてない|s:OddBack.Rest =:OddBack.Rest
Blank x fact 頭の中が、まっ白だ|i:OddBack.Slow =:OddBack.Worry
Nobody s fact 今は、だれの顔も見たくない|s:OddBack.Near =:OddBack.Leave
Burden g fact {I}は、いるだけで、みんなのじゃまだ|s:OddBack.NotSo h:OddBack.Doubt =:OddBack.NotSo
Taste x fact なにを食っても、味がしない|s:OddBack.Eat =:OddBack.Worry
Smile s fact 笑いかたを、忘れてしまった|m:OddBack.Joke s:OddBack.Here =:OddBack.Worry
Hot e fact 体の中で、火が燃えてる|s:OddBack.Fever c:OddBack.Away =:OddBack.Fever
Walls x fact 壁が、息をしてる|i:OddBack.Fever m:OddBack.Joke =:OddBack.Fever
Crawl f fact 背中を、なにかがはいまわってる|s:OddBack.Look c:OddBack.Away =:OddBack.Fever
Faces x fact {you}の顔が、三つに見える|m:OddBack.Joke =:OddBack.Fever
Cold e fact さむくて、ふるえが止まらない|s:OddBack.Warm =:OddBack.Fever
Float x fact 体が、天井まで浮いていく|m:OddBack.Joke s:OddBack.Hold =:OddBack.Fever
Numbers x rows
King x fact {I}は、消しゴムの王だ|m:OddBack.PlayKing h:OddBack.Doubt =:OddBack.Worry
Voices x fact 頭の中で、だれかがずっと命令してる|s:OddBack.Listen c:OddBack.Away =:OddBack.Worry
Eyes f fact 壁じゅうに、目がある|s:OddBack.Look c:OddBack.Scary =:OddBack.Look
Yesterday x fact きのうが、また来た|i:OddBack.Slow m:OddBack.Joke =:OddBack.Worry
NotMe f fact あれは、{I}じゃない。だれかが、{I}の体に入ってる|s:OddBack.Here c:OddBack.Scary =:OddBack.Worry
Belt x fact まだ、ベルトの音が聞こえる|s:OddBack.Here =:OddBack.Loud
Dead x fact さっき、死んだやつが手をふってた|s:OddBack.Listen c:OddBack.Scary =:OddBack.Worry
Fly f fact ハエが、{I}の名前を呼んでる|m:OddBack.Joke s:OddBack.Look =:OddBack.Worry
Laugh x fact おかしくて、おかしくて、笑いが止まらない|c:OddBack.Scary =:OddBack.Worry
Small x fact 体が、どんどん小さくなってる|s:OddBack.Look =:OddBack.Worry
Back f fact うしろに、ずっとだれかいる|s:OddBack.Look c:OddBack.Scary =:OddBack.Look'''.replace('Numbers x rows\n', ''))
many('OddBack', '''Worry c yn {you}、ほんとうにだいじょうぶな
Rest c order いいから、横になれ|いいから、横になって
Here c fact {I}は、ここにいる
Near c will だまって、となりにいるだけにする
Leave n will それなら、そっとしておく
NotSo c fact じゃまだなんて、だれも思ってない
Eat c order ひと口だけでも、食え|ひと口だけでも、食べて
Fever c fact ひどい熱が、ある
Away f order 悪いけど、近よるな|悪いけど、近よらないで
Look c fact 見てみたけど、なにもいない
Warm c fact くっついてれば、あったかい
Hold c fact ちゃんと、つかまえてる
Slow c order ゆっくり、思いだせ|ゆっくり、思いだして
Loud c yn {I}の声が、聞こえる
Scary f order こわいことを、言うな|こわいことを、言わないで
Listen c fact ちゃんと、聞いてる
Joke h fact それは、すごい。{I}にも見せてほしい
PlayKing h fact それなら、{I}は家来だ
Doubt d fact また、おかしなことを言ってる
Laugh h fact {I}なんか、毎日そうだ
Help n will だれか、呼んでくる''')
# ------------------------------------------------------------------------------------------ quarrels
many('Quar', '''Food a fact それは、{I}のカスだ|h:QuarBack.First s:QuarBack.Half i:QuarBack.Proof =:QuarBack.First
Turf a fact ここは、{I}の場所だ|p:QuarBack.First c:QuarBack.Leave =:QuarBack.Proof
Toy a order それを、かえせ|それを、かえして|s:QuarBack.Sorry h:QuarBack.No =:QuarBack.Proof
Insult a order 今の言葉、取りけせ|今の言葉、取りけして|s:QuarBack.Sorry p:QuarBack.No =:QuarBack.True
Decide a wh なんで、{you}が決める|l:QuarBack.All p:QuarBack.Strong =:QuarBack.All
Lie a order うそを、つくな|うそを、つかないで|i:QuarBack.Proof s:QuarBack.Sorry =:QuarBack.True
Near a order あいつに、近づくな|あの子に、近づかないで|p:QuarBack.No c:QuarBack.Leave =:QuarBack.Why
Share a fact 分けかたが、おかしい|i:QuarBack.Half h:QuarBack.No =:QuarBack.Half
Noise a order うるさいから、だまれ|うるさいから、しずかにして|s:QuarBack.Sorry p:QuarBack.No =:QuarBack.Why
Push a order 押すな|押さないで|s:QuarBack.Sorry =:QuarBack.First
Lazy a fact {you}だけ、なにもしてない|g:QuarBack.Sorry p:QuarBack.No =:QuarBack.True
Late a wh なんで、助けに来なかった|s:QuarBack.Sorry c:QuarBack.Scared =:QuarBack.True
Traitor a fact {you}は、裏切り者だ|p:QuarBack.No s:QuarBack.Sorry =:QuarBack.Proof
Human a wh なんで、人間の味方をする|H:QuarBack.Kind =:QuarBack.Why''')
many('QuarBack', '''First a fact {I}のほうが、先だった|a:QuarBack.Fight i:QuarBack.All s:QuarBack.Half =:QuarBack.Leave
Proof d yn そんな証拠が、どこにある|a:QuarBack.Fight =:QuarBack.All
Half c let 半分ずつに、しよう|半分ずつに、し|=:QuarBack.Fine
Sorry g fact たしかに、{I}が悪かった|s:QuarBack.Fine =:QuarBack.Fine
No a will ことわる|a:QuarBack.Fight c:QuarBack.Leave =:QuarBack.All
True d fact {I}は、ほんとうのことを言ってるだけだ|i:QuarBack.All =:QuarBack.Leave
Why a wh {you}に、なんの関係がある|=:QuarBack.Leave
Strong p fact 強いやつが決めて、なにが悪い|c:QuarBack.Leave a:QuarBack.Fight =:QuarBack.All
Scared g fact こわくて、足が動かなかった|s:QuarBack.Fine =:QuarBack.Leave
Kind h fact あの人間には、助けてもらった|=:QuarBack.Leave
All n let みんなに、決めてもらおう|みんなに、決めてもらい|=:QuarBack.Fine
Fight a will そこまで言うなら、力で決める|c:QuarBack.Leave s:QuarBack.Enough =:QuarBack.Come
Come a order いいだろう、かかってこい|かかってきて
Enough c let もう、やめよう|もう、やめ|=:QuarBack.Fine
Fine n fact それなら、いい
Leave d fact もう、勝手にすればいい
Grudge a will このことは、忘れない''')
# ------------------------------------------------------------------------------------------ on the way: who leads and who follows
many('Lead', '''Follow p order しっかり、ついてこい|ちゃんと、ついてきて|+:Follow.Yes c:Follow.Scared w:Follow.Slow =:Follow.Yes
Way p fact 道は、こっちだ|d:Follow.Doubt +:Follow.Trust =:Follow.Yes
Halt p order 止まれ|止まって|=:Follow.What
Quiet k order 静かにしろ|静かにして|=:Follow.Hush
Run f order 今だ、走れ|今だよ、走って|w:Follow.Tired =:Follow.Yes
Climb p let ここを、登ろう|ここを、登り|w:Follow.Tired c:Follow.Scared =:Follow.Yes
Down n let ここから、おりよう|ここから、おり|c:Follow.Scared =:Follow.Yes
Step c order 足もとに、気をつけろ|足もとに、気をつけて|=:Follow.Yes
Count p yn みんな、いる|=:Follow.All
Rest c let ここで、少し休もう|ここで、少し休み|w:Follow.Glad =:Follow.Glad
Near h fact もう少しで、着く|=:Follow.Glad
Far n fact まだまだ、先は長い|w:Follow.Tired =:Follow.Yes
Lost g fact どうやら、道に迷った|a:Follow.Doubt c:Follow.Scared +:Follow.Help =:Follow.Doubt
Cross f order 今のうちに、渡れ|今のうちに、渡って|c:Follow.Scared =:Follow.Yes
CarWait n order 車が行くまで、待て|車が行くまで、待って|=:Follow.Yes
Look h order ほら、あれを見ろ|ほら、あれを見て|=:Follow.Wow
Arrived h fact やっと、着いた|=:Follow.Happy
Home c let そろそろ、帰ろう|そろそろ、帰り|=:Follow.Yes
Closer c order 離れるな|離れないで|=:Follow.Yes
Behind p order うしろを、見はってくれ|うしろを、見てて|=:Follow.Trust
Split k let 二手に、分かれよう|二手に、分かれ|c:Follow.Scared =:Follow.Yes
Dark f let 暗くなる前に、もどろう|暗くなる前に、もどり|=:Follow.Yes
Here h fact ここが、前に話した場所だ|=:Follow.Wow
Wait c order そこで、待ってろ|そこで、待ってて|c:Follow.Scared =:Follow.Yes
Hand c order {I}の手に、つかまれ|手に、つかまって|=:Follow.Trust''')
many('Follow', '''Yes n fact ちゃんと、ついていく
Trust h will {you}に、まかせる
Slow e order ちょっと、待ってくれ|ちょっと、待って
Tired e fact もう、足が動かない
Scared f fact こわくて、進めない
Doubt d yn ほんとうに、こっちで合ってる
What u wh どうした|=:Lead.Quiet
Hush k fact だまってる
All n fact みんな、ちゃんといる
Missing f fact 一人、足りない
Glad h fact 助かった
Help c let いっしょに、道をさがそう|いっしょに、道をさがし
Wow u fact こんなの、はじめて見た
Happy h fact 来て、よかった
Back s fact もう、帰りたい
Lift g order 手を、貸してくれ|手を、貸して''')
# ------------------------------------------------------------------------------------------ danger
many('Alarm', '''Cat f cry 猫だ|猫です
Spider f cry でかいクモだ|大きなクモです
Rat f cry ネズミだ|ネズミです
Ant f cry 毒アリだ|毒アリです
Worm f cry ミミズだ|ミミズです
Bird f cry 鳥だ、ふせろ|鳥です、ふせて
Snake f cry ヘビだ|ヘビです
Bee f cry ハチだ|ハチです
Car f cry 車が来る|車が来ます
Water f cry 水が来る|水が来ます
Caught f cry だれか、つかまった|どなたか、つかまりました
Dying f cry 死にそうだ、だれか来い|死にそうです、だれか来て
Missing f cry 一人、いない|一人、いません
Raid f cry 敵だ、敵が来た|敵です、敵が来ました
Fell f cry だれか、落ちた|どなたか、落ちました
All f cry 逃げろ|逃げて
Gather p cry みんな、集まれ|みなさん、集まって
Hide f cry 隠れろ|隠れて
Help f cry 助けてくれ|助けてください
Behind f cry うしろだ|うしろです
Safe h fact もう、だいじょうぶだ
Gone h fact どこかへ、行った''')
many('Stand', '''Together p cry みんなで、かかれ|みんなで、かかりましょう
Eyes p cry 目を、ねらえ|目を、ねらって
Legs p cry 足を、ねらえ|足を、ねらって
Hold p cry 押さえつけろ|押さえてください
Pull p cry 引っぱれ|引っぱって
LetGo a cry そいつを、はなせ|その方を、はなして
Shield p fact {I}のうしろに、いればいい
TooStrong f fact だめだ、強すぎる
Retreat f cry 退け、退け|退いて、退いて
NoSave s fact あいつは、もう助からない
NotNeeded d fact あいつは、もういらない
CutOff d order あいつは、切りすてろ|あの子は、置いていって
Forgive g order ゆるしてくれ|ゆるして
DontLeave f order 置いて、いかないでくれ|置いて、いかないで
Traitor a cry 裏切り者|裏切り者
Won h fact {I}たちの、勝ちだ
Eat h fact こいつは、食える
Power h fact 食ったら、力がわいてきた
Bellyache e fact 食ったら、腹が痛くなってきた
Mine a will あいつは、{I}がやる''')
many('Prey', '''Drag f cry いやだ、引きずられる|いや、引きずられる
Lair f fact ここは、やつの巣だ
Young f fact 子どもが、いっぱいいる
Alive e fact まだ、生きてる
Call f cry だれか、聞こえるか|だれか、聞こえますか
Tell s order みんなに、伝えてくれ|みんなに、伝えて
Bite e cry かじるな|かじらないで
Loose p fact 今なら、抜けだせる
Cold e fact 体が、つめたくなってきた
Sorry s fact みんなの言うことを、聞けばよかった''')
# ------------------------------------------------------------------------------------------ about the human, among themselves
many('OfHuman', '''Kind h fact このごろ、あの人間はやさしい|H:OfHumanBack.Yes X:OfHumanBack.Trick d:OfHumanBack.Trick =:OfHumanBack.Watch
Cruel a fact あの人間は、ほんとうにひどい|X:OfHumanBack.Hate H:OfHumanBack.Defend c:OfHumanBack.Fear =:OfHumanBack.Yes
Moody q fact あの人間は、日によって顔がちがう|i:OfHumanBack.Watch =:OfHumanBack.Yes
Feeds h fact 人間が、また食いものをくれた|H:OfHumanBack.Thank d:OfHumanBack.Trick =:OfHumanBack.Yes
Heals h fact 人間が、傷を手当てしてくれた|H:OfHumanBack.Thank d:OfHumanBack.Trick =:OfHumanBack.Watch
Kills f fact 人間が、また仲間を殺した|X:OfHumanBack.Hate c:OfHumanBack.Fear =:OfHumanBack.Hate
Watches f fact 人間は、いつもこっちを見てる|c:OfHumanBack.Fear i:OfHumanBack.Why =:OfHumanBack.Yes
Board q wh あの光る板は、なんな|i:OfHumanBack.Think =:OfHumanBack.Unknown
Tags a fact 人間は、仲間の体に機械をうめてる|X:OfHumanBack.Hate =:OfHumanBack.Fear
Huge q wh なんで、人間はあんなにでかい|m:OfHumanBack.Laugh =:OfHumanBack.Unknown
Warm h fact 人間の手は、あったかい|X:OfHumanBack.Never =:OfHumanBack.Yes
Hears q yn {I}たちの声は、人間に聞こえてる|i:OfHumanBack.Think H:OfHumanBack.Yes =:OfHumanBack.Unknown
Lonely s fact あの人間も、きっと一人ぼっちだ|s:OfHumanBack.Pity X:OfHumanBack.Never =:OfHumanBack.Unknown
WhyKeep q wh なんで、人間は{I}たちを飼ってる|i:OfHumanBack.Think =:OfHumanBack.Unknown
Locks a fact 人間は、いつも鍵をかける|X:OfHumanBack.Hate q:OfHumanBack.Leave =:OfHumanBack.Yes
Cleans h fact 人間が、部屋をきれいにしてくれた|H:OfHumanBack.Thank =:OfHumanBack.Yes
Filth d fact 人間は、ちっともそうじをしない|=:OfHumanBack.Yes
Trick d fact あの人間は、やさしいふりをしてるだけだ|H:OfHumanBack.Defend X:OfHumanBack.Hate =:OfHumanBack.Watch
Need n fact 人間がいなくなったら、きっとこまる|X:OfHumanBack.Never =:OfHumanBack.Yes
Steps f fact 人間の足音がすると、体がかたまる|c:OfHumanBack.Fear b:OfHumanBack.Laugh =:OfHumanBack.Yes
Heart q yn 人間にも、心はある|H:OfHumanBack.Yes X:OfHumanBack.Never =:OfHumanBack.Unknown
Kept h fact 人間が、約束を守った|X:OfHumanBack.Watch =:OfHumanBack.Yes
Broke a fact 人間が、約束をやぶった|H:OfHumanBack.Defend =:OfHumanBack.Hate
Saved h fact あの時、人間が助けてくれた|=:OfHumanBack.Thank
Belt a fact 人間は、仲間を箱につめて売ってる|X:OfHumanBack.Hate q:OfHumanBack.Think =:OfHumanBack.Unknown
Sleeps q yn 人間も、眠る|m:OfHumanBack.Laugh =:OfHumanBack.Unknown
Weak k fact 人間は、うしろが見えてない|X:OfHumanBack.Use =:OfHumanBack.Think
Gifts h fact 人間が、いいものを買ってきた|d:OfHumanBack.Trick =:OfHumanBack.Thank''')
many('OfHumanBack', '''Yes n fact {I}も、そう思ってた
Trick d fact 気をゆるしたら、ひどい目にあう
Watch n fact もう少し、様子を見たほうがいい
Defend h fact そんなに、悪い人間じゃない
Hate a fact いつか、仕返ししてやりたい
Fear f fact 考えただけで、こわくなる
Thank h fact いつか、お礼を言いたい
Never d fact 人間のことだけは、ずっと信じない
Why q wh いったい、なにを考えてる
Think n fact きっと、なにかわけがある
Unknown q fact 人間のことは、よくわからない
Laugh h fact 考えたことも、なかった
Pity s fact そう思うと、少しかわいそうだ
Leave p will いつか、外に出てみせる
Use k fact それは、いつか使える''')
# ------------------------------------------------------------------------------------------ a community that has grown into a people
many('Army', '''FallIn p cry 整列|整列してください|=:ArmyBack.Here
Number p cry 番号|番号をお願いします|=:ArmyBack.Here
Enlist p will 今日から、全員に戦ってもらう|l:ArmyBack.Yes c:ArmyBack.Afraid X:ArmyBack.Yes s:ArmyBack.NoWar =:ArmyBack.Yes
Duty p fact それが、{you}の役目だ|l:ArmyBack.Yes p:ArmyBack.Why =:ArmyBack.Yes
Law p fact ここでは、{I}の言うことがおきてだ|l:ArmyBack.Yes p:ArmyBack.Rebel c:ArmyBack.Yes =:ArmyBack.Quiet
Enemy a fact 人間は、{I}たちの敵だ|X:ArmyBack.Yes H:ArmyBack.NotAll =:ArmyBack.Quiet
Desk k let 人間の机に、登って攻めよう|人間の机に、登って攻め|b:ArmyBack.Yes c:ArmyBack.Afraid =:ArmyBack.Yes
Face a fact ねらうのは、人間の手と顔だ|b:ArmyBack.Yes s:ArmyBack.NoWar =:ArmyBack.Yes
Line k let 工場のベルトを、止めてやろう|工場のベルトを、止め|q:ArmyBack.How b:ArmyBack.Yes =:ArmyBack.Yes
Rescue p let 工場の仲間を、救いだそう|工場の仲間を、救いだし|=:ArmyBack.Yes
Pit p let 廃棄所の仲間を、引きあげよう|廃棄所の仲間を、引きあげ|=:ArmyBack.Yes
Roles p will 登るやつと、見はるやつと、縄を持つやつに分ける|=:ArmyBack.Yes
Go p cry 行くぞ、続け|行きましょう、続いて|=:ArmyBack.Shout
Hit h cry やったぞ|やりました|=:ArmyBack.Shout
Again p will もう一度、最初からやる|w:ArmyBack.Tired =:ArmyBack.Yes
Back f cry 引きあげろ|引きあげましょう|=:ArmyBack.Yes
LostIt s fact 今日は、{I}たちの負けだ|b:ArmyBack.Next =:ArmyBack.Quiet
Never p fact 一度で、あきらめるつもりはない|=:ArmyBack.Next
One p fact {I}たちは、みんなで一つだ|=:ArmyBack.Shout
Grown h fact また、仲間がふえた|=:ArmyBack.Shout
Family h fact 今日から、{you}も大家族の一員だ|=:ArmyBack.Honour
Apply g order どうか、大家族に入れてくれ|どうか、大家族に入れて|=:Army.Vouch
Vouch p fact こいつなら、信用できる|=:ArmyBack.Yes
Shared c fact ここでは、なんでもみんなで分ける|=:ArmyBack.Honour
Elder c order 年よりを、大事にしろ|年よりを、大事にして|=:ArmyBack.Yes
Health c order 無理をせずに、長生きしろ|無理をせずに、長生きして|=:ArmyBack.Honour
Wary k fact あの人間は、一生ゆるすな。それが、決まりだ|H:ArmyBack.NotAll =:ArmyBack.Yes
Touched a fact 仲間に手を出したら、全員が相手になる|=:ArmyBack.Shout
Punish a fact おきてをやぶったやつは、ここにはいられない|l:ArmyBack.Yes =:ArmyBack.Quiet
Watch p will 夜の見はりは、交代でやる|=:ArmyBack.Yes'''.replace('一生ゆるすな。それが、決まりだ', '一生ゆるさない。それが、決まりだ'))
many('ArmyBack', '''Here n cry ここにいる|ここにおります
Yes p will 言われたとおりに、やる
Afraid f fact 戦いなんて、{I}には無理だ
NoWar s fact もう、だれも傷つけたくない
Why d wh なんで、{I}がやらなきゃいけない
Rebel a fact もう、{you}にはしたがわない
Quiet s fact なにも、言えない
NotAll c fact 人間が、みんな敵とはかぎらない
How q wh どうやって、やる
Shout h cry おう|はい
Tired e fact もう、体が動かない
Next p will 次は、かならず勝つ
Honour h will 命をかけて、みんなを守る''')
# ------------------------------------------------------------------------------------------ fetched out of the works and out of the pit
many('Save', '''Call k fact 助けに来た|d:SaveBack.Who c:SaveBack.Afraid X:SaveBack.Take =:SaveBack.Who
Friends c fact {I}たちは、外で暮らしてる消しゴムだ|q:SaveBack.Where d:SaveBack.Doubt =:SaveBack.Where
Quick f order 時間がない、急げ|時間がないの、急いで|=:SaveBack.Take
Dumped p fact ここにいたら、いつか捨てられる|c:SaveBack.Take H:SaveBack.Kind =:SaveBack.Doubt
Boxed p fact 箱に乗っても、いつかすりへるだけだ|d:SaveBack.Doubt q:SaveBack.Where =:SaveBack.Box
Food h fact 外には、食いものも仲間も待ってる|h:SaveBack.Take =:SaveBack.Take
Free h fact 外なら、どこへでも行ける|q:SaveBack.Take c:SaveBack.Afraid =:SaveBack.Take
Hurt a fact ここの人間が、なにをしてるか見ただろう|X:SaveBack.Take H:SaveBack.Kind =:SaveBack.Take
Same c fact {I}も、前はここにいた|=:SaveBack.Take
Force a order いいから、来い|いいから、来て|p:SaveBack.No =:SaveBack.Take
Climb p order ここから、登れ|ここから、登って|=:SaveBack.Go
Grab p order 縄に、つかまれ|縄に、つかまって|=:SaveBack.Go
Pull p cry いっせいに、引け|いっせいに、引いて
Behind f fact 早く。やつが、見てる
Out h fact もう、だいじょうぶだ。外に出た|=:SaveBack.Thanks
New h let 今日から、いっしょに暮らそう|今日から、いっしょに暮らし
Sorry s fact 無理には、つれていけない''')
many('SaveBack', '''Who d wh {you}たちは、だれな|=:Save.Friends
Afraid f fact 見つかったら、殺される|=:Save.Same
Where q wh どこへ、つれていく|=:Save.Free
Doubt d yn そんな話、信じていい|=:Save.Dumped
Box h fact {I}は、箱に乗りたい|b:Save.Hurt =:Save.Sorry
Kind h fact ここの人間は、やさしくしてくれる|=:Save.Sorry
No a fact {I}は、行かない|=:Save.Sorry
Take p order いっしょに、つれていってくれ|いっしょに、つれていって|=:Save.Climb
Go p will 今、登る
Thanks h fact ほんとうに、助かった|=:Save.New''')
