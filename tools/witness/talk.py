"""talk.py <name>=<tape,...> ... [kind ...]: what is odd in the talk of two, found from the words alone. It knows none of the game's tables: only who said what
to whom and when. A line counts as talk when the two of them are in a conversation. Everything is given per 100 lines, so that saying less does not look better."""
import collections, glob, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import watch

NUM = r'(ゼロ|イチ|ニー|サン|ヨン|ゴー|ロク|ナナ|ハチ|キュー)'
NAME = NUM + '{3}'
BYE = re.compile(r'じゃあな|あばよ|またね|また、?(な|あとで)[。！]?$|失礼します|ばいばい|行かなきゃ|ここまでだ|行くわ|もう、?行く|気をつけてな|^ええ、また|さようなら|しまいだ|行くとこだ|行くところ|用がある|元気でな|達者でな|また来る|お気をつけて')
REFUSE = re.compile(r'教え(ない|ねえ|てやん|られ|る?わけ)|言わ(ない|ねえ)|話(す|し)ことは?、?(あり|ない|ねえ|じゃ)|話すことじゃ|関係(ない|ねえ)|しゃべりたくねえ|話せない|取りこんで|無理|あとにし|ひまは?ねえ|ひとりに|うるさい|うせろ|だま|ことわ|聞かないで|ほっと|放って|いそがし|忙し|またに|いまは|うぜえ|ききた')
PAIN = re.compile(r'^(あ?い(た|て|っ)|うう|うぐ|つっ|ちっ|ひゃっ|ぐ|くそ、痛|ぎゃ|ふん(っ|ぬ)|あっ|わっ|やめ|きゃ|おえ|う、|うわ|ひ[いぃっ])|もれる|げんかい|ションベン|おしっこ|おもらし|水たまり|くせえ|くさ|こいた|こんな所で|きったねえ')
ASKS = {
    'name': (re.compile(r'(番号|名前)(は|、?なに|なん|、?聞いて|を、?(うかが|言え|教え|聞))|(番号|名前)を。|(番号|名前)……'), re.compile(NAME)),
    'where': (re.compile(r'(?<!証拠が)(?<!証拠は)どこ(なの|なん|だ|です(?!れば)|か、|に、?(ある|いる|行)|……)|ありか(?!が)|見なかったか|落ちてねえか|ないかな'), re.compile(r'(上|下|机|階|扉|ドア|窓|縄張り|ガラス|すみ|隅|底|前|そば|近く|箱|道|部屋|むこう|向こう|奥|外|ここ|そこ|あっち|こっち|床|紙|流し|まわり|さく|柵|排水|かべ|壁).*|知ら(ない|ねえ|ん|ず|ぬ)|わから|聞いて(は|も)?(ない|ねえ|おり|いま)|さあ|存じ|ただで')),
    'plan': (re.compile(r'[^、。！？……]{2,}(よう|こう|ごう|そう|とう|のう|ぼう|もう|ろう|おう)(ぜ|や|よ|、な)?(。|……？|、いっしょに|、?と思って)|ませんか|つき合わない|おまえも、?どうだ|のるだろ|手を貸せ|ついてこい|どうせ、ひま'), re.compile(r'のった|いいだろう|やるやる|よろこんで|いいよ|うん|おう|ああ|いい(ぜ|ね)|それより|うまい話|信用|裏|パス|いや|やだ|だめ|ことわ|無理|またに|つかれ|だる|だり|こわ|ひとり|いやだ|おもしれ|乗|行こう|しよう|体が|もたない|ません|わるい|ない|ねえ|ええ|はい|まかせ|それは|やめ')),
    'view': (re.compile(r'どう、?(思う|思い|お考え)'), re.compile(r'思|だ|です|よ|ね|ない|ねえ')),
}
STATE_Q = re.compile(r'元気|調子|だいじょうぶ|大丈夫|どうした|なにが、?あった|なにか、?あった|無事|しけた顔|生きてた|泣い|なにを、?され|まっ赤|具合|つらい|痛む|痛いのか|だれに|変わり|おまえは|きみは|あなたは|そっちは|顔色|けが|血')
STATE_A = re.compile(r'ぜんぜん、だめ|泣きそうだわ|正直、つらい|まあ(まあ|、ぼちぼち)|ぼちぼち|元気だ|元気です|絶好調|なんとも(ない|ねえ)|べつに、ふつう')
FILLER = re.compile(r'^(それで？|ほんとに？|それから……？|だよな。|ちがいねえ。|ええ、まさに。|わかるー！.*|ほう。|ほうほう？|へえ。|続けろ。|それな。|ええ、ええ？|そうだな。|うん……。|だよな。.*)$')
DARK = re.compile(r'死|殺|けが|血|盗|うばわ|なぐ|痛|泣|まっ赤|裏切|こわ')
GROUPS = {'food': r'カス|食い|食べ|腹|おなか|ありか', 'place': r'場所|縄張り|部屋|階|扉|机|ガラス', 'death': r'死|殺|血|けが|亡', 'theft': r'盗|うばわ|取られ|取った|ため込|ためこ|持ってる|いただ', 'human': r'人間|手の|あの手',
          'hurt': r'痛|いた[いむ]|なぐ|押さえ|けんか|ぼこ|ずきずき', 'danger': r'危|あぶな|こわ|ハエ|アリ|クモ|気をつけ|にげ|逃げ|見はろ|見はら', 'toy': r'おもちゃ|遊', 'sleep': r'眠|昼寝|寝', 'group': r'コミュニティ|仲間|集まり|手を組|群れ|さばき|会', 'sad': r'泣|涙|灰色|かなし|さみし|つら|笑いかた'}
GROUPS = {k: re.compile(v) for k, v in GROUPS.items()}
THIRD = re.compile(r'あいつ|あの子|あの方|あのこわい|やつ|ひとり|だれか|そいつ|その子|その方|あのばか|' + NAME)
POLITE = re.compile(r'です(?!る)|ます|ません|ございま|ください|ましょう|ました|でしょう|わたし')
ROUGH = re.compile(r'おれ|おまえ|てめえ|やが[るっ]|くそ|ねえ[。よぞな、！？]|[るただいう]ぜ|ぜ[。、！]|しろ[。！]|だろ[。？]|うるせ|よこせ|ひゃはは|じゃん|うける|やべえ|きったね|[^し]ろ[。！]$|消えろ|やるよ。$|だぞ|ぞ[。！]')
SOFT = re.compile(r'ぼく|きみ|……(の|よ|だよ)|(の|よ|ね|ない|から)……|……？')
def register(x):
    p, r, s = bool(POLITE.search(x)), bool(ROUGH.search(x)), bool(SOFT.search(x)) and '……' in x
    if p and not r: return 'polite'
    if r and not p and not re.search(r'ぼく|きみ', x): return 'rough'
    if s and not p and not r: return 'soft'
    return ''

# words that only look like "let us", and an offer taken up in the words it was made in
NOT_LET = re.compile(r'だろう|でしょう|ありがとう|ほんとう|本当|そうしよう|どう|もう(?=[、行い少だ])|(?<![話返直出押起])そう(?=[。、か……])|ほう(?=[。、？])|しょう(が|も)|じょうぶ|よう(に|な|で|だ)|ごきげんよう|(^|[、。！])(よ|お)う(?=[、。！])|いっしょう')
def lets(x): return bool(ASKS['plan'][0].search(NOT_LET.sub('', x)))

class Line:
    def __init__(s, t, a, o, x, sec): s.t, s.a, s.o, s.x, s.sec = t, a, o, x, sec

def talks(T):
    """Conversations: runs of lines two of them say to each other; over when 14 s pass without a word."""
    live, out = {}, []
    for r in T.rows:
        if r[1] != 'S' or r[4] <= 0 or not watch.spoken(r[5]): continue
        k = tuple(sorted((r[2], r[4]))); c = live.get(k)
        if not c or r[0] - c[-1].t - c[-1].sec > 14: c = live[k] = []; out.append(c)
        c.append(Line(r[0], r[2], r[4], watch.TEXT[r[5]], r[6]))
    return out

def ways(T):
    """How each of them talks: the manner most of its marked sentences are in."""
    n = collections.defaultdict(collections.Counter)
    for r in T.rows:
        if r[1] == 'S' and watch.spoken(r[5]) and (g := register(watch.TEXT[r[5]])): n[r[2]][g] += 1
    return {a: c.most_common(1)[0][0] for a, c in n.items() if sum(c.values()) >= 5 and c.most_common(1)[0][1] >= 0.55 * sum(c.values())}

def judge(T):
    out = []; way = ways(T); said = collections.defaultdict(dict); answered = {}; bye_at = {}
    n = 0
    for c in talks(T):
        pair = tuple(sorted((c[0].a, c[0].o))); thanked = collections.Counter(); bye = None
        for i, l in enumerate(c):
            n += 1; x = l.x; before = c[:i]; last = before[-1] if before else None
            odd = lambda k, w='': out.append((l.t, l.a, k, (w + ' | ' if w else '') + (last.x[:22] if last else '-') + ' > ' + x[:46]))
            cry = bool(PAIN.search(x)) and len(x) < 24
            # manner
            g = register(x); w = way.get(l.a)
            if g and w and g != w and not (cry and g != 'polite') and not ({g, w} == {'soft', 'polite'} and not re.search('ぼく', x)): odd('talks like another', f'{w}, now {g}')
            # after the goodbye
            if bye and not cry and l.t - bye.t < 25 and not BYE.search(x) and not (l.a != bye.a and len(x) <= 8 and not bye2) and not REFUSE.search(x): odd('goes on after the goodbye', f'"{bye.x[:12]}"')
            if BYE.search(x): bye2 = bye is not None; bye = l
            elif bye: bye2 = True
            # a question, and what comes back
            for kind, (q, a) in ASKS.items():
                if kind == 'plan':
                    if not lets(x) or BYE.search(x) or REFUSE.search(x) or any(lets(z.x) for z in before[-2:] if z.a != l.a): continue
                elif not q.search(x) or BYE.search(x) or REFUSE.search(x): continue
                if kind != 'plan' and kind != 'view':
                    key = (l.a, l.o, kind, 'x' if kind != 'where' else next((k for k, p in GROUPS.items() if p.search(x)), '-'))
                    if key in answered and l.t - answered[key] < 400: odd('asks again what it has been told', kind)
                nxt = [z for z in c[i + 1:i + 5] if not PAIN.search(z.x)]
                mine = [z for z in nxt if z.a != l.a][:2]
                if not mine:
                    if not any(BYE.search(z.x) for z in c[i + 1:]): odd('a question without an answer', kind)
                    break
                ok = any(a.search(z.x) or REFUSE.search(z.x) or BYE.search(z.x) for z in mine)
                if not ok: odd('the answer does not fit', f'{kind}: "{mine[0].x[:24]}"')
                elif kind not in ('plan', 'view') and any(a.search(z.x) for z in mine): answered[key] = l.t
                break
            # an answer to nothing
            if STATE_A.search(x) and not any(STATE_Q.search(z.x) for z in before[-3:] if z.a != l.a): odd('answers what nobody asked')
            if FILLER.match(x) and (not last or last.a == l.a or l.t - last.t - last.sec > 8): odd('a nod to nothing')
            # how it is tied to what was said before
            rest = re.split(r'(?:だけど|けど|ですが|んだ)、', x, maxsplit=1)[-1] if re.match(r'(その話|今の|いまの|さっきの続き|先ほどの続き|そいつの|その子の|その方の|それで思い)', x) else ''
            near = ' '.join(z.x for z in before[-4:])
            if re.match(r'(その話|今の|いまの|それ)で、?思い', x) and before:
                gs = [k for k, p in GROUPS.items() if p.search(rest)]
                if not any(GROUPS[k].search(near) for k in gs): odd('it reminds it of something else altogether')
            if re.match(r'(そいつ|その子|その方|あいつ)のこと', x) and not THIRD.search(near): odd('about "him", and nobody was spoken of')
            if re.match(r'(さっき|先ほど)の続き|(さっき|先ほど)聞かれ', x) and re.search(r'(その話なら|そうは思わ|どういたし|それから|それで？|うん……|いいよ|ですが、?(ええ|はい))', x): odd('goes on with half an answer')
            if re.search(r'暗い話は', x) and DARK.search(x.split('、', 1)[-1]): odd('no more of that, and more of that')
            # thanks
            if re.search(r'礼を言う|ありが|感謝|助かった', x):
                k = re.sub(r'[、。……！]', '', x)[:8]; thanked[l.a, k] += 1
                if thanked[l.a, k] > 1: odd('thanks for the same thing again')
                if any(z.a == l.a and re.search(r'^けち|せまい心|ふん、|うける|ざまあ|だっせ', z.x) for z in before[-3:]): odd('scolds and thanks in one breath')
            # once more the very same
            k = re.sub(r'[、。……！？]', '', x)
            if len(k) > 5 and not cry and k in said[l.a, l.o] and l.t - said[l.a, l.o][k] < 400: odd('says the very same again', f'{l.t - said[l.a, l.o][k]:.0f} s')
            said[l.a, l.o][k] = l.t
            # two sentences of its own that fight each other
            if last and last.a == l.a and re.search(r'返して|おねがいだから', last.x) and re.search(r'さっさと|出ていけ|うせろ', x): odd('begs and commands in one breath')
    return n, out

if __name__ == '__main__':
    sets = collections.OrderedDict((a.split('=')[0], sorted(glob.glob(a.split('=')[1]))) for a in sys.argv[1:] if '=' in a)
    show = [a for a in sys.argv[1:] if '=' not in a]
    R = collections.OrderedDict()
    for name, files in sets.items():
        n, cnt, ex, hours, per = 0, collections.Counter(), collections.defaultdict(list), 0, []
        for f in files:
            T = watch.Tape(f); k, odd = judge(T); n += k; hours += T.n * T.minutes / 60; per.append((k, len(odd)))
            for t, a, kind, w in odd: cnt[kind] += 1; ex[kind].append(f'{os.path.basename(f)[:-4]} {t:.0f}s {w}')
        R[name] = (n, cnt, ex, hours, per)
    print(f'{"odd per 100 lines of talk":42}' + ''.join(f' | {k:>8}' for k in R))
    for kind in sorted({k for r in R.values() for k in r[1]}, key=lambda k: -max(r[1][k] / max(r[0], 1) for r in R.values())):
        print(f'{kind:42}' + ''.join(f' | {100 * r[1][kind] / max(r[0], 1):8.2f}' for r in R.values()))
    print(f'{"ALL":42}' + ''.join(f' | {100 * sum(r[1].values()) / max(r[0], 1):8.2f}' for r in R.values()))
    print(f'{"lines, hours":42}' + ''.join(f' | {r[0]:5d} {r[3]:.0f}' for r in R.values()))
    for s in show:
        for name, r in R.items():
            for kind in r[2]:
                if s in kind:
                    print(f'-- {kind}, {name}: {r[1][kind]}'); print('\n'.join('  ' + x for x in r[2][kind][:: max(1, len(r[2][kind]) // 14)][:14]))
