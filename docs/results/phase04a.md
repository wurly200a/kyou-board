# Phase 04a 結果: 成果物定義、組み立て・試し方のガイド、README の先頭

- 期間: 2026-12-12 〜 2026-12-12
- prompt: `docs/prompts/phase04a.md`(Addendum の有無: あり。書き込みを Ubuntu native の今の環境に限定)

## Step 0 の結果

調査日: 2026-12-12。

### 範囲の変更

書き込みは「Ubuntu native 限定、今の環境と同等」にする(wurly200a の依頼、会話、2026-12-12)。これを次のように解釈した(#93 のマージで承認とする):

- ガイドの書き込みは、開発者と同じ `scripts/run.sh build` → `scripts/run.sh flash`(Docker のビルダーコンテナ。[ADR-0011](../adr/0011-flash-monitor.md) のまま)
- やめること: 手元の esptool の道とその ADR、結合イメージ、子フェーズの close ごとのプレリリース(親の Step 0 の決定 3・4)。親の決定 5(OS)は Ubuntu native だけにする
- Release は今のまま(`m*` のタグ)。04b・04c には影響しない

### 調査 1: 今の環境(ガイドの前提として書く)

| 項目 | 値 |
|---|---|
| OS | Ubuntu 24.04.5 LTS、native(仮想環境ではない。`systemd-detect-virt` が `none`) |
| Docker | 28.2.2。ユーザーは `docker` グループに入っている |
| git | 2.43.0 |
| ビルダーイメージ | 展開後 17GB。**認証なしで取得できる**(ghcr.io のマニフェストが HTTP 200) |

- 調査時にボードがつながっていなかったので、書き込みとポートの検出は Step 3 で確かめる

### 調査 2: ガイドの材料

- 写真: 配線だけ(`docs/hw/photos/2026-11-28-03-wires-only.jpg`)と OLED の仮の画面(`2026-11-29-01-oled-placeholder.jpg`)が使える。**追加の撮影は要らない**。
  組み立て後(`2026-11-28-01`)は画面が今のファームウェアと違う(`0123`)ので、完成の写真には `2026-11-29-01` を使う
- 組み立ての順序: SCL・SDA の線の端(e14、f13)は ESP32 の下に、OLED の電源の線(l2、l3)は OLED の下に隠れる。**線 → ESP32 → OLED の順**で書く
- 注意書きが要ること: OLED のピンの順は、写真のモジュールでは `GND VCC SCL SDA`。順の違うモジュールでは電源が逆になりうるので、印字を見てから挿すように書く
- 困ったときの手がかり: 起動ログ(`scripts/run.sh monitor`)に `kyou-board display: oled ...` か `kyou-board display: none`(OLED が見つからない)が出る

### 決めること(推奨)

- **ガイドの構成**: `docs/guide/README.md`(部品、必要な環境、全体の流れ、困ったとき)、`assemble.md`(組み立て)、`flash-and-try.md`(書き込みと試し方)の 3 つ
- **成果物定義**: 親の Step 0 の表のうち、ファームウェアの提供を「GitHub Release(`m*`)」にする。それより前は、ガイドのとおりに自分でビルドする

### 作業計画

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | `docs/deliverables.md` の中身、README の先頭と `## 成果物`(ガイドへのリンクは Step 2) | 文書のみ | なし |
| 2 | ガイド `docs/guide/`、U-14(wiring.md の I2C アドレス)、README からのリンク | 文書のみ | 1(同じ README を変えるため) |
| 3(承認) | 人がガイドどおりに組み立て・書き込みを試す。分かったことでガイドを直す | 文書のみ | 2 |

## 要約

成果物定義(`docs/deliverables.md`)と、電子工作の初心者向けの組み立て・試し方のガイド(`docs/guide/`)を作り、README の先頭を製品の今の姿にした。
ガイドの書き込みの手順で実機に書き込み、OLED に仮の画面が出ることを wurly200a が確かめた。組み立ての手順を最初から試すことはしていない。

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt(phase04 の Step 0 の承認の記録を含む) | #92 | 文書のみ |
| Step 0(範囲の変更の Addendum を含む) | #93 | 文書のみ |
| Step 1 | #94 | 文書のみ |
| Step 2 | #95 | 文書のみ |
| Step 3 | #96 | 文書のみ |

すべて wurly200a がマージ(2026-12-12)。

## REQ 達成状況

対象 REQ なし。完了条件(prompt と Addendum 2026-12-12)の結果:

| 完了条件 | 結果 | 根拠 |
|---|---|---|
| `docs/deliverables.md` が埋まり、check の警告が出ない | 達成 | `logs/check.log`(0 error、0 warning) |
| README の先頭が今の姿を示し、成果物定義とガイドにリンクしている | 達成 | #94、#95 |
| ガイドのとおりに `scripts/run.sh flash` で書き込み、仮の画面が出ることを人が確かめた | 達成 | wurly200a が書き込みを実行し、OLED の画面を目で確認(会話、2026-12-12)。`captures/phase04a/flash.log`、`monitor.log` |
| `scripts/run.sh ci` と GitHub Actions が通る | 達成 | `logs/ci.log`、#96 の CI |

## 判断と理由

- 書き込みを Ubuntu native の今の環境(`scripts/run.sh build` → `flash`)に限定した(wurly200a の依頼、会話、2026-12-12。wurly200a が #93 をマージ)。
  esptool を手元に入れる手順、結合イメージ、プレリリースが要らなくなり、Step は 4 つから 3 つになった
- 組み立てのページを最初から試さないまま閉じる(wurly200a は組み立て済みのまま試した。会話、2026-12-12)。完了条件は書き込みと画面の確認なので満たしている

## 設計書・文書の更新

- 更新: `README.md`、`docs/deliverables.md`、`docs/guide/`(新規)、`docs/hw/wiring.md`(OLED の I2C アドレス = U-14、ESP32 の上側のピンは c 段)
- 未反映: なし

## 成果物の更新

- 更新: 製品の紹介(`README.md` の先頭)、組み立て・試し方のガイド(`docs/guide/`)
- 更新しなかったもの: なし(回路図は 04b、設計書 PDF とファームウェアの Release は `m1`)

## 新規提案 REQ

- なし

## 証拠

- `captures/phase04a/`: 書き込みのログ(`flash.log`)、起動ログ(`monitor.log`)(git 管理外)
- コミットした証拠: なし(今回の画面の写真は撮っていない。同じ画面の写真は `docs/hw/photos/2026-11-29-01-oled-placeholder.jpg`)

## 問題・学び

- ボードが認識されなかった。カーネルのログは `device descriptor read/64, error -71`(USB の通信エラー)で、**USB ケーブルを替えたら直った**。ガイドの「困ったとき」に書いた
- wiring.md の ESP32 の上側のピンの段(d 段)が実物(c 段)と違っていた。ガイドを書くために写真を見直して気づいた。同じ列はつながっているので、電気的な影響はなかった

### ハーネスの観点

- PR: 6 本(prompt、Step 0〜3、close。最大の差分 +193 行(#95)、積んだ段数の最大 0)
- マージ待ちで止まった回数: 6 回(すべての PR)。長かったもの: #92(prompt。作成から 5 日)
- 承認ゲート以外で人の介入が必要だった場面: 書き込みの範囲の変更の指示、実機での書き込みと目視、USB ケーブルの交換
- 手順書どおりにいかなかった箇所: なし
- ハーネスに反映したこと: なし
- 反映しなかった改善候補: なし

## 次フェーズへの申し送り

- 04b: KiCad のイメージを CI で取得する時間と、CI の uid(1001)で KiCad の設定を読めるかが未確認(`docs/results/phase04.md` 調査 2)
- 04b: 回路図の最初の版はエージェントがテキストで書く。`scripts/probe/kicad/gen_sch.py` は ERC が通るが、図は読みにくい
- 04c: ガイドの接続表(`docs/guide/assemble.md`「接続の表」)を、回路図から生成した表に切り替える
- 最初の公開の Release(`m1`)の前に、ライセンスの表示を決める(U-16)
