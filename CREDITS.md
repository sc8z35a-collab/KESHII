# 素材の出どころ

| 素材 | 作者 / 配布元 | ライセンス |
|---|---|---|
| テクスチャ、3D モデル、HDRI(Qwantani Dawn、Kloofendal Misty Morning Pure Sky ほか) | [Poly Haven](https://polyhaven.com) | CC0 |
| 段ボール、紙、金属、錆、指紋、傷、汚れなどのテクスチャ | [ambientCG](https://ambientcg.com) | CC0 |
| 画面の数字の書体 Barlow Condensed | The Barlow Project Authors | SIL Open Font License 1.1 |
| 「自分の」の 3 文字の書体 IPA ゴシック | 情報処理推進機構(IPA) | IPA フォントライセンス v1.0 |
| 消しゴムたちの日本語の声(`assets/voice.net`。ゲームの中でその場で作る) | 音声合成 [Style-Bert-VITS2](https://github.com/litagin02/Style-Bert-VITS2) と声のモデル [style_bert_vits2_jvnv](https://huggingface.co/litagin/style_bert_vits2_jvnv)(litagin 氏)の `jvnv-M1-jp`・`jvnv-M2-jp` を先生にして、小さなモデルを自作・学習。音に戻す部分は [Vocos](https://github.com/gemelo-ai/vocos) の方式 | 先生のモデルは CC BY-SA 4.0、Vocos は MIT |
| 文の読み方(`assets/words.dic`、`native/third_party/openjtalk`) | [Open JTalk](https://open-jtalk.sp.nitech.ac.jp/) と NAIST-jdic | 修正 BSD(`COPYING`、`COPYING.naist-jdic`) |
| 叫び、泣き声、笑い声、ため息など(578 本) | [JVNV コーパス](https://sites.google.com/site/shinnosuketakamichi/research-topics/jvnv_corpus)(Xin, Jiang, Takamichi, Saito, Aizawa, Saruwatari)の男性話者 M1・M2 から、言葉のない部分を切り出して音量と長さを調整 | CC BY-SA 4.0 |
| Ogg Vorbis の読み取り `native/third_party/stb_vorbis.c` | Sean Barrett ほか | パブリックドメイン / MIT |

背景は、これらの素材を Blender(Cycles)で並べて光をあて、描き出したものです。
消しゴム、手、顔、血液、アイコン、プログラム、効果音と環境音(`tools/make_sounds.py` の合成)はこのプロジェクトで作ったものです。

`assets/voice.net` と `assets/sounds.pack` の声と、見本の `docs/voice/reference.mp3` は、もとのライセンスを引き継いで
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) で配布します。声は AI が合成したもので、実在の人がこのゲームのために話したものではありません。
