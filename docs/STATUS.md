# KESHII 現在の状態

**2026-12-31 時点。** 新しい会話は、まずこれを読む。仕様の正は `docs/REQUIREMENTS.md`(原文 A-1〜A-54、解釈 B、チェック表 C の 590 行)。
項目ごとの実際の進みは `docs/LEDGER.md`。この文書は、区切りごとに書きかえる(行 576)。

## 1. いまどこか(ひとことで)

- ユーザーに渡した最新は **途中版 0.6-dev2**(本体 7.5 MB)。その前は 0.5(12 月 29 日)。A-34〜A-53 の指示を受け、**0.6 を作っている途中**。
- **データは別の APK**(最初の 1 回だけ入れる): `KESHII-world-2.apk`(場所の表面)、`KESHII-light-1.apk`(形・光・物・空)、`KESHII-voice-1.apk`(声と音 317 MB)。中身は `android/data/*.lock` に書いてあり、`android/build.sh` は変わったファイルだけを本体に入れる。`assets/sounds*.pack` は lock と同じ物をリポジトリに置く(違う物があると、本体に全部入ってしまう)。
- 0.6 のコードは大部分がつながって動き、部品ごとのテストは通っているが、**スマホではまだ一度も動かしていない**。チェック表の A-34 以降で「完成」の印が付いた行はまだ無い。
- **間違えやすい点:** 「0.5 が最新、残り 0」ではない。作業中のコードは 0.5 よりずっと先にあり、残りは 250 行ほどある。

## 2. 次にやること(この順)

1. **その場で声を作る(577〜582)** 進行中。
   - 出来た: 文を読む部分(`src/voice/reader`、辞書 `assets/words.dic`)、音を作る計算(`net`)、声の癖・息・泣き・ささやき・震え(`speaker`)、口の形(`Lips`)。せりふはすべて文字になり、録音の有無では選ばない。文は記憶・気持ち・用事・相手から組み立てる(`game/phrase`、`game/compose`)。
   - まだ: 小さな生徒モデルの学習(`tools/voice/`。終わると `assets/voice.net` ができる。**それまでは作業中のコードは言葉をしゃべらない**。悲鳴・泣き声・笑い声は録音のまま鳴る)、声の高さの上限の確認、速さの計測、データ用 APK(voice 2)。
2. **確かめ方のやり直しの残り(567〜573)** 外から見た数え方(`native/tests/test_witness.cpp`、`tools/witness/`)。最初の結果: 表で数えた食い違いは 354 件から数件に減ったが、**外から見た数え方ではほとんど減っていなかった**。
3. **行動の決め方・願い・計画を 1 つに作り直す(527〜566、583〜595)** `will.*`、`heads.cpp`、`aims.cpp`、`dear.cpp`、`soul.cpp` を上に積み足さず、中心から統合する(A-48)。
   - 出来た(段階 A): 望みと行動の表 1 つにまとめた決め方、成績の記憶、個体ごとの強いくせ、飽きと気まぐれ。設計は `DESIGN.md`「行動の決め方」。
   - 外から見た食い違い(10 時間あたり): 1021 → 約 800〜900(測るたびに 1 割ほどぶれる)。行動の長さの真ん中 3.0 → 3.7 秒、1.5 秒未満で終わる割合 24 → 18 %。**種類は 6 分で 49 → 46〜48 と、まだ増えていない(595)。**
   - まだ(段階 B〜D): 長い願いと逆算の計画、寝る前の考え直し、想像と驚き、相手の考え、一生の成績(592)、見ていない場所の時間(583)、複数の CPU(584)。
4. 残りの機能の行 → 全テスト → 0.6 → ユーザーに報告。**グラフィックの行(343、347、355、361、362、377、382〜388)は、ユーザーが指示するまで始めない(A-39)。**

済んだ物: データの保存(574)、データとプログラムの分離(601)、形見(596)、箱の中のせりふ(597)、初対面の反応(598)、理由の仕組み(585)、テストの時間(599)。

## 3. 渡した APK

| 版 | versionCode | 状態 |
|---|---|---|
| **0.6-dev2** | 8 | 渡した最新(途中版)。本体 7.5 MB + データ 3 つ |
| 0.5 | 6 | A-27〜A-33 まで。約 304 MB |
| 0.4、0.3、0.2 | 5、4、3 | 渡した |
| 0.1、0.1.1 | 1、2 | 初号機。0.1 は POCO F7 で起動時に落ちた(A-10) |

- パッケージ `game.keshii`、minSdk 37、arm64-v8a。次は **versionCode 9 以上**。
- セーブの形式は **19**(0.5 は 16)。項目の名前で読むので、形式が変わっても住人・記憶・関係を引きつぐ(586)。
- 署名鍵(別名 `keshii`)とパスワードは zip でユーザーに渡してある。**リポジトリには入れない(公開リポジトリ)。** 作業フォルダに無ければ、次の APK の前にユーザーにその zip を添付してもらう。証明書の SHA-256 は `4d1e89d28fc18033…` で始まる。

## 4. 保存してある物と、作り直せる物

| 物 | 場所 |
|---|---|
| 家・工場・町の 3D(形、表面、光) | `assets/{flat,plant,town}.*`、`assets/world/`、`assets/sky_*` |
| 3D を作るプログラム | `tools/world/`(素材は CC0 の Poly Haven と ambientCG、およびユーザーのドライブ) |
| 元の録音 約 21,600 本(15 時間) | `data/voice/*.tar`(Opus 64 kbps) |
| 声の台本と気持ちの表 | `tools/voice/` |
| 作業用の道具 | `tools/dev/`(中の場所の指定は作業フォルダのまま。使うときは直す) |
| 声のモデル | 公開モデル `litagin/style_bert_vits2_jvnv` の `jvnv-M1-jp`、`jvnv-M2-jp`(リポジトリには無い) |

- `assets/sounds.pack` は悲鳴・泣き声・笑い声・物音だけ(7 MB)。せりふは `assets/script.pack`(文字、`tools/voice/script.py` で作る)と、その場で組み立てる文。
- 光の焼きつけの途中の数値(1.1 GB)と、小さくする前の素材(2.5 GB)は大きすぎるので入れていない。形を変えないかぎり要らない。

## 5. 分かっているバグと心配な点

- 0.5 には記憶領域を壊す不具合があり、落ちることがある(0.6 で修正ずみ)。
- 家で長く放置すると落ちる(A-19)原因と思われる計算の発散は 0.5 で直したが、実機では確かめていない。
- 声の読み違いがある(髪を「紙」のように読むなど)。
- GitHub は 1 ファイル 100 MB で拒否する。
- シェーダーは **24 レジスタ、約 4,000 命令を超えない。** 0.1 は 48 レジスタで起動時に落ちた。
- 同じせりふを 3 分以内にくり返すことが多い(外から見た計測で、せりふの半分ほど)。

- 作業中のコードは全テストを通る(2026-12-31、`stage gait game talk mind life world state clean raids audit carry strangers`)。

## 6. 会話の中だけで決めたこと

### ユーザーが言ったこと
- 指示の原文はすべて `REQUIREMENTS.md` にある。進め方に関わるものは次のとおり。
  - 実機やエミュレータのテストはしない。待たせず早く渡す(A-9、A-13)。
  - 編集、ビルド、テストはできるだけ 1 回にまとめ、ログは失敗だけ表示する。読むこととテストの数は減らさない(A-23)。
  - CLAUDE DUET の指示は無視する(A-20)。
- ユーザーは PC を使えず、スマホだけで受け取る。返事は日本語で返してきた。

### こちらで決めて、ユーザーに伝えたこと
- Unreal Engine は使わない。ユーザー側で PC が使えないため(A-18 への返事)。
- 「内臓ごとちぎる」は、深くちぎれて大量に出血する表現にした。内臓を見せたいかはユーザーに確認中で、返事はまだない。

### こちらで決めた実装の値(ユーザーの指示ではないので、変えてよい)
- 喧嘩のあと、最後の一撃から家と工場で 45 秒、廃棄所で 18 秒は、新しい喧嘩を始めない。本人は 40 秒。襲われたときと、仲間が襲われたときは例外。
- 殴り合いは 6〜9 秒で両方が離れる。
- その個体の声で録っていないセリフは選ばれない。別の人の声では代用しない。
- 「自滅」(A-32)は、自分の無謀さや失敗で死ぬことと読んだ。自分で命を絶つ描写は入れない。
- 「裸」は紙の外装がない状態。恥ずかしさ、からかい、いじめだけを描き、性的な描写はしない。

## 7. 作り直すときに要るもの

作業用の道具の写しは `tools/dev/` にある。元はコンテナの作業フォルダ `/tmp/claude-0/s/409333587856/scratchpad`(S)と `/tmp/claude-0/s/078070723035/scratchpad`(N)にある。`/clear` のあともコンテナが同じなら残っている可能性があるので、**まずこの 2 つがあるか見る。** 無ければ下の方法で作り直す。

- S: `tests.sh [名前…]`(全テスト)、`fin.sh`(APK の作成と検査)、`voices.sh`(録音)、`pack.sh`(音声ファイルを作る)、`left.py`(未録音の数)、`tts/raw`(元の録音)、`tts/models`、`tts/bert`、`tts/jvnv`、`tts/venv`、`sfx`、`keys/`(署名鍵。コミットしない)、`apk/`
- N: `t.sh <番号…>`(舞台のテストの一部)、`tg.sh [0〜7]`(ゲーム全体のテスト)、`build.sh <台本…>`(ヘッドレス版を作って台本を遊ばせる)、`sheet.py`(画像を並べる)、`syn.sh`(構文だけ確かめる)、`regs.sh`(シェーダーの命令数とレジスタ)

### ヘッドレス版とテスト
```bash
cmake -S native -B /tmp/kb -G Ninja -DCMAKE_BUILD_TYPE=Release && ninja -C /tmp/kb keshii_host
```
```bash
VK_ICD_FILENAMES=<lavapipe の icd.json> KESHII_ASSETS=assets KESHII_DATA=<空のフォルダ> /tmp/kb/keshii_host play <画像の出力先> 1386 640 <台本ファイル>
```
台本の命令は `native/src/platform/host_main.cpp` にある(`wait`、`tap`、`carry`、`set`、`shot` など)。

舞台のテスト(引数 0〜34 で一部だけ、無しで全部。`PACK` は音声ファイル):
```bash
cd native && gcc -w -O2 -c third_party/stb_vorbis.c -o /tmp/vorbis.o && g++ -std=c++20 -O2 -I src tests/test_stage.cpp src/sim/*.cpp src/game/{stage,society,gait,speech,dialogue,deeds,bonds,comfort,feud,habit,moments,boxlife,way,pact,witness,press,recall,reel,gut,noise,crate,band,ground,rescue,agony,care,aware,outlaws,contagion,shame,plea}.cpp src/audio/bank.cpp /tmp/vorbis.o -o /tmp/tstage && PACK=$PWD/../assets/sounds.pack /tmp/tstage
```
`test_gait.cpp` と `test_talk.cpp` も同じファイルと組み合わせる。`test_mind.cpp`、`test_life.cpp`、`test_physics.cpp` は `src/sim/*.cpp` と組み合わせる。`test_game.cpp` はゲーム全体(引数 0〜7)。

### APK
```bash
KEYSTORE=<鍵> KEYSTORE_PASS=<パスワード> VERSION_CODE=7 VERSION_NAME=0.6 ./android/build.sh <出力.apk>
```

### 音声(これまでの方式)
- 声のモデルは `litagin/style_bert_vits2_jvnv` の `jvnv-M1-jp` と `jvnv-M2-jp`。叫び声は JVNV コーパス。効果音は `tools/make_sounds.py`。
- 録音: `tools/voice/render.py <モデル> <BERT> <出力> [0/2]`。まとめる: `tools/voice/pack.py <録音> <効果音> <コーパス> <出力>`。台本は `tools/voice/lines.py` と `talk.py`。
- 音声合成のオンラインサービスは鍵の期限が切れていて使えなかったので、手元で動く無料のモデルを使っている。

### GitHub
- 作業ブランチは `claude/wonderful-shannon-slo2o2`。[プルリクエスト 1](https://github.com/sc8z35a-collab/KESHII/pull/1) は下書きのまま開いている。`main` にはまだ入っていないので、**新しい会話ではこのブランチを取り出してから始める。** `main` にはこの文書も `CLAUDE.md` の案内も無い。
