# Phase 04a 結果: 成果物定義、組み立て・試し方のガイド、README の先頭

- 期間: 2026-12-12 〜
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
