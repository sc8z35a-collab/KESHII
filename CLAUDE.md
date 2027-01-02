# KESHII

消しゴム工場の検品係を演じる、横画面専用のリアル調 Android ゲーム(C++20 / Vulkan 1.3)。

## 最初に読むもの
**最初に `docs/STATUS.md` を読む。** 渡した版、残り、次にやること、分かっているバグが書いてある。

1. `docs/STATUS.md` — 現在の状態。
2. `docs/REQUIREMENTS.md` — 指示の原文と実装チェック表。**ここが最優先の仕様。**
3. `docs/DESIGN.md` — 画づくり・ルール・構成。

## 約束ごと
- **APK を渡す前に `docs/PROMISES.md` の全項目を通す。1 つでも通らなければ渡さない。**
- ユーザーから新しい指示が来たら、`docs/REQUIREMENTS.md` に原文を追記し、チェック表に項目を足してから実装する。
- 画面に出してよいのは数字とアイコンだけ。字幕・テロップ・説明文は入れない。
- 対象は POCO F7 / Android 17 以降のみ。古い端末向けの分岐は書かない。
- 数値の正は `native/src/game/rules.h`。

## ビルドと確認
- Linux ヘッドレス版(検証レイヤ付き、画面を PNG に書き出す): `native/` を参照。
- APK: `android/` を参照。
