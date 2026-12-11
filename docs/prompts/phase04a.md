# Phase 04a: 成果物定義、組み立て・試し方のガイド、README の先頭、プレリリース

- 作成日: 2026-12-06
- 対象 REQ: なし(成果物定義とガイド。[REQ-112](../requirements/REQ-112.md) は 04b・04c)
- 設計書更新範囲: `docs/architecture/08-build-test-ci.md`(Release: プレリリースのタグと結合イメージ)、ADR(手元の esptool で書き込む道。[ADR-0011](../adr/0011-flash-monitor.md) は書き換えず、新しい ADR で補う)
- 成果物の更新: `docs/deliverables.md` の中身を書く(Step 1)。README の先頭(Step 1)、ファームウェアのプレリリース(Step 2 で仕組み、close で `p04a` を公開)、
  組み立て・試し方のガイド `docs/guide/`(Step 3 で作り、Step 4 で人が試して直す)
- 親フェーズ: `docs/prompts/phase04.md`(Step 0 の結果: `docs/results/phase04.md`)

## 目的

このプロジェクトの成果物を `docs/deliverables.md` に定め、README の先頭を製品の今の姿にする。
電子工作の初心者が、ガイドのとおりに試作機を組み立て、公開されたファームウェアを手元の esptool で書き込み、動き(今は仮の画面)を試せるようにする。

## 前提・既知の事実

親の Step 0 で決まったこと(`docs/prompts/phase04.md` の Addendum 2026-12-06。wurly200a の回答、#91 のコメント。wurly200a が #91 をマージ、2026-12-06)。再調査しない:

- 成果物定義の表(`docs/results/phase04.md`「決めること 2」): README の製品紹介 / 組み立て・試し方のガイド / ファームウェア(書き込み用のイメージ) / 設計書 PDF / 回路図(04b から) / 使う人向けのマニュアル(phase08 から)。
  それぞれの置き場所・提供の時期・確かめ方は results の表のとおり
- ファームウェアの公開: **子フェーズ(またはフェーズ)の close ごとにプレリリースを公開する**(例: タグ `p04a`)。添付に結合イメージ `kyou-board-<タグ>.bin` を足す。
  今は公開の Release が 1 つもない。タグ `m*` の Release(公開、設計書 PDF とファームウェアの zip)は今のまま
- Release の仕組み(`.github/workflows/release.yml`): タグ `m*` の push で公開の Release、手動実行(`workflow_dispatch`)で draft の Release。`ci.yml` を呼んで同じ実行の artifact を添付する。
  CI の artifact `firmware` は `kyou-board.bin`、`bootloader/bootloader.bin`、`partition_table/partition-table.bin`、`flasher_args.json` の 4 ファイル
- 結合イメージ: ビルダーの esptool(4.14)の `merge_bin` で、`--flash_mode dio --flash_freq 40m --flash_size 4MB` と 0x1000 / 0x8000 / 0x10000 の 3 ファイルから 552,480 バイト(0x0 から書く)。
  esptool 5.7 の `merge-bin` と結果がバイト単位で同じ(`scripts/run.sh probe-esptool`)
- ガイドの書き込み: esptool v5(`pip install esptool` または `pipx install esptool`)で `esptool --chip esp32 -p <ポート> write-flash 0x0 kyou-board-<タグ>.bin` の 1 行。
  v4(`esptool.py`)は `write-flash` が使えず `write_flash` と書く(注記する)。新しい ADR で [ADR-0011](../adr/0011-flash-monitor.md)(開発者の `flash` タスクはコンテナ内の esptool)を補う
- ガイドの対象 OS: 人が実機で確かめた OS だけを書き、ほかは「未確認」と明記する。開発機は Linux(Ubuntu、カーネル 6.8)。ボードの USB シリアルは CP2102N(`cp210x`)。
  書き込み時は DTR/RTS で自動的に書き込みモードに入る(phase01b で確認)
- ガイドの読者: 電子工作の初心者で、esptool で書き込める人。ハードウェアなしで試す道(ホスト・QEMU)はガイドに含めず、開発者向けとして README からリンクする(results の調査 1・決めること 4 の前提)
- ガイドの接続表の正は、この時点では `docs/hw/wiring.md`(04c で回路図から生成した表に切り替える)。U-14(wiring.md の「不明・未確認」の I2C アドレスを 0x3C に直す)をこのフェーズで直す
- ハードウェア(`docs/hw/wiring.md`、人が確認済み): ESP32-DevKitC-VE、0.96" 128×64 OLED(I2C、SSD1315、0x3C)、ブレッドボード サンハヤト SAD-101。
  OLED の GND・VCC(3V3)・SCL(GPIO22)・SDA(GPIO23)。写真は `docs/hw/photos/`(2026-11-28 の組み立て 3 枚、2026-11-29 の OLED の仮の画面 1 枚)。
  不明: 電源レールの区画の切れ目(推定のみ)、OLED モジュール上のプルアップ抵抗の有無
- 今できること: ホスト(SDL)・QEMU・実機の OLED に、同じ**確認用の仮の画面**が出る(画面スナップショットは `docs/images/screens/`)
- README はプロジェクトのもの。概要の後、「開発の進め方」の前に次の節を入れる(wurly200a の提案、会話、2026-12-06):
  ```markdown
  ## 成果物

  成果物の一覧、置き場所、リリースは [`docs/deliverables.md`](docs/deliverables.md) を参照。
  ```
- 成果物定義の規約は `docs/workflow.md` §2「deliverables.md」。埋めたら `<!-- 未記入 -->` を消し、決めた経緯をユーザー名と根拠と日付で書く

## Step 0: 残りの確認(ここまでやって止まる)

- 確かめること
  - プレリリースのタグの形(`p04a` のような子フェーズの ID。`release.yml` のトリガのパターン、`m*` との区別、GitHub の pre-release の印、Release の説明文)
  - 結合イメージを作る場所(CI の `program` ジョブで作って artifact に入れる / `release.yml` の中で作る)と、ファイル名
  - プレリリースを作る手順と、誰がタグを push するか(外に公開する操作なので人)。Step 4 の試しに使うファームウェア(手動実行の draft の Release で試すか、`p04a` を先に打つか)
  - ガイドの構成(ファイルの分け方、写真が足りるか。足りなければ人に撮影を頼む)
  - 開発機(Linux)で、手元の esptool を入れる方法と、ポート・権限(`dialout` など)の今の状態(書き込みはしない)
- 結果は `docs/results/phase04a.md` の「Step 0 の結果」に書き、作業計画(Step ごとにマージ条件と依存する Step)を確定する
- PR を出して承認を待つ(マージが承認)

<!-- 以下は見込み。Step 0 の作業計画で確定する -->

## Step 1: 成果物定義と README の先頭

- やること: `docs/deliverables.md` の中身と決めた経緯(`<!-- 未記入 -->` を消す)。README の先頭を製品の今の姿にする(写真・画面・今できること・まだできないこと)。
  `## 成果物` の節(上の文面)、ガイドへのリンク(ガイドができるまでは置かないか、Step 3 で足す)
- マージ条件: 文書のみ
- 完了確認: `scripts/run.sh ci` が通り、check の未記入の警告が消える

## Step 2: プレリリースと結合イメージ

- やること: `release.yml` にプレリリースのタグのトリガ、結合イメージの作成と添付。`08-build-test-ci.md`
- マージ条件: 動作変更(タグを push したときと手動実行のときだけ動く)
- 完了確認: 手動実行の draft の Release に結合イメージが付く(確かめたら draft は消す)

## Step 3: 組み立て・試し方のガイド

- やること: `docs/guide/`(部品、組み立て、書き込み、試し方、困ったとき)、手元の esptool の ADR、U-14(wiring.md)。README からガイドへのリンク
- マージ条件: 文書のみ
- 完了確認: `scripts/run.sh ci` が通る

## Step 4: ガイドどおりに試す(承認)

- やること: 人が、ガイドどおりに手元の esptool を入れ、公開(または draft)のファームウェアを実機に書き込み、仮の画面が出ることを確かめる。書き込みは承認を得てから。
  分かったことでガイドを直す。確かめた OS と esptool の版をガイドに書く
- マージ条件: 文書のみ
- 完了確認: 人の確認の結果(写真・ログ)が `captures/phase04a/` にあり、results に書かれている

## 完了条件

- `docs/deliverables.md` が埋まり、check の未記入の警告が出ない
- README の先頭が製品の今の姿を示し、成果物定義とガイドにリンクしている
- ガイドのとおりに、手元の esptool で実機に書き込み、仮の画面が出ることを人が確かめた
- close でプレリリース `p04a` を公開する(タグの push は人)
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る

## 範囲外

- 回路図、ERC、設計書への回路図の取り込み(04b・04c)
- ガイドの接続表を回路図から生成すること(04c)
- 使う人向けのマニュアル(phase08 から)
- ハードウェアなし(ホスト・QEMU)の試し方をガイドに書くこと(開発者向けとして README からリンクするだけ)
- 開発者向けの `flash`・`monitor` タスクの変更

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する。
     形: ## Addendum YYYY-MM-DD: <見出し> の下に箇条書き。回答・承認は「(<ユーザー名> の回答、#<PR> のコメント、YYYY-MM-DD)」のように、
     @ を付けないユーザー名と根拠を書く(docs/workflow.md §2「人の書き方」) -->

## Addendum 2026-12-12: 書き込みを Ubuntu native の今の環境に限定

wurly200a の依頼(会話、2026-12-12)。親の Addendum 2026-12-12(`docs/prompts/phase04.md`)のとおり。

- やめること: Step 2(プレリリースと結合イメージ)、手元の esptool の ADR、close での `p04a` の公開、`08-build-test-ci.md` の更新
- ガイドの読者は、Ubuntu native と Docker の環境がある電子工作の初心者。書き込みは `scripts/run.sh build` → `flash`
- 完了条件の「手元の esptool で実機に書き込み」は「`scripts/run.sh flash` で実機に書き込み」と読み替える
- Step は 3 つにする(`docs/results/phase04a.md`「作業計画」): 1 成果物定義と README / 2 ガイドと U-14 / 3(承認)人が試す

## Addendum 2026-12-12: Step 0 の承認

- wurly200a が #93 をマージ(2026-12-12)。範囲の変更と、`docs/results/phase04a.md`「Step 0 の結果」の作業計画(Step 3 つ)のとおりに進める
