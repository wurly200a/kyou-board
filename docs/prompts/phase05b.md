# Phase 05b: 外付けのボタンと LED

- 作成日: 2026-12-12
- 対象 REQ: [REQ-107](../requirements/REQ-107.md)(ボタン・LED の配置を提案し記録する)
- 設計書更新範囲: `docs/architecture/04-hardware.md`(部品の表の入力・出力、回路図)、`docs/architecture/05-display-input.md`(入力の出どころ、LED)、`docs/hw/wiring.md`(配置)、ピンの選定の ADR
- 成果物の更新: 回路図と設計書の PDF(Step 3)、組み立て・試し方のガイド(部品の表、組み立ての手順と接続の表、試し方。Step 3)、README の先頭(できること。Step 3)
- 親フェーズ: `docs/prompts/phase05.md`(Step 0 の結果: `docs/results/phase05.md`)

## 目的

ブレッドボードに外付けのタクトスイッチと LED を足し、05a で作ったボタンのイベントと LED の HAL を実機の GPIO につなぐ。
ピンの選定の理由と配置を記録し、回路図・ガイド・設計書を更新する([REQ-107](../requirements/REQ-107.md))。

## 前提・既知の事実

親の Step 0 で決まったこと(`docs/prompts/phase05.md` の Addendum 2026-12-12。wurly200a の回答、#112 のコメント。wurly200a が #112 をマージ、2026-12-12)と、05a の結果。再調査しない:

- ピンは ESP32 の上側のピン列(20〜38 ピン側。c 段、12〜30 列)から選ぶ。部品はブレッドボードの a4〜f9 のあたりにうまく置きたい(wurly200a の希望)。
  上側で使える候補は **GPIO4・18・19・21**(5・0・2・15 は起動モード、16・17 は WROVER の内部で使う、22・23 は OLED の I2C、1・3 は UART0。`docs/results/phase05.md` の調査 2)
  - 上側のピン列の並び(`docs/hw/wiring.md`): 12 列 GND、13 列 23、14 列 22、15 列 TX、16 列 RX、17 列 21、18 列 GND、19 列 19、20 列 18、21 列 5、22 列 17、23 列 16、24 列 4、25 列 0、26 列 2、27 列 15、…
  - 上側ブロックの 2 列 = GND、3 列 = 3V3(f↔g の溝またぎ)。上側ブロックの a・b 段は、12〜30 列では ESP32 の上側のピンと同じ列
  - GPIO4 は RTC GPIO(ディープスリープから起こせる)。18・19・21 は RTC GPIO ではない
- 回路の考え方(親の推奨 1): ボタンは GPIO と GND の間で、内蔵プルアップ・押すと Low(外付けの抵抗なし)。LED は GPIO → 抵抗 → LED → GND で、High で点灯
- 手元の部品(wurly200a、#112 のコメント): LED は複数の色がかなりの数。抵抗は 330 Ω(3 本)、470 Ω(4 本)、750 Ω(8 本)、1 kΩ(3 本)。タクトスイッチ 1 個
- 05a でできたもの(`docs/results/phase05a.md`):
  - core: `kyou::ButtonEvent`(出どころ `key` / `uart` / `boot`)、`Debouncer`(10 ms × 3 回)、LED の HAL `kyou::Led`、`LedToggle`(押下のたびに反転)
  - ファームウェア: `src/firmware/main/input.*` の入力のタスク(10 ms ごと。UART0 のコマンドと、実機では BOOT ボタン)、LED の代わりの `LogLed`(`kyou-board led: on|off`)。QEMU では GPIO を読まない
  - ログの行の形: `kyou-board input: button press|release (<出どころ>)`、`kyou-board led: on|off`、`kyou-board input: ready (...)`
- 回路図: 変えたら `scripts/run.sh schematic` で画像とガイドの接続表を書き直してコミットする(CI の `schematic-check`。ADR-0017)。
  接続表の生成(`scripts/lib/wiring_table.py`)は今は J1(OLED)だけ。ライブラリ表には `Connector_Generic` が残してある。ボタン・LED・抵抗のシンボルは KiCad 公式(`Switch:SW_Push`、`Device:LED`、`Device:R` の見込み。親の推奨 4)
- 書き込みと動作確認は Ubuntu native の今の環境(`scripts/run.sh build` → `flash` → `monitor`)。人に試してもらう前に、作業ディレクトリをその PR のブランチにしておく(05a の学び)

## Step 0: 調査・計画(ここまでやって止まる)

- **ピン**: GPIO4・18・19・21 から、ボタンと LED に使うものを選ぶ(配置のしやすさ、RTC GPIO かどうか、起動時の状態)。推奨と理由
- **配置**: a4〜f9 のあたりでの、タクトスイッチ・LED・抵抗の穴の位置と、ESP32 のピン・GND への線の経路(wiring.md の形)。タクトスイッチの足の間隔と、どの足どうしがつながっているかは wurly200a の手元の部品で確かめる
- **回路**: LED の色と抵抗の値(電流の目安)
- **ソフトウェア**: 外付けのボタンの出どころの名前(例: `button`)、BOOT と併用するか、LED の GPIO の実装と、ログ(`kyou-board led: ...`)を出し続けるか
- **回路図とガイド**: シンボルの出所、ライブラリ表、接続表の生成の広げ方(部品ごとの表など)、ガイドの組み立ての手順の足し方
- 結果は `docs/results/phase05b.md` の「Step 0 の結果」に書く
- 作業計画は親の計画(`docs/results/phase05.md` の 05b の表)を基に、Step ごとのマージ条件と依存を確かめる
- PR を出して承認を待つ(マージが承認)

## Step 1: ピンの ADR とファームウェア

- やること: ピンの選定の ADR。ファームウェアで外付けのボタン(05a の入力のタスクと `Debouncer`)と LED(GPIO の `Led`)を使う。QEMU では GPIO を読まない・動かさない
- マージ条件: 動作変更(配線がなくても、内蔵プルアップで押されないだけで害がない。LED の GPIO は何もつながっていなければ見えないだけ)
- 完了確認: `scripts/run.sh ci` が通る(`sim-test` は今のまま)

## Step 2: ブレッドボードの配線(承認)

- やること: wurly200a が Step 0 の配置で組み、写真を撮る。エージェントが書き込み、wurly200a がボタンを押して LED が点くことを確かめる。`docs/hw/wiring.md` に配置と写真を記録する
- マージ条件: 文書のみ
- 完了確認: wurly200a の確認(写真、ログ)

## Step 3: 回路図、ガイド、設計書

- やること: 回路図にボタン・LED・抵抗を足し、ERC を通す。接続表の生成を広げ、ガイド(部品の表、組み立ての手順、接続の表、試し方)・設計書(04-hardware、05-display-input)・README の先頭を更新する。[REQ-107](../requirements/REQ-107.md) を verified にする根拠をそろえる
- マージ条件: 文書のみ / 機械的変更(回路図から生成するもの)
- 完了確認: `scripts/run.sh ci` が通る(`erc`、`schematic-check`)。wurly200a がガイドの接続表を実物と見比べる

## 完了条件

- [REQ-107](../requirements/REQ-107.md) の受け入れ基準: ピンの選定の理由が記録され(ADR)、`docs/hw/wiring.md` に配置が記録され、写真で確認されている
- 実機の外付けのボタンを押すと、外付けの LED が反転する
- 回路図にボタン・LED・抵抗が入り、ERC が通り、ガイドの接続表に出ている
- `scripts/run.sh ci` が通る

## 範囲外

- ボタンで「済み」にすること、通知での LED の点け方、長押し(phase08)
- 明るさの調整(PWM)、複数のボタン・LED
- 基板(M2)

## Addendum 2026-12-12: Step 0 の承認と、ブレッドボードの配置図の取り込み

wurly200a の回答(会話、2026-12-12)。wurly200a が #124 をマージ(2026-12-12)。

- ピン: ボタン = **GPIO21**(上側のピン列の 17 列)、LED = **GPIO19**(19 列)。最初の案(ボタン = GPIO4)は、wurly200a の「b24 はもっと近いところを使えないか」で、a4〜f9 に近い順に直した。GPIO4・18 は空けておく
- 配置(`docs/results/phase05b.md` の決めること 2 の表。線の行き先は b17・b19)、赤の LED と 470 Ω、BOOT ボタンと LED のログを残すこと: OK
- **範囲の変更**: [REQ-113](../requirements/REQ-113.md)(ブレッドボードの配置図を作り、回路図と一致するか確かめる)を 05b に入れる(wurly200a: 「まさにこのフェーズで配線を確認したい」)。
  [REQ-113](../requirements/REQ-113.md) を `accepted` → `planned`(phase: 05b)にした。対象 REQ は [REQ-107](../requirements/REQ-107.md) と [REQ-113](../requirements/REQ-113.md)
- 作業計画は 5 Step(results の表): 1 ピンの ADR とファームウェア / 2 回路図 / 3 配置図と CI の照合([REQ-113](../requirements/REQ-113.md)) / 4(承認)配置図を見て配線 / 5 ガイド・設計書・README。
  完了条件に「配置図が配置のテキストから作られ、回路図と一致することを CI が確かめる」を足す。本文の Step 1〜3 は、この 5 Step に読み替える

## Addendum 2026-12-12: 2 個目のボタンと、LED のピンの変更

wurly200a の依頼と回答(会話、2026-12-12)。Step 5(#129)のマージのあと、close の前。

- **範囲の変更**: 外付けのタクトスイッチを 2 個にする([REQ-114](../requirements/REQ-114.md)。作成と同時に planned、phase: 05b)。
  本文の「範囲外」の「複数のボタン・LED」のうち、ボタン 2 個はこのフェーズに入れる。LED は 1 個のまま。
  今の機能では要らないが、機能を足すときに入力が 1 個だけだとできることが限られるので、組み直す今のうちに足す(wurly200a)。
  2 個目の使い道は決めない(確かめるための動きは、1 個目と同じく LED の反転)
- **ピンの変更**(ADR-0018 を新しい ADR で置き換える):
  - SW1(1 個目のボタン)= GPIO21 のまま
  - **SW2(2 個目のボタン)= GPIO19**(上側のピン列の 19 列。LED が空けたピン)
  - **LED = GPIO32**(下側のピン列の 18 列。LED を下側のブロックに移し、出力に使えるいちばん近いピン。14〜17 列は入力専用)。LED → 470 Ω → GND は同じ
  - GPIO4・18 は空けたまま
- **配置**(エージェントが案を図にし、wurly200a が組み直した。写真 `captures/phase05b-wiring/` の IMG_0060・IMG_0061、2026-12-12):
  - SW1 を 1 段上(b5・e5 / b7・e7)、SW2 を b2・e2 / b4・e4(2 列 = GND の側)
  - SW2 → GPIO19 は f4–f9 と b9–b19 の 2 本(9 列でつなぐ。SCL・SDA の線を越えない。b9–b19 は wurly200a が案の d9–d19 から変えた)
  - LED は l9(A)・l10(K)、抵抗は k10・k11 に立てて挿す、l11 → GND のレール、j9–j18 で GPIO32 へ
  - 上側の 3 列の溝またぎの線(f3–g3)は使っていないので外した(wurly200a)
  - LED の向き(長い足が l9)は写真で読めないので、書き込んで点くかで確かめる
- **書き込みの注意**: 今の main のファームウェアは GPIO19 を LED の出力にしている。組み直した基板では SW2 を押すと出力が GND に直結するので、
  新しいファームウェアができるまで、組み直した基板には書き込まない
- **作業計画**: Step 6 を足す。1 つの PR で、ピンの ADR、ファームウェア(2 個目のボタン、出どころ `button2`。LED のピン)、回路図(SW2、LED のピン)、
  配置のテキストと図、`docs/hw/wiring.md`、ガイド・設計書を更新する。そのあと Step 7(承認)として、エージェントが書き込み、
  wurly200a が 2 個のボタンで LED が反転することを確かめ、wiring.md に記録する(Step 6 の PR に含めてよい)。
  完了条件に [REQ-114](../requirements/REQ-114.md) の受け入れ基準を足す

