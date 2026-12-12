# Phase 04 結果: 成果物定義・組み立てと試し方のガイド、回路図(KiCad と ERC)

- 期間: 2026-12-06 〜 2026-12-12
- prompt: `docs/prompts/phase04.md`(Addendum の有無: あり。Step 0 の承認、書き込みを Ubuntu native の今の環境に限定)

## Step 0 の結果

調査日: 2026-12-06。出し直しは `scripts/run.sh probe-esptool`(先に `build`)/ `probe-kicad` / `probe-doc-schematic`(先に `probe-kicad`)。
調査用のソースは `scripts/probe/kicad/gen_sch.py`。出力は `captures/probe-esptool/`、`captures/probe-kicad/`、`captures/probe-doc-schematic/`(git 管理外)。

### 調査 1: 手元の esptool で書き込む道(`probe-esptool`)

- CI の artifact `firmware` は 4 ファイル: `kyou-board.bin`(487KB)、`bootloader/bootloader.bin`(26KB)、`partition_table/partition-table.bin`(3KB)、`flasher_args.json`。
  `flasher_args.json` にオフセット(0x1000 / 0x8000 / 0x10000)と `--flash_mode dio --flash_freq 40m --flash_size 4MB` がある。**この 4 ファイルだけで書き込みの引数がそろう**
- esptool の版(python の公式イメージに pip で入れて確かめた。ホストには入れていない):

  | 版 | コマンド名 | `write_flash`(v4 の綴り) | `write-flash`(v5 の綴り) |
  |---|---|---|---|
  | 4.14.0(ビルダーと同じ、`esptool<5` の最終) | `esptool.py` | 使える | **使えない** |
  | 5.7.0(`pip install esptool` の最新) | `esptool`(`esptool.py` もある) | 使えるが非推奨の警告 | 使える |

- 3 つのファイルを 1 つのイメージ(オフセット 0x0 から書く)に結合できる(v4: `merge_bin`、v5: `merge-bin`)。552,480 バイト。**v4 と v5 の結合の結果はバイト単位で同じ**(sha256 一致)
  → 1 ファイルなら、読者のコマンドは `esptool --chip esp32 -p <ポート> write-flash 0x0 <ファイル>` の 1 行で済む
- **今、公開の Release は 1 つもない**(`gh release list` が空。phase02 の draft は確認後に消した)。タグ `m*` の Release は M1 の完了時。
  CI の artifact は GitHub にログインしないと取れず、90 日で消える。→ **初心者が m1 より前にバイナリを手に入れる道がない**(決めること 3)
- 実機への書き込みは、この調査ではしていない(人の承認を得てから。04a で行う)

### 調査 2: KiCad のイメージ(U-3、`probe-kicad`)

- 公式のイメージ `kicad/kicad`(Docker Hub)。最新は **10.0.8**(2026-10-30)。圧縮 812MB(`-full` は 3D モデル入りで 1,448MB。回路図だけなら要らない)。展開後 2.5GB
- 中身: `kicad-cli` 10.0.8、Python 3.13.5、公式のシンボル 224 ライブラリ(`Connector_Generic`、`power` を含む)、ユーザー `kicad`(uid 1000、`HOME=/home/kicad` にライブラリ表の設定がある)
- `kicad-cli sch erc --exit-code-violations` は、違反があると終了コード 5、無ければ 0。`--format json` もある
- `kicad-cli sch export svg / pdf / netlist` が使える
- 取得の時間は**未測定**(手元にはすでにイメージがあった)。GitHub Actions での取得時間は 04b で測る(推定: 812MB なので数十秒)
- **未確認**: CI のランナーの uid(1001)で動かしたとき、`HOME=/home/kicad`(uid 1000 の持ち物)の設定を読めるか・書けなくて困らないか。手元は uid 1000 で、たまたまイメージのユーザーと同じだった。04b で確かめる

### 調査 3: DevKitC と OLED のシンボル

- Espressif の公式ライブラリ `espressif/kicad-libraries`(最新リリース 4.0.0、2026-11-16)の `symbols/Espressif.kicad_sym`(1 ファイル、959KB)に **`ESP32-DevKitC` のシンボルがある**(38 ピン、フットプリントは `PCM_Espressif:ESP32-DevKitC`)
  - ピン 1〜19 が `3V3, CHIP_PU(EN), VP, VN, 34, 35, 32, 33, 25, 26, 27, 14, 12, GND, 13, D2, D3, CMD, 5V`、20〜38 が `CLK, D0, D1, 15, 2, 0, 4, 16, 17, 5, 18, 19, GND, 21, RX, TX, 22, 23, GND`。
    **`docs/hw/wiring.md` の実物の並び(下側の列、上側の列を右から)と一致する**
  - ライセンス: CC-BY-SA 4.0 に、設計とそこから作ったファイルへの例外を付けたもの(KiCad 公式ライブラリと同じ条件)。シンボルを同梱するなら出所と版とライセンスを書く
- OLED モジュール(4 ピン、I2C)のシンボルは KiCad の公式ライブラリにない(`OLED-128O064D` はパネル単体の 30 ピン)。→ 公式の `Connector_Generic:Conn_01x04` で表せる(値に「OLED 0.96in I2C (SSD1315)」)

### 調査 4: エージェントがテキストで回路図を書けるか(`probe-kicad`)

- `scripts/probe/kicad/gen_sch.py` で、DevKitC(U1)と OLED のコネクタ(J1)の `.kicad_sch` を生成した。線は引かず、ピンの接続点にラベル(SCL・SDA)と電源シンボル(+3V3・GND、`PWR_FLAG`)を置いてつなぎ、使わないピンには no_connect を置いた
- プロジェクトのライブラリ表(`sym-lib-table`。`PCM_Espressif` → `${KIPRJMOD}/Espressif.kicad_sym`)と `.kicad_pro` を置くと:
  - 正しい回路図: **ERC 違反 0 件、終了コード 0**(約 4 秒)
  - OLED の SDA を外した回路図: **エラー 1 件(`pin_not_connected`)、警告 1 件、終了コード 5**
  - ライブラリ表が無いと、`lib_symbol_issues`(ライブラリが設定にない)の警告がシンボルごとに出て、終了コード 5 になる
- ネットリスト: `+3V3 = J1.2, U1.1(3V3)`、`SCL = J1.3, U1.36(GPIO22)`、`SDA = J1.4, U1.37(GPIO23)`、`GND = J1.1, U1.14, U1.32, U1.38`。**wiring.md の接続と一致**
- 見た目: 生成したままでは、電源シンボルとラベルがピンの上に重なって読みにくい(`captures/probe-kicad/ok/preview-1.png`)。人が読む図にするには、配置と線を整える必要がある(決めること 6)

### 調査 5: 回路図を設計書の PDF に入れる(`probe-doc-schematic`)

- `kicad-cli sch export svg` の SVG(771KB)を、今の文書用イメージ(pandoc 3.14 + Typst)の `![...](hw/schematic.svg)` でそのまま PDF に入れられた(0.74 秒)
- 図面の枠(A4)ごと入るので、ページの中で小さい。枠を外す(`--exclude-drawing-sheet`)、白黒(`--black-and-white`)などの出力の調整は 04c で決める
- SVG は出すたびに `<title>` の中の日時だけが違い、ほかはバイト単位で同じ。**日時を消せば決定的**(画面スナップショットと同じく、コミットして CI で一致を確かめる形にできる。[ADR-0015](../adr/0015-committed-screen-snapshots.md))

### 調査 6: CI の時間(U-8)

- CI はすでに領域ごとのジョブ(`areas` / `check` / `program` / `doc`)に分かれている(#47、#49)。U-8 の「doc を別ジョブにするか」はこれで済んでいる
- 直近の main の run(47659535987): `doc` ジョブは全体で 18 秒(`doc` のステップ 10 秒)。`program` はビルダーの取得で約 2.5 分
- 回路図は KiCad のイメージが要るので、ジョブを分ければほかの領域の時間は増えない(決めること 9)

### 決めること(選択肢と推奨)

1. **分割** — 推奨: **prompt の予定どおり 04a / 04b / 04c の 3 つに分ける**(各子の Step は下の作業計画)。対象 REQ は [REQ-112](../requirements/REQ-112.md) を 04b・04c に割り振る(04a は REQ なし。成果物定義とガイド)
2. **成果物定義の中身**(04a で `docs/deliverables.md` に書く) — 推奨:

   | 成果物 | 置き場所 | 提供・更新の時期 | 確かめ方 |
   |---|---|---|---|
   | 製品の紹介(何か、今の姿、写真・画面、今できること) | `README.md` の先頭 | 外から見える動きが変わったフェーズの close | close-phase で、写真・画面・できることが今と一致するかを見る |
   | 組み立て・試し方のガイド(初心者向け) | `docs/guide/` | 部品・配線・書き込み・試し方が変わったフェーズの close | close-phase で、手順と今の配線・ファームウェアが一致するかを見る。書き込みの手順が変わったら、人が実機で試す |
   | ファームウェア(書き込み用のイメージ) | GitHub Release | 決めること 3 | Release に添付があり、ガイドのコマンドで書けるか |
   | 設計書 PDF | CI の artifact(実行ごと)、GitHub Release(`m*`) | マイルストーンのタグ `m*` | Release に添付があるか |
   | 回路図 | `docs/hw/kicad/`(設計書 PDF にも入る) | 配線が変わったフェーズ(04b から) | CI の ERC |
   | 使う人向けのマニュアル | 未定 | phase08 から | — |

3. **ガイドの読者がファームウェアを手に入れる場所** — **決めてほしい**。推奨: **B**
   - A: m1 まで公開しない。ガイドは「手元でビルドする」(Docker とこのリポジトリが要る)か、CI の artifact(ログインが要り、90 日で消える)。初心者には重い
   - **B: 子フェーズ(またはフェーズ)の close ごとに、プレリリースを公開する**(例: タグ `p04a` → GitHub の pre-release)。`release.yml` のトリガにタグを足し、添付に結合イメージ `kyou-board-<タグ>.bin` を足す。
     「途中の今の姿が外から分かる」(workflow.md §2「deliverables.md」)と合い、ガイドがいつも決まった版を指せる
   - C: main への push ごとに、同じ名前のプレリリース(例: `latest`)を上書きする。いつも最新だが、ガイドの手順と版の対応が崩れうる
4. **ガイドの書き込みの手順**(新しい ADR。[ADR-0011](../adr/0011-flash-monitor.md) を補う) — 推奨: **esptool v5(`pip install esptool`、または `pipx install esptool`)で、結合イメージを 0x0 に書く 1 行**
   - `esptool --chip esp32 -p <ポート> write-flash 0x0 kyou-board-<タグ>.bin`。v4 しかない人向けに `write_flash` の綴りを注記する
   - 結合イメージはビルダーの esptool(4.14)の `merge_bin` で作る(CI で作り、Release に添付。開発者向けの `flash` タスクは今のまま)
5. **ガイドの読者の OS** — **決めてほしい**: Linux だけ / Windows・macOS も含める。ポートの名前(`/dev/ttyUSB0`、`COM3`、`/dev/cu.SLAB_USBtoUART`)と、USB シリアル(CP2102N)のドライバ・権限の説明が変わる。
   推奨: 人が実機で確かめられる OS だけを書き、ほかは「未確認」と明記する
6. **回路図を誰がどう描くか** — **決めてほしい**。推奨: **C**
   - A: 人が KiCad の GUI で描く。見た目は良い。エージェントは ERC とネットリストで確かめるだけ
   - B: エージェントの生成スクリプトを正にして、`.kicad_sch` は毎回生成する。差分が読みやすいが、GUI で直すと上書きされる。M2 の基板化と相性が悪い
   - **C: 最初の版はエージェントがテキストで書き(線と配置も整える)、以後は `.kicad_sch` を正として、人が GUI で見た目を整える(任意)**。接続の正しさは ERC と、下のネットリストの検査で CI が確かめる
   - あわせて確かめたいこと: 手元の開発機に KiCad(GUI)が入っているか、入れるか
7. **ライブラリの入れ方**(依存の追加。新しい ADR) — 推奨: **Espressif のライブラリ 4.0.0 から `ESP32-DevKitC` のシンボルだけを取り出し、プロジェクトのライブラリ `docs/hw/kicad/kyou-board.kicad_sym` に同梱する**
   - 出所(リポジトリ・版・ファイル)とライセンス(CC-BY-SA 4.0 と例外)を `docs/hw/kicad/README.md` に書く。CI はネットワークから取らない
   - 他の選択肢: 959KB のファイル全体を同梱 / CI で毎回取得(版を固定しても、ネットワークに依存する)
   - OLED は `Connector_Generic:Conn_01x04`、電源は `power:+3V3`・`power:GND`・`power:PWR_FLAG`(KiCad 公式、イメージに同梱)
   - フットプリントは基板化(M2)まで使わない
8. **KiCad のイメージ**(新しい ADR、U-3) — 推奨: **`kicad/kicad:10.0.8` をタグで固定して、そのまま使う(派生イメージを作らない)**。`-full` は使わない。uid の扱いは 04b で確かめる
9. **CI の領域と、回路図の画像の作り方** — 推奨:
   - 新しい領域 `hw`(`docs/hw/kicad/`)とジョブ `hw`。ステップは `erc`(ERC)と `schematic-check`(コミット済みの SVG が今の回路図と同じか)
   - 回路図の SVG は、画面スナップショットと同じく**日時を消してコミットする**(例: `docs/images/schematic/`)。`doc` ジョブは KiCad のイメージを取らずに済む
   - **ネットリストの検査**: ガイドの接続表(04c で回路図を正にするもの)を、ネットリストから生成する。生成した表もコミットし、CI で一致を確かめる。
     これで「回路図とガイドの接続表が食い違わない」を機械で確かめられる。wiring.md(物理的な配置。列・段)との突き合わせは人が見る
10. **U-8** — 推奨: **閉じる**(CI は領域ごとのジョブになっていて、doc を分ける問題は済んだ。回路図はジョブ `hw` に置く)。04c で `hw` の時間を測って結果を書く
11. **U-14**(wiring.md の I2C アドレスを 0x3C に) — 推奨: **04a のガイドの Step で直す**(ガイドの接続表の正は、その時点では wiring.md なので)
12. **人の確認が要るもの**
    - 04a: ガイドどおりに、手元の esptool で、プレリリースの結合イメージを実機に書き込み、仮の画面が出ることを確かめる(書き込みは承認を得てから)
    - 04b: 回路図と実物(wiring.md・写真)を突き合わせる。決めること 6 が C なら、GUI で見た目を整える(任意)

### 作業計画(子フェーズごと)

子の prompt は前の子を閉じてから作る。下の Step は見込みで、子の prompt で確定する。

**04a: 成果物定義・ガイド・README の先頭**(REQ なし)

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | `docs/deliverables.md` の中身と決めた経緯(決めること 2・3)、README の先頭(製品の今の姿、`## 成果物` の節) | 文書のみ | なし |
| 2 | Release: プレリリースのタグ(決めること 3)と結合イメージの添付、`08-build-test-ci.md` | 動作変更(タグを push したときだけ動く。手動実行の draft で確かめる) | なし |
| 3 | ガイド `docs/guide/`(部品、組み立て、書き込み、試し方、困ったとき)、手元の esptool の ADR、U-14 | 文書のみ | 2(コマンドとファイル名) |
| 4(承認) | 人がプレリリースを作り、ガイドどおりに書き込んで試す。分かったことでガイドを直す | 文書のみ | 3 |

**04b: KiCad のイメージ、OLED までの回路図、CI の ERC**([REQ-112](../requirements/REQ-112.md) の 1 つ目の受け入れ基準)

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | KiCad のイメージ(ADR)、`erc`・`schematic` のタスク、DevKitC のシンボルの取り出しと同梱(ADR)。CI の uid の確認 | 追加のみ(新しいタスク。`ci` からは呼ばない) | なし |
| 2(承認) | OLED までの回路図(`docs/hw/kicad/`)、CI の領域 `hw` と ERC。人が実物と突き合わせる | 動作変更(CI に ERC が入る) | 1 |

**04c: 回路図の設計書への取り込みと、ガイドの接続表の切り替え**([REQ-112](../requirements/REQ-112.md) の 2・3 つ目の受け入れ基準)

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | 回路図の SVG のコミットと `schematic-check`、`04-hardware.md` への取り込み | 動作変更(PDF に回路図が入る) | 04b |
| 2 | ネットリストからガイドの接続表を生成し、CI で一致を確かめる。ガイドの接続表の正を回路図に。U-8 を閉じる、設計書(04・08)、[REQ-112](../requirements/REQ-112.md) の状態 | 動作変更 + 文書 | 1 |

- 積むのは最大 1 段。どの子も Step は 4 つ以下
- 調査用のタスク・ソース(`probe-esptool`、`probe-kicad`、`probe-doc-schematic`、`scripts/probe/kicad/`)は、これまでと同じく残す(出し直し用)

## 要約

成果物定義と、電子工作の初心者向けの組み立て・試し方のガイドを作り、README の先頭を製品の今の姿にした(04a)。OLED までの KiCad の回路図を作り、CI で ERC を通した(04b)。
回路図の画像を設計書の PDF に入れ、ガイドの接続表を回路図から作って CI で確かめるようにした(04c)。作業は 04a・04b・04c に分けた。

## REQ 達成状況

子フェーズの results に根拠を書いた。ここでは一覧だけ。

| REQ | 結果状態 | 根拠 |
|---|---|---|
| [REQ-112](../requirements/REQ-112.md) | verified | `docs/results/phase04b.md`(回路図と ERC)、`docs/results/phase04c.md`(設計書への取り込み、wiring.md との整合) |

## 判断と理由

- 大きいので 04a・04b・04c に分けた(wurly200a の提案と回答、会話、2026-12-06)
- 書き込みを Ubuntu native の今の環境(`scripts/run.sh build` → `flash`)に限定し、手元の esptool の道とプレリリースをやめた(wurly200a の依頼、会話、2026-12-12。prompt の Addendum 2026-12-12)
- 各子フェーズの判断は、それぞれの results と ADR-0016・ADR-0017

## 成果物の更新

- 更新: 製品の紹介(README の先頭)、組み立て・試し方のガイド(`docs/guide/`)、回路図(`docs/hw/kicad/`)、設計書 PDF(回路図)。成果物定義(`docs/deliverables.md`)を作った
- 更新しなかったもの: Release(`m1` で出す)

## 問題・学び

- 子フェーズの results の「問題・学び」を参照。親として: 子に分けたことで、子ごとの Step は 2〜3 つに収まり、どの PR も 1 回の確認でマージできた

## 次フェーズへの申し送り

- phase05(入力と LED): 回路図にボタン・LED を足す(`scripts/run.sh schematic` で画像とガイドの表を書き直してコミット)。ガイドの接続表の生成を、J1 以外の部品にも広げる(`docs/results/phase04c.md`)
- U-16(ライセンスの表示)は `m1` の前に。U-17(`check` で `areas` の outputs を検査)は人の判断
