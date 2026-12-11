# Phase 04: 成果物定義・組み立てと試し方のガイド、回路図(KiCad と ERC)

- 作成日: 2026-12-06
- 対象 REQ: [REQ-112](../requirements/REQ-112.md)
- 設計書更新範囲: `docs/architecture/04-hardware.md`(回路図の取り込み、正とする情報)、`docs/architecture/08-build-test-ci.md`(KiCad のタスク・コンテナ・CI の領域・成果物)、
  `docs/architecture/book.yaml`(回路図の画像を取り込む場合)、ADR(KiCad のイメージ、ライブラリの入手、手元の esptool で書き込む道。[ADR-0009](../adr/0009-schematic-source.md)・[ADR-0011](../adr/0011-flash-monitor.md) は書き換えず、新しい ADR で補う)
- 成果物の更新: `docs/deliverables.md` の中身を書く(04a)。その表に載せる成果物のうち、このフェーズで作る・更新するもの:
  README の先頭(04a)、組み立て・試し方のガイド `docs/guide/`(04a で作り、04c で接続表の正を回路図に切り替える)、
  設計書 PDF(回路図が入る)
- 親フェーズ: なし

## 目的

このプロジェクトが何を成果物として、どこに・いつ出すかを決めて書き(`docs/deliverables.md`)、電子工作の初心者が試作機を組み立てて書き込み、動きを試せるガイドを作る。
その後、OLED までの電気的な接続を KiCad の回路図にし、CI で ERC を通し、設計書に取り込む。最後にガイドの接続表の正を回路図に切り替える。

## 前提・既知の事実

- 範囲と順序は合意済み(wurly200a との会話、2026-12-06。`docs/status.md`「task-20261206-deliverables 完了」の節):
  - ガイドが先。最初に、このプロジェクトの成果物定義(Release のタイミング `m*` を含む)、組み立て・試し方のガイド(`docs/guide/`)、README の先頭を製品の今の姿にする
  - ガイドの読者は電子工作の初心者で、esptool で書き込める人。**手元の esptool での書き込みも正式な道にする**(新しい ADR。[ADR-0011](../adr/0011-flash-monitor.md) はコンテナ内の esptool を `flash` タスクの道として決めたもので、ホストに esptool を入れない方針だった)
  - 使う人向けのマニュアルは phase08 から(成果物定義にそう書く)
  - その後に回路図(KiCad と ERC、[REQ-112](../requirements/REQ-112.md)、U-3)。最後にガイドの接続表の正を回路図に切り替える
- README の先頭の書き直しでは、概要の後、「開発の進め方」の前に次の節を入れる(wurly200a の提案、会話、2026-12-06):
  ```markdown
  ## 成果物

  成果物の一覧、置き場所、リリースは [`docs/deliverables.md`](docs/deliverables.md) を参照。
  ```
- 成果物定義の規約は `docs/workflow.md` §2「deliverables.md」。今は骨組みだけで、`scripts/run.sh check` が未記入の警告を出している。埋めたら `<!-- 未記入 -->` を消す。
  決めた経緯には、ユーザー名と根拠と日付を書く(§2「人の書き方」)
- README はプロジェクトのもの。ハーネスの説明は書かず、文書の地図 `docs/README.md` と `docs/workflow.md` にリンクする(task-20261206-readme-ownership、#80、#82)
- Release(phase02、[REQ-108](../requirements/REQ-108.md)。`.github/workflows/release.yml`): タグ `m*` の push で公開の Release。添付は `kyou-board-architecture-<タグ>.pdf` と
  `kyou-board-firmware-<タグ>.zip`(`kyou-board.bin`、ブートローダ、パーティションテーブル、`flasher_args.json`)。手動実行は draft の Release。タグでの Release は未確認(U-11、`m1` で確認)
- 書き込み・モニタ(phase01b、[ADR-0011](../adr/0011-flash-monitor.md)): `scripts/run.sh flash` はコンテナ内の `esptool.py write_flash @flash_args`(再ビルドしない)、`monitor` は常駐タスク。
  ボードは USB(CP2102N、`cp210x`)。自動で書き込みモードに入る(DTR/RTS。phase01b で確認)。フラッシュは 8MB、ファームウェアの設定は 4MB
- 今できること(phase03 まで): ホスト(SDL ウィンドウ)・QEMU・実機の OLED に、同じ LVGL の**確認用の仮の画面**が出る。
  実機の写真は `docs/hw/photos/2026-11-29-01-oled-placeholder.jpg`、画面スナップショットは `docs/images/screens/`(コミット済み、[ADR-0015](../adr/0015-committed-screen-snapshots.md))
- ハードウェア(`docs/hw/wiring.md`、人が確認済み): ESP32-DevKitC-VE(ESP32-WROVER-E)、0.96" 128×64 OLED(I2C、SSD1315)、ブレッドボード サンハヤト SAD-101。
  OLED の SCL = **GPIO22**、SDA = **GPIO23**、VCC = 3V3、GND。タクトスイッチは未配線(phase05)
- 実機の OLED(phase03 Step 5): SSD1315 は ESP-IDF の SSD1306 ドライバで動く。I2C アドレス **0x3C**(実機の I2C スキャンで確認)、400kHz、ESP32 の内部プルアップ有効。
  モジュール上のプルアップ抵抗の有無は**不明**
- 不明(wiring.md): 電源レールの区画の切れ目(印刷線からの推定のみ)、OLED モジュール上のプルアップ抵抗の有無
- 回路図の方針([ADR-0009](../adr/0009-schematic-source.md)): KiCad の回路図(`docs/hw/kicad/`)が電気的な接続の正。wiring.md はブレッドボード上の物理的な配置の記録。食い違ったら回路図が正。
  M2 の JLCPCB 基板はこの回路図から起こす。ERC と PDF/SVG の出力は CI で行う
- 設計書の PDF([ADR-0012](../adr/0012-doc-pdf-typst.md)、phase03 Step 6): pandoc + Typst。画像は章からの相対パスで参照し、`--resource-path` で元の章の場所から探す。
  生成物は `build/doc/` に出せる。図(mermaid)はまだ扱わない
- CI(phase03 の後): ジョブは領域ごと(`areas` → `check` / `program` / `doc`、`.github/ci-areas`、`docs/workflow.md` §5「CI の領域」)。PR では変更のあった領域だけが走る。
  ジョブとステップの並びは `scripts/tasks/ci.sh` の steps と同じにする(`check` が検査する)
- 回路図の受け入れ基準([REQ-112](../requirements/REQ-112.md)): 回路図が `docs/hw/kicad/` にあり CI で ERC が通る / 回路図の PDF/SVG が設計書に自動で取り込まれる / wiring.md と食い違いがない。
  未確定事項: kicad-cli を含むコンテナイメージ、DevKitC のシンボル/フットプリントの入手方法
- このフェーズに移した課題(roadmap の「フェーズ未割当の課題」):
  - U-3: KiCad 用のコンテナイメージ
  - U-8: CI の doc を別ジョブにするか。その後 CI は領域ごとのジョブになった(#47、#49)ので、回路図のタスクをどの領域・ジョブに置くかと、時間を測り直して閉じるかを判断する
  - U-14: wiring.md の「不明・未確認」の OLED の I2C アドレスを 0x3C に直す
- 取り込む `proposed` の REQ: なし(2026-12-06 時点で `proposed` の REQ はない)
- ハーネスの変更は main から切った `harness-change/<slug>` で行う(`docs/workflow.md` §7)。プロジェクト固有のタスク(KiCad の run.sh タスク、CI のステップ・領域)は phase の作業として main に入れる

## Step 0: 調査・計画(ここまでやって止まる)

- 調べること
  - 成果物定義: 載せる成果物の候補(README の製品紹介、組み立て・試し方のガイド、設計書 PDF、ファームウェアのバイナリ、回路図、使う人向けのマニュアル(phase08 から))と、
    それぞれの置き場所・提供の時期(フェーズの close、マイルストーンのタグ `m*`)・確かめ方
  - ガイド:
    - 構成(部品表、組み立て(接続表・写真)、書き込み、動きの試し方、困ったとき)。ファイルの分け方
    - 手元の esptool での書き込み: 読者がバイナリをどこから得るか(Release の zip、CI の artifact、手元のビルド)、`flasher_args.json` からの書き込みコマンド、
      1 つにまとめたイメージ(`esptool merge_bin`)を出すかどうか。esptool の版(v4 の `esptool.py` と v5 の `esptool` のコマンドの違い)
    - 今の Release の zip だけで、ガイドのとおりに書き込めるか(draft の Release で確かめる。書き込みは人の承認を得てから)
    - 試し方: 実機で何が見えれば正しいか(今は仮の画面)。ハードウェアなしで試す道(ホスト・QEMU)をガイドに含めるか
  - README の先頭: 製品の今の姿(写真・画面スナップショット・今できること・まだできないこと)とガイドへの導線
  - KiCad:
    - kicad-cli を含むコンテナイメージ(公式の `kicad/kicad` など)の版・大きさ・取得時間、コンテナのユーザー、ライセンス(U-3)
    - `kicad-cli sch erc` の終了コードと出力(違反があると失敗にできるか)、`kicad-cli sch export svg/pdf`
    - ESP32-DevKitC のシンボルの入手(Espressif の KiCad ライブラリ、自作のシンボル)、OLED モジュールのシンボル(4 ピンのコネクタで表すかなど)。ライセンス。リポジトリへの置き方(同梱・submodule・取得)
    - 回路図ファイルを人とエージェントのどちらが作るか(KiCad の GUI で人が描く / エージェントがテキストで書く / 生成する)。どちらの場合も ERC が通ること
  - 回路図の画像を設計書の PDF に入れる方法(SVG の Typst での扱い、または PDF/PNG)と、文書用イメージとの役割分担
  - CI: 回路図のタスクをどの領域・ジョブに置くか(`.github/ci-areas` に `docs/hw/kicad/` の扱いを足すか)。時間を測る(U-8)
- 決めること(選択肢と推奨を提示)
  - 成果物定義の中身(表の行)
  - ガイドの構成と、手元の esptool で書き込む道(新しい ADR。バイナリの入手先、コマンド、Release の添付を変えるか)
  - KiCad のイメージとライブラリの入れ方(依存の追加。新しい ADR)
  - 回路図の作り方(誰が描くか)と、ERC・画像出力のタスク名・出力先
  - 回路図の画像を設計書に取り込む形
  - U-8 を閉じるか、U-14 をどの Step で直すか
  - 実機・人の確認が要るもの(ガイドどおりの書き込み、回路図と実物の突き合わせ)
- 結果は `docs/results/phase04.md` の「Step 0 の結果」に書く
- 作業計画を提示する。
  下の「子フェーズへの分割(予定)」の 04a〜04c ごとに、範囲・REQ の割り振り・Step(マージ条件と依存する Step)を示す
- PR を出して承認を待つ(マージが承認)

## 子フェーズへの分割(予定)

このフェーズは大きいので、Step 0 の承認後に次の 3 つの子フェーズに分ける(wurly200a の提案と回答、会話、2026-12-06)。
親の Step 0 で全体の調査と決定をまとめて行い、子の prompt にはその結果を「前提・既知の事実」として書く(子の Step 0 は残りの確認だけにする)。
子の prompt は、前の子を閉じてから作る(`docs/procedures/start-phase.md`「Step 0 を終えたとき」)。

<!-- 以下は見込み。範囲と各子の Step は親の Step 0 の作業計画で確定する -->

### 04a: 成果物定義・ガイド・README の先頭(ガイドが先)

- `docs/deliverables.md` の中身(Release のタイミング `m*`、使う人向けのマニュアルは phase08 から、を含む)。決めた経緯。`<!-- 未記入 -->` を消す
- 組み立て・試し方のガイド `docs/guide/`(接続表の正は、この時点では `docs/hw/wiring.md`)。手元の esptool で書き込む道の ADR
- README の先頭を製品の今の姿にし、`## 成果物` の節(上の「前提・既知の事実」の文面)とガイドへのリンクを入れる
- 使えるもの: 初心者がガイドのとおりに組み立て、手元の esptool で書き込み、仮の画面を試せる(人が実機で確かめる。書き込みは承認を得てから)。check の未記入の警告が消える

### 04b: KiCad のイメージ、OLED までの回路図、CI の ERC

- kicad-cli のイメージ(U-3)、ERC と画像出力の run.sh タスク、ライブラリの入手
- ESP32-DevKitC と OLED(I2C: GPIO22/23、3V3、GND)の回路図を `docs/hw/kicad/` に置き、CI で ERC を通す
- 使えるもの: ERC が通る回路図。wiring.md と食い違いがない(人が確認)

### 04c: 回路図の設計書への取り込みと、ガイドの接続表の切り替え

- 回路図の画像を `doc` に差し込む(`04-hardware.md`、`book.yaml`)。ガイドの接続表の正を回路図に切り替える
- wiring.md の整合(U-14)。U-8 の測り直しと判断。設計書(04・08)、ADR、[REQ-112](../requirements/REQ-112.md) の受け入れ基準と状態
- 使えるもの: CI の artifact の PDF に回路図が入り、[REQ-112](../requirements/REQ-112.md) の受け入れ基準を満たす

## 完了条件

親の phase04 は、04a〜04c をすべて閉じたときに閉じる。

- `docs/deliverables.md` が埋まり、check の未記入の警告が出ない
- ガイドのとおりに、手元の esptool で実機に書き込み、仮の画面が出ることを人が確かめた
- README の先頭が製品の今の姿を示し、成果物定義とガイドにリンクしている
- 対象 REQ の受け入れ基準([REQ-112](../requirements/REQ-112.md)):
  - 回路図が `docs/hw/kicad/` にあり、CI で ERC が通る
  - 回路図の PDF/SVG が設計書に自動で取り込まれる
  - wiring.md(ブレッドボード配置)と食い違いがない
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る

## 範囲外

- ボタン・LED の配線と回路図への追加(phase05、[REQ-107](../requirements/REQ-107.md))
- 使う人向けのマニュアル(phase08 から)
- 基板(PCB)のレイアウト、フットプリントの割り当て(M2)
- タグ `m1` での Release の確認(U-11。M1 の完了時)
- 本番の画面レイアウト、日本語フォント(phase08、[REQ-001](../requirements/REQ-001.md))

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する。
     形: ## Addendum YYYY-MM-DD: <見出し> の下に箇条書き。回答・承認は「(<ユーザー名> の回答、#<PR> のコメント、YYYY-MM-DD)」のように、
     @ を付けないユーザー名と根拠を書く(docs/workflow.md §2「人の書き方」) -->

## Addendum 2026-12-06: Step 0 の承認

wurly200a の回答(#91 のコメント、2026-12-06): 決めてほしいこと 1 は B、2〜4 は推奨のとおり。KiCad(GUI)は開発機に入っている。wurly200a が #91 をマージ(2026-12-06)。

承認された内容(詳細は `docs/results/phase04.md`「Step 0 の結果」):

- **分割する**。親 phase04 は傘として残し、04a / 04b / 04c に分ける(子の prompt は前の子を閉じてから作る)
  - 04a: 成果物定義・ガイド・README の先頭(REQ なし)
  - 04b: KiCad のイメージ、OLED までの回路図、CI の ERC — [REQ-112](../requirements/REQ-112.md)(1 つ目の受け入れ基準)
  - 04c: 回路図の設計書への取り込みと、ガイドの接続表の切り替え — [REQ-112](../requirements/REQ-112.md)(2・3 つ目の受け入れ基準)
- 決定 2: 成果物定義の表は results の推奨のとおり
- 決定 3: **B**。子フェーズ(またはフェーズ)の close ごとにプレリリースを公開する(例: タグ `p04a`)。添付に結合イメージ `kyou-board-<タグ>.bin` を足す
- 決定 4: ガイドの書き込みは esptool v5 で結合イメージを 0x0 に書く 1 行(v4 の `write_flash` は注記)。新しい ADR で [ADR-0011](../adr/0011-flash-monitor.md) を補う
- 決定 5: ガイドには、人が実機で確かめた OS だけを書き、ほかは「未確認」と明記する
- 決定 6: **C**。最初の版はエージェントがテキストで書き(線と配置も整える)、以後は `.kicad_sch` を正とし、人が GUI で見た目を整える(任意)。開発機に KiCad(GUI)がある
- 決定 7〜12: 推奨のとおり(DevKitC のシンボルだけを Espressif のライブラリ 4.0.0 から取り出して同梱、`kicad/kicad:10.0.8` を固定、CI の領域 `hw` と SVG のコミット、
  ネットリストからガイドの接続表を生成、U-8 を閉じる(04c で `hw` の時間を測って書く)、U-14 は 04a で直す、人の確認は 04a の書き込みと 04b の突き合わせ)

## Addendum 2026-12-12: 書き込みを Ubuntu native の今の環境に限定

wurly200a の依頼(会話、2026-12-12): 書き込みは Ubuntu native 限定、今の環境と同等にする。

- 手元の esptool で書き込む道(目的・前提・完了条件、Step 0 の決定 4)をやめる。ガイドの書き込みは `scripts/run.sh build` → `flash`([ADR-0011](../adr/0011-flash-monitor.md) のまま)
- 子フェーズの close ごとのプレリリースと結合イメージ(決定 3)をやめる。Release は `m*` のタグだけ
- ガイドの対象 OS(決定 5)は Ubuntu native だけにする
- 完了条件の「手元の esptool で実機に書き込み」は「`scripts/run.sh flash` で実機に書き込み」と読み替える
- 04b・04c と、ほかの決定は変えない
