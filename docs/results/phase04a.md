# Phase 04a 結果: 成果物定義、組み立て・試し方のガイド、README の先頭、プレリリース

- 期間: 2026-12-12 〜
- prompt: `docs/prompts/phase04a.md`(Addendum の有無: なし)

## Step 0 の結果

調査日: 2026-12-12。親の Step 0(`docs/results/phase04.md`)で決まったことは繰り返さない。

### 調査 1: 開発機(Linux、Python 3.12.3)での esptool の入れ方

| 方法 | 結果 |
|---|---|
| `python3 -m venv <場所>` → `<場所>/bin/pip install esptool` | **使える**(esptool 5.7.0) |
| `python3 -m pip install esptool` | `externally-managed-environment` で拒否される(OS の Python に直接は入れられない) |
| `pipx install esptool` | この開発機の pipx が壊れていて動かない(`No module named 'pipx'`。開発機だけの問題で、直していない) |

- 親の決定 4 は「`pip install` または `pipx install`」だったが、`pip install` を直接実行する形はこの開発機で動かない
- 権限: ユーザーは `dialout` に入っている。**調査時にボードがつながっていなかったので、ポートの名前は未確認**(Step 4 で見る)

### 調査 2: 結合イメージ

- パーティション: `nvs` 0x9000(24KB)、`phy_init` 0xf000(4KB)、`factory` 0x10000(1MB)
- 結合イメージの 0x9000〜0x10000 は**すべて 0xFF**(28,672 バイト)。0x0 から書くと `nvs`(設定の保存領域)も消える。
  今は何も保存していないので害はない。保存を使い始めると(Wi-Fi の設定は phase07、状態は phase09)、**更新のたびに設定が消える** → roadmap の U-16
- 同じ結合(`merge_bin @flash_args`)は、QEMU 用のイメージを作る `scripts/lib/qemu.sh` がすでに使っている(4MB に埋める点だけ違う)

### 調査 3: Release

- リポジトリは公開(PUBLIC)。**`LICENSE` がなく、ファームウェアに入る第三者のソフトウェア(ESP-IDF、LVGL など)のライセンス表示もない**。
  プレリリースが初めての公開の配布になる(今まで公開の Release はない)。決めること 4
- 設計書の表紙のリビジョンは `git describe --always`。注釈付きのタグだけを拾うので、軽量タグの `p04a` では変わらない
- 画面に出る版は `VERSION`(0.1.0)で、プレリリースごとには変わらない。書けたかどうかは画面が出ることで見る

### 調査 4: ガイドの材料

- 写真: 配線だけ(`2026-11-28-03`)と OLED の仮の画面(`2026-11-29-01`)がそのまま使える。**追加の撮影は要らない**。
  組み立て後(`2026-11-28-01`)は画面が今のファームウェアと違う(`0123`)ので、完成の写真には `2026-11-29-01` を使う
- 組み立ての順序: SCL・SDA の線の端(e14、f13)は ESP32 の下に、OLED の電源の線(l2、l3)は OLED の下に隠れる。**線 → ESP32 → OLED の順**で書く
- 注意書きが要ること: OLED のピンの順は、写真のモジュールでは `GND VCC SCL SDA`。順の違うモジュールでは電源が逆になりうるので、印字を見てから挿すように書く
- 困ったときの手がかり: 起動ログに `kyou-board display: oled ...` か `kyou-board display: none`(OLED が見つからない)が出る

### 決めること(選択肢と推奨)

1. **プレリリースのタグ** — 推奨: `p` + フェーズ番号(`p04a`)。`release.yml` のトリガに `p[0-9]*` を足し、このタグのときだけ `--prerelease` を付ける。
   添付は `m*` と同じ 2 つ(設計書 PDF、ファームウェアの zip)と、結合イメージ `kyou-board-<タグ>.bin`(`m*` と draft にも付ける)
2. **結合イメージを作る場所** — 推奨: `build` タスクの最後で `build/firmware/kyou-board-merged.bin` を作り、CI の artifact `firmware` に足す。Release の job は名前を変えて添付するだけ
   - 理由: Release の job にはビルダーがない(取得に約 2.5 分)。PR の CI で毎回作られるので、壊れればすぐ分かる
3. **試す順序とタグの push** — 推奨: Step 4 は draft の Release のイメージで試す → 直したガイドをマージ → **wurly200a がその main にタグ `p04a` を push** → Release を確かめて close の PR に書く
   - close の前にタグを打つのは、公開できたことを close の results に書けるようにするため
   - draft を作る手動実行(`gh workflow run`)は外に公開されないが、Release を作る操作なので、実行の前に承認を取る
4. **ライセンスの表示** — **決めてほしい**。推奨: **A**
   - A: Step 2 で、第三者のライセンス表示を調べて Release に添付する。kyou-board 自身の `LICENSE` は別に決める(roadmap の U-17)
   - B: 両方とも後で決める(U-17)。表示のないままバイナリを公開することになる
   - ESP-IDF(Apache-2.0)と LVGL(MIT)は、再配布のときに表示を求めている。ほかに何が入るかは**未調査**
5. **ガイドの esptool の入れ方**(親の決定 4 の変更) — **確認してほしい**。推奨: **venv に入れる**手順を書く。pipx は「使っている人はそれでもよい(未確認)」と注記する
6. **ガイドの構成** — 推奨: `docs/guide/README.md`(部品、全体の流れ、困ったとき)、`assemble.md`(組み立て)、`flash-and-try.md`(書き込みと試し方)の 3 つ。書き込みは `-p` でポートを指定する形で書く

### 作業計画

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | `docs/deliverables.md` の中身、README の先頭と `## 成果物`(ガイドへのリンクは Step 3) | 文書のみ | なし |
| 2 | `build` で結合イメージ、`release.yml` のプレリリース(決めること 1・2)、ライセンス表示(決めること 4 が A のとき)、`08-build-test-ci.md`。承認を得て draft で確かめる | 動作変更(PR の CI に結合イメージの作成が入る。Release はタグか手動実行のときだけ) | なし |
| 3 | ガイド(決めること 6)、ADR-0016(手元の esptool)、U-14、README からのリンク | 文書のみ | 2(ファイル名) |
| 4(承認) | 人が draft のイメージで、ガイドどおりに書き込んで試す。分かったことでガイドを直す | 文書のみ | 3 |

- Step 1 と 2 は main から並べて作れる。積むのは最大 1 段
- Step 4 のマージ後に `p04a` を公開し、close に進む
