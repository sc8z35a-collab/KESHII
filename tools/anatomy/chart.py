#!/usr/bin/env python3
"""The anatomical chart: puts the pictures of organs3d, cells and the game itself together with their names.
   chart.py <work dir> <out dir> <font dir>     work dir holds table.json, <view>.png, c_<tissue>.png, game1.png, game2.png"""
import base64, json, math, os, sys

W, OUT, FONTS = (os.path.abspath(p) for p in sys.argv[1:4])
T = json.load(open(f'{W}/table.json'))
O = {o['key']: o for o in T['organ']}
PAPER, INK, SOFT, LINE = '#f5f0e6', '#2b2320', '#6d6058', '#9b8a7c'


def uri(name):
    return 'data:image/png;base64,' + base64.b64encode(open(f'{W}/{name}.png', 'rb').read()).decode()


def place(view, at):
    """where a point of the body lies in that view, 0..1 from the left and from the top"""
    yaw, pitch, x0, y0, x1, y1 = T['view'][view]
    a, b = math.radians(yaw), math.radians(pitch)
    x, y, z = at[0], at[1] - 35, at[2]
    x, z = math.cos(a) * x + math.sin(a) * z, -math.sin(a) * x + math.cos(a) * z
    y = math.cos(b) * y - math.sin(b) * z + 35
    return (x - x0) / (x1 - x0), 1 - (y - y0) / (y1 - y0)


def aspect(view):
    v = T['view'][view]
    return (v[4] - v[2]) / (v[5] - v[3])


def figure(view, x, y, h, labels, left=(), wide=250, job=True, size=15, gap=None, title=''):
    """a picture with its leaders. labels: (key or (name, job), point or None); left: those that stand on the left"""
    w = h * aspect(view)
    out = [f'<image href="{uri(view)}" x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}"/>']
    if title:
        out.append(f'<text class="h3" x="{x + w / 2:.1f}" y="{y - 16:.1f}" text-anchor="middle">{title}</text>')
    for side in (0, 1):
        rows = []
        for l in labels:
            key, at = (l, None) if isinstance(l, str) else l
            if (key in left) != (side == 0):
                continue
            o = O.get(key) or {'name': key.split('|')[0], 'job': key.split('|')[1] if '|' in key else '', 'at': at}
            px, py = place(view, at or o['at'])
            rows.append([x + px * w, y + py * h, o['name'], o['job'] if job else ''])
        rows.sort(key=lambda r: r[1])
        step = gap or (size * 2.75 if job else size * 1.55)
        ys = [r[1] for r in rows]
        for _ in range(400):                                    # push the lines of text apart, keep them near what they name
            for i in range(len(ys) - 1):
                if (d := step - (ys[i + 1] - ys[i])) > 0:
                    ys[i] -= d / 2
                    ys[i + 1] += d / 2
            for i, r in enumerate(rows):
                ys[i] += (r[1] - ys[i]) * .01
        tx = x - 34 if side == 0 else x + w + 34
        for r, ty in zip(rows, ys):
            k = 'end' if side == 0 else 'start'
            bend = tx + (26 if side == 0 else -26)
            out.append(f'<path class="lead0" d="M{tx + (6 if side == 0 else -6):.1f} {ty:.1f} L{bend:.1f} {ty:.1f} L{r[0]:.1f} {r[1]:.1f}"/><path class="lead" d="M{tx + (6 if side == 0 else -6):.1f} {ty:.1f} L{bend:.1f} {ty:.1f} L{r[0]:.1f} {r[1]:.1f}"/><circle class="dot" cx="{r[0]:.1f}" cy="{r[1]:.1f}" r="3"/>')
            out.append(f'<text class="nm" x="{tx:.1f}" y="{ty + (0 if r[3] else size * .36):.1f}" font-size="{size}" text-anchor="{k}">{r[2]}</text>')
            if r[3]:
                out.append(f'<text class="jb" x="{tx:.1f}" y="{ty + size * .98:.1f}" font-size="{size * .74:.1f}" text-anchor="{k}">{r[3]}</text>')
    return '\n'.join(out)


def head(n, t, sub):
    return f'<text class="no" x="70" y="96">{n}</text><text class="h1" x="150" y="92">{t}</text><text class="sub" x="152" y="122">{sub}</text><path d="M70 140H1530" class="rule"/>'


def picture(name, x, y, w, h, cap='', note='', clip=True, r=8):
    i = name.replace('_', '')
    s = f'<clipPath id="k{i}{int(x)}"><rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}"/></clipPath>' if clip else ''
    s += f'<image href="{uri(name)}" x="{x}" y="{y}" width="{w}" height="{h}" preserveAspectRatio="xMidYMid slice"' + (f' clip-path="url(#k{i}{int(x)})"' if clip else '') + '/>'
    if clip:
        s += f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="none" stroke="{LINE}" stroke-width="1"/>'
    if cap:
        s += f'<text class="nm" x="{x}" y="{y + h + 24}" font-size="17">{cap}</text>'
    for i, l in enumerate(note.split('\n') if note else []):
        s += f'<text class="jb" x="{x}" y="{y + h + 44 + 18 * i}" font-size="13">{l}</text>'
    return s


LEFT = {'front': {'eye_r', 'lung_r', 'liver', 'gall', 'carotid_r', 'vessel_arm_r', 'thought', 'colon', 'nerve_arm_r', 'skull', '甲状腺|体の燃え方を決める'},
        'deep': {'ear_r', 'kidney_r', 'ureter_r', 'cava', 'ribs', 'nerve_leg_r', 'hip', '副腎|こわい時・つらい時の物質を出す', 'carotid_r', 'spine'}}
P = []
# 1
P.append(('1', '全身図(正面)', '前の皮と筋肉とあばら骨を開いたところ。右と左は、消しゴム本人から見た向きで書いてある。',
          figure('front', 520, 180, 1235, [('thought', [-4, 62.5, 5]), ('skull', [-13.2, 64, 0]), 'eye_l', 'eye_r', ('stem', [0.1, 53.2, -2]), 'tongue', ('だ液を出す所|食べ物をしめらせる', [9.3, 48.6, 0]), 'carotid_l', 'carotid_r', 'larynx',
                 ('甲状腺|体の燃え方を決める', [-2.2, 43.6, 2]), ('vessel_arm_l', [10, 44.6, 1]), ('nerve_arm_r', [-8, 46.6, -2]), 'lung_l', 'lung_r', 'heart', 'aorta' if False else ('aorta', [1.2, 41, 2]), 'liver', 'gall', 'stomach', 'spleen', 'bowel', ('colon', [-11.6, 13, 1]), 'bladder', 'urethra'], LEFT['front'], size=18)))
# 2
P.append(('2', '奥の層と横から', '肺・肝臓・胃・腸を取りのぞくと見える所。右の図は、体の左側から見たところ(左が前)。',
          figure('deep', 270, 180, 1200, ['ear_l', 'ear_r', ('ribs', [-9, 35.2, 5]), ('heart', [3, 35, 4]), ('vessel_lung', [6.2, 37.4, 0]), ('diaphragm', [5, 30.6, 0]), ('aorta', [2.6, 24, -2]), ('cava', [-2.4, 27, -2]), 'pancreas', 'spleen', 'kidney_l', 'kidney_r',
                 ('副腎|こわい時・つらい時の物質を出す', [-7.4, 24.6, -4]), 'ureter_l', 'ureter_r', ('spine', [0, 14, -5]), 'nerve_leg_l', 'nerve_leg_r', ('hip', [-9, 7.4, 0]), 'bladder', 'urethra'], LEFT['deep'], size=14) +
          figure('side', 1120, 180, 1200, [('thought', [6, 63, 2]), 'balance', ('cord_neck', [0, 50, -6]), 'eye_l', 'ear_l', 'lung_l', ('cord_chest', [0, 40, -6.9]), 'stomach', 'spleen', 'kidney_l', ('cord_waist', [0, 14, -6.8]), ('colon', [11, 14, 1]), 'bladder', ('直腸|出す時まで、ためておく', [0, 3, -4.6]), 'heart'],
                 {'eye_l', 'thought', 'stomach', 'colon', 'bladder', 'heart', 'lung_l'}, job=False, size=15)))
# 3
P.append(('3', '頭', '脳は場所ごとに仕事が分かれている。1か所が壊れると、その仕事だけができなくなる。',
          figure('brain', 440, 190, 640, [('thought', [-5, 63, 5.2]), ('motor_l', [-4.6, 66.6, 0.2]), ('motor_r', [8.2, 66, -0.5]), ('sight', [9.4, 61, -4]), ('balance', [4.6, 54.4, -3]), ('stem', [0, 50.8, -4.6]), ('eye_l', [6.6, 55.2, 7]), ('eye_r', [-6.6, 55.2, 7]), ('cord_neck', [0, 47, -5.8]), ('nerve_arm_l', [8, 46.2, -3])],
                 {'thought', 'motor_l', 'eye_r', 'cord_neck'}, size=17) +
          picture('game2a', 70, 910, 700, 330, '脳の横断面(ゲーム画面)', '頭を水平に切ったところ。外側から、ゴム・生きた皮・筋肉・頭の芯・脳。まん中のすき間の奥に海馬と扁桃体がある。') +
          picture('game2b', 830, 910, 700, 330, '目と内耳の高さの横断面(ゲーム画面)', '目は白目・水晶体・網膜まで分かれていて、視神経で脳につながっている。') +
          '<text class="tx" x="70" y="1345">海馬 … ' + O['memory']['job'] + '。失うと、' + O['memory']['lost'] + '。</text><text class="tx" x="70" y="1375">扁桃体 … ' + O['dread']['job'] + '。失うと、' + O['dread']['lost'] + '。</text>'))
# 4
P.append(('4', '血のめぐりと心臓', '赤は心臓から出ていく血、青は心臓へもどる血。血は全部で 2.7 mL。',
          figure('blood', 230, 190, 1100, ['carotid_l', 'carotid_r', 'vessel_arm_l', 'vessel_arm_r', ('vessel_lung', [7, 37, 0]), 'heart', ('aorta', [2.6, 24, -2]), ('cava', [-2.4, 22, -2]), ('腎臓の血管|血をきれいにする所へ送る', [5, 21, -3.6]), ('足の血管|はねる力のもとを送る', [6, 6, -2])], {'carotid_r', 'vessel_arm_r', 'cava', '足の血管|はねる力のもとを送る'}, size=16) +
          figure('heart', 1075, 230, 370, [('心室の壁|厚い筋肉。ちぢんで血を押し出す', [3.4, 34, 5]), ('冠動脈|心臓そのものを養う', [1.2, 36.2, 6]), ('大動脈|', [0.6, 41.5, 2]), ('大静脈|', [-2.2, 41, 0])], {'大静脈|'}, job=False, size=14, title='心臓(拡大)') +
          picture('c_heart', 1010, 760, 235, 235, '心筋', '細胞どうしがつながって\nいっせいにちぢむ') + picture('c_vessel', 1275, 760, 235, 235, '動脈の輪切り', '内側から、うすい膜・波打つ\n弾む膜・筋肉・外の膜') +
          picture('c_blood', 1010, 1090, 235, 235, '血', '赤血球=酸素を運ぶ　白血球=ばい菌\nを食べる　血小板=傷をふさぐ')))
# 5
P.append(('5', '骨と神経', '脳から出た命令は、背骨の後ろの脊髄を通って腕と足へ行き、痛みは同じ道を逆に戻る。',
          figure('bones', 200, 190, 950, [('spine', [0, 20, -5]), ('ribs', [8, 32.4, 5]), ('鎖骨|腕のつけ根を支える', [9, 46, 3]), ('肩甲骨|腕を動かす筋肉がつく', [9, 38, -6]), ('胸骨|心臓の前をふさぐ板', [0, 38, 7]), ('hip', [8, 8.4, 0])], {'胸骨|心臓の前をふさぐ板', 'spine'}, size=15) +
          figure('nerves', 950, 190, 950, [('thought', [-4, 62.5, 5]), ('cord_neck', [0, 49, -6.2]), ('cord_chest', [0, 36, -6.9]), ('cord_waist', [0, 18, -6.8]), 'nerve_arm_l', 'nerve_arm_r', ('あばらの間の神経|', [7, 24.2, -5]), 'nerve_leg_l', 'nerve_leg_r', 'ear_l'], {'nerve_arm_r', 'nerve_leg_r', 'cord_waist', 'cord_chest'}, job=False, size=16) +
          picture('c_bone', 70, 1215, 170, 170, '骨', '') + picture('c_nerve', 270, 1215, 170, 170, '神経細胞', '') + picture('c_sheath', 470, 1215, 170, 170, '神経の輪切り', '') + '<text class="jb" font-size="14" x="670" y="1250">骨 … 輪の形の層が重なり、まん中を血管が通る。</text><text class="jb" font-size="14" x="670" y="1278">神経細胞 … 枝で信号を受け、1本の長い線で次へ送る。</text><text class="jb" font-size="14" x="670" y="1306">神経の輪切り … 線の1本ずつが、しめった膜に巻かれている。切れると、その先は動かず、痛みも来ない。</text>'))
# 6
P.append(('6', '筋肉', '片側は、骨が見えるように筋肉をはずしてある。',
          figure('muscles', 240, 215, 950, [('muscle_chest', [6, 39, 7]), ('muscle_belly', [4, 20, 5]), ('脇腹の筋肉|体をひねる', [13.3, 20, 0]), ('muscle_leg_l', [10, 4, 1]), ('あごの筋肉|かむ', [9.5, 52, 0]), ('tongue', [0, 48.9, 6])], {'tongue'}, size=16, title='前') +
          figure('back', 1030, 215, 950, [('muscle_back', [5, 30, -7]), ('背骨|', [0, 45, -5]), ('肩甲骨|', [-9, 38, -6]), ('左足の筋肉|', [10, 4, 1])], {'muscle_back', '左足の筋肉|'}, size=16, title='後ろ') +
          picture('c_muscle', 70, 1215, 170, 170, '骨格筋', '') + '<text class="jb" font-size="14" x="270" y="1262">骨格筋 … 1本ずつが長い細胞。細かいしま模様の所がすべり合って、ちぢむ。</text><text class="jb" font-size="14" x="270" y="1290">胸の筋肉をけがすると、殴る力がなくなる。背中をけがすると、重い物を持てない。足をけがすると、はねて歩けない。</text>'))
# 7
P.append(('7', '食べ物の通り道', '口 → のど → 食道 → 胃 → 小腸 → 大腸 → 直腸。肝臓・胆のう・すい臓が、途中で液を出す。',
          figure('food', 330, 200, 900, [('tongue', [0, 48.8, 6]), ('だ液を出す所|食べ物をしめらせる', [8.4, 48.4, 0]), ('gullet', [0, 42, -1]), 'liver', 'gall', 'stomach', ('pancreas', [7.4, 24, -2.2]), ('十二指腸|胃液をやわらげ、消化の液とまぜる', [-2.4, 21.6, 1]), ('bowel', [3, 14, 4]), ('colon', [11.5, 14, 1]), ('虫垂|小さな行き止まり', [-8.6, 5.4, 2]), ('直腸|出す時まで、ためておく', [2, 4.5, -4])],
                 {'liver', 'gall', '虫垂|小さな行き止まり', '十二指腸|胃液をやわらげ、消化の液とまぜる', 'tongue'}, size=16) +
          picture('c_bowel', 1130, 210, 380, 380, '小腸の内側', '指のような出っぱりがびっしり並び、栄養を血に取りこむ。') + picture('c_liver', 1130, 700, 380, 380, '肝臓', '六角形の小さな工場の集まり。まわりから入った血が、\nまん中の血管へ流れる間に毒を抜かれる。') +
          '<text class="tx" x="70" y="1190">穴があくと、中身がおなかの中にもれて、時間をかけて腐っていく。すぐには死なないが、熱と痛みが続く。</text>'))
# 8
P.append(('8', '息と、水の通り道', '上は空気、下は尿。どちらかがふさがると、体の中に悪い物がたまっていく。',
          figure('breath', 320, 230, 480, [('larynx', [0, 45, 2]), ('windpipe', [0, 41.5, 1]), ('lung_l', [8, 38, 4]), ('lung_r', [-8, 38, 4]), ('diaphragm', [5, 30.4, 3]), 'heart'], {'lung_r', 'diaphragm'}, size=16, title='息の道') +
          picture('c_lung', 1150, 210, 330, 330, '肺の中', 'うすい壁の小さな袋。壁の中の血が酸素を受け取る。') + picture('c_cartilage', 1150, 630, 200, 200, '気管の壁', '細かい毛が、ほこりを外へはき出す') +
          figure('water', 380, 850, 500, ['kidney_l', 'kidney_r', ('副腎|こわい時・つらい時の物質を出す', [7.4, 24.8, -4]), 'ureter_l', 'ureter_r', 'bladder', ('urethra', [0, 2, 3.3]), ('大動脈|', [2.6, 27, -2]), ('大静脈|', [-2.4, 27, -2])], {'kidney_r', 'ureter_r', 'urethra', '大静脈|'}, size=16, title='水の道') +
          picture('c_kidney', 1150, 920, 330, 330, '腎臓の中', '血管の玉で血をこし、まわりの管で要る物だけを取りもどす。\n残りが尿になる。')))
# 9
P.append(('9', '輪切り', 'ゲームの中で実際に切った切り口。上の図と同じ設計の数値から描いているので、どこを切ってもその場所の臓器が見える。',
          picture('game1', 70, 170, 1460, 560, '縦に切った面', '前から 2.8 mm、4.8 mm、6.8 mm、8.8 mm、11.4 mm、13.2 mm の深さ。') + picture('game2', 70, 830, 1460, 470, '横に切った面', '下からの高さ 61、55、37、27、17、6 mm。')))
# 10
TIS = [('skin', '皮', '外側はかたいゴム。その下に生きた細胞と、血の通う層がある。'), ('retina', '目の奥(網膜)', '光を受ける細胞が、すき間なく並ぶ。'), ('muscle', '骨格筋', '細長い細胞の束。命令が来ると、ちぢむ。'), ('heart', '心筋', '休まず、いっせいにちぢむ。'), ('nerve', '神経細胞', '枝で受けて、線で送る。'), ('blood', '血', '酸素を運ぶ・ばい菌を食べる・傷をふさぐ。'),
       ('bone', '骨', '層が重なってかたい。'), ('lung', '肺', 'うすい袋で酸素を取りこむ。'), ('liver', '肝臓', '毒を消す小さな工場。'), ('kidney', '腎臓', '血をこして尿を作る。'), ('bowel', '小腸', '栄養を取りこむ。'), ('cartilage', '気管', '毛がほこりを外へ運ぶ。')]
s = ''
for i, (k, a, b) in enumerate(TIS):
    s += picture('c_' + k, 70 + (i % 4) * 225, 190 + (i // 4) * 320, 205, 205, a, b if len(b) < 17 else b[:15] + '\n' + b[15:])
bx, by, bw = 1010, 210, 500
s += f'<image href="{uri("c_cell")}" x="{bx}" y="{by}" width="{bw}" height="{bw}"/><text class="h3" x="{bx + bw / 2}" y="{by - 14}" text-anchor="middle">1つの細胞</text>'
for i, (px, py, a, b) in enumerate([(3.4, 3.9, '核', '設計図がしまってある所'), (4.63, 4.42, '核小体', 'たんぱく質を作る機械の部品を作る'), (3.6, 6.4, '小胞体', 'たんぱく質を作って運ぶ'), (7.35, 4.4, 'ゴルジ体', '荷造りして送り出す'), (7.7, 5.9, 'ミトコンドリア', '酸素と栄養から力を作る'), (3.1, 2.0, 'リソソーム', '古い物を分解する'), (3.15, 8.1, '中心体', '細胞が2つに分かれる時に働く'), (1.35, 7.6, '細胞膜', '外と中を分け、出入りを決める'), (5.6, 7.7, '細胞質', '全部をひたしている、とろりとした液')]):
    X, Y, ty = bx + px / 10 * bw, by + py / 10 * bw, 760 + i * 52
    s += f'<circle class="dot" cx="{X}" cy="{Y}" r="11" style="fill:#fff;stroke:{INK}"/><text x="{X}" y="{Y + 5}" text-anchor="middle" font-size="14" class="nm">{i + 1}</text><text class="nm" font-size="17" x="{bx}" y="{ty}">{i + 1}　{a}</text><text class="jb" font-size="13" x="{bx + 150}" y="{ty}">{b}</text>'
P.append(('10', '組織と細胞', '顕微鏡で見たところ。体のどの場所も、このような細胞の集まりでできている。', s))
# 11 what happens without it
rows = ''
order = list(O.values())
for i, o in enumerate(order):
    c, r = i // 28, i % 28
    x, y = 70 + c * 740, 205 + r * 42
    # what the hit does: red ends at once, orange bleeds hard
    m = '#b3261e' if o['key'] in ('stem', 'cord_neck', 'heart', 'aorta', 'windpipe') else '#d9822b' if o['gush'] >= .55 else '#8a9a5b'
    rows += f'<circle cx="{x + 7}" cy="{y - 5}" r="6" fill="{m}"/><text class="nm" font-size="15" x="{x + 24}" y="{y}">{o["name"]}</text><text class="jb" font-size="13" x="{x + 215}" y="{y - 1}">{o["lost"]}</text><path d="M{x} {y + 14}H{x + 715}" stroke="#dcd2c4"/>'
P.append(('11', '失うとどうなるか', 'ゲームの中で実際に起きること。', rows + '<circle cx="77" cy="1425" r="6" fill="#b3261e"/><text class="jb" x="92" y="1430" font-size="14">すぐ命にかかわる</text><circle cx="247" cy="1425" r="6" fill="#d9822b"/><text class="jb" x="262" y="1430" font-size="14">激しく出血する</text><circle cx="397" cy="1425" r="6" fill="#8a9a5b"/><text class="jb" x="412" y="1430" font-size="14">すぐには死なない(働きを失う)</text>'))

css = f'''@font-face{{font-family:S;src:url(file://{FONTS}/serif700.ttf);font-weight:700}}@font-face{{font-family:G;src:url(file://{FONTS}/sans400.ttf);font-weight:400}}@font-face{{font-family:G;src:url(file://{FONTS}/sans700.ttf);font-weight:700}}
@page{{size:1600px 1460px;margin:0}}*{{margin:0}}body{{background:{PAPER}}}svg{{display:block;page-break-after:always;background:{PAPER};font-family:G}}
.h1{{font:700 44px S;fill:{INK}}}.no{{font:700 52px S;fill:#b3261e}}.sub{{font:400 16px G;fill:{SOFT}}}.h3{{font:700 20px S;fill:{INK}}}.nm{{font-family:G;font-weight:700;fill:{INK}}}.jb{{font-family:G;fill:{SOFT}}}.tx{{font:400 16px G;fill:{INK}}}
.rule{{stroke:{INK};stroke-width:1.5}}.lead{{fill:none;stroke:{INK};stroke-width:1}}.lead0{{fill:none;stroke:{PAPER};stroke-width:3;stroke-opacity:.75}}.dot{{fill:{INK};stroke:{PAPER};stroke-width:1}}'''
html = f'<!doctype html><meta charset="utf-8"><title>消しゴムの解剖図</title><style>{css}</style>' + ''.join(f'<svg id="p{n}" width="1600" height="1460" viewBox="0 0 1600 1460" xmlns="http://www.w3.org/2000/svg">{head(n, t, sub)}{body}</svg>' for n, t, sub, body in P)
open(f'{OUT}/chart.html', 'w', encoding='utf8').write(html)
print(len(P), 'plates')
