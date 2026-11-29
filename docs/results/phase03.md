# Phase 03 結果: 表示(LVGL を 3 ターゲットで)と画面スナップショット

- 期間: 2026-11-29 〜 2026-11-29
- prompt: `docs/prompts/phase03.md`(Addendum の有無: あり。Step 0 の承認、SDL の開発用パッケージの入れ方を B に変更)

## Step 0 の結果

調査日: 2026-11-29。出し直しは `scripts/run.sh probe-display` / `probe-lvgl-host` / `probe-lvgl-sdl [秒]` / `probe-lvgl-qemu` / `probe-doc-image`。
調査用のソースは `scripts/probe/lvgl-host/`(CMake)、`scripts/probe/lvgl-qemu/`(ESP-IDF)。画像・ログは `captures/probe-*/`(git 管理外)。

### 調査 1: ビルダーと開発機の表示環境(`probe-display`)

| 項目 | 結果 |
|---|---|
| ビルダー(`esp-idf-v5.5-qemu:5.5.5`、Ubuntu 24.04) | SDL2 の**実行時ライブラリはある**(`libSDL2-2.0.so.0`、QEMU 用)。**開発用(ヘッダ・pkg-config)はない**。コンテナのユーザーは 1000(root ではない) |
| PNG の道具 | ImageMagick・PIL・libpng なし。`zlib.h` はある |
| QEMU 9.2.2 | 表示のバックエンドは `none` と `sdl` だけ |
| ネットワーク | コンテナから GitHub に届く。LVGL の最新のタグは v9.6.0 |
| 開発機 | Wayland のセッション(XWayland の `DISPLAY=:0`、`/tmp/.X11-unix/X0`、`XAUTHORITY` は mutter の Xwayland の認証ファイル) |

### 調査 2: LVGL v9 をホストで動かし、画面を PNG にする(`probe-lvgl-host`)

- LVGL v9.6.0 を CMake の FetchContent で取得し、128×64 の **I1(1bit)の表示**を作って、`lv_refr_now` で 1 回描いた。flush の 1bit のバッファを、自前の小さな PNG 書き出し(zlib の無圧縮ブロック。外部ライブラリなし、約 40 行)で 4 倍の PNG にした
- 結果: 期待どおりの画面(白の文字・枠、黒の背景)。**2 回出した PNG がバイト単位で同じ**(sha256 一致)。時計やアニメーションを使わない限り決定的
- 時間(手元、初回): 取得(git の shallow clone)29 秒、ビルド 39 秒(556 個のオブジェクト)
- ソースの大きさ: git の shallow clone は **515MB**(うち `.git` 312MB)。GitHub のタグの tarball は **111MB**(取得 6.8 秒)。component registry 版を展開すると 204MB
- LVGL のライセンスは MIT
- v9.6 で `lv_obj_remove_flag` は非推奨(警告が出る)。新しい API(`lv_obj_set_<flag>()`)を使う

### 調査 3: ホストの SDL ウィンドウ(`probe-lvgl-sdl`)

- ビルダーに `libsdl2-dev` を足した派生イメージ: 作成 18 秒、増分 **+39.8MB**(ベース 17GB)
- `/tmp/.X11-unix` と `XAUTHORITY` をコンテナに渡すと、LVGL の SDL ドライバ(`lv_sdl_window_create`)のウィンドウが 5 秒間エラーなく動いた。
  ただし Mesa の警告(`Failed to query drm device`、`failed to load driver: iris`)が出る(GPU を渡していないため。ソフトウェア描画になる)
- **ウィンドウが画面に見えたかは未確認**(エージェントは画面を見られない。Step 3 で人が確認する)

### 調査 4: QEMU の仮想パネル(`probe-lvgl-qemu`)

- 依存: `lvgl/lvgl` 9.6.0~1(component registry)、`espressif/esp_lcd_qemu_rgb` 1.0.2(Apache-2.0)。ファームウェアは 487KB(アプリ領域の 32%)。描画と転送(512×256 の RGB565)は QEMU 上で 23〜49ms
- **`-display none` では画面が更新されない**: `esp_lcd_panel_draw_bitmap`(と `esp_lcd_rgb_qemu_refresh`)は QEMU 側の更新完了を busy-wait で待つが、
  表示のバックエンドがないと更新が走らず、タスクのウォッチドッグが出た。フレームバッファに直接書いても `screendump` は真っ黒
- **`-display sdl` + `SDL_VIDEODRIVER=offscreen`(ウィンドウなし)なら動く**: 更新が完了し、monitor の `screendump` で期待どおりの画面(512×256)が取れた。CI でも同じ方法が使える(推定。CI では未実行)
- 仮想パネルのドライバは、QEMU だけにある register(`SYSCON_DATE_REG - 4` が "QEMU")を見て、**実機では `ESP_ERR_NOT_SUPPORTED` を返す**。
  → 同じファームウェアのまま、起動時に「QEMU の仮想パネル → なければ OLED」と選べる(phase01a の「QEMU と実機は同じファームウェア」を保てる)
- ESP-IDF v5.5.5 の `esp_lcd` に SSD1306 のドライバ(高さ 64 / 32)がある。SSD1315 で動くか、I2C アドレス(0x3C は**推定**)は実機でしか確かめられない

### 調査 5: 設計書の PDF に画像を入れる(`probe-doc-image`)

- pandoc + Typst(phase02 の文書用イメージ)で、Markdown の `![説明](path){width=60%}` が Typst の `#figure(image(...))` になり、PDF に入った(0.6 秒)
- `--resource-path=.:build/doc` を付けると、**手書きの章に `screens/boot.png` と書いて、生成物を `build/doc/screens/` から読ませられる**。`lang=ja` なら図の見出しは「図 1」

### 調査 6: CI の時間(U-8)

- 今の CI(main の run 46203140849): builder の取得 127 秒、build 66 秒、test 8 秒、sim-test 5 秒、doc 11 秒。全体 約 3.8 分
- 増える見込み(推定): ホストの LVGL のビルド 約 40 秒、ファームウェアの LVGL のビルド、LVGL の取得(tarball 7 秒)、QEMU の screendump 十数秒。全体で 1〜2 分増える見込み。Step 4・6 で測る

### 決めること(選択肢と推奨)

1. **LVGL の版と取得方法**(依存の追加。新しい ADR) — 推奨: **v9.6.0 に固定。ファームウェアは component manager(`lvgl/lvgl: "9.6.0"`、`dependencies.lock` をコミット)、ホストは FetchContent で GitHub のタグの tarball(URL と SHA256 を固定)**
   - 理由: どちらも各ビルド系の普通のやり方。git の clone(515MB)より tarball(111MB)が軽い
   - 他の選択肢: git submodule(clone が重い、両方で同じソースを使える)/ ホストもファームウェアの `managed_components` を使う(取得は 1 回だが、ホストのビルドがファームウェアの構成に依存する)
   - 版を変えるときは 2 か所(`idf_component.yml` と host の CMake)を同時に変える。`check` で一致を検査する
   - 設定(`lv_conf.h`)は 1 つをホストとファームウェアで共有する(ファームウェアは `CONFIG_LV_CONF_SKIP=n`。**推定**: Step 1・4 で確かめる)
2. **表示の HAL の形** — 推奨: **「128×64 の 1bit のフレームバッファを受け取る出力先」を HAL にし、LVGL との接続は共通コードにする**
   - 共通(core): LVGL の I1 の表示を作り、flush で 1bit のバッファ(1 = 点灯、行ごとに 16 バイト、MSB が左)を HAL の `present()` に渡す。画面(仮の画面)も共通
   - 実装: ホストのメモリ(テスト・スナップショット)、ホストの SDL、QEMU の仮想パネル(RGB565 の 4 倍)、実機の SSD1315(I2C、ページ形式に変換)
   - LVGL の SDL ドライバは使わず、SDL は 1bit のバッファを拡大して出すだけにする。理由: 全ターゲットで同じ描画の経路になり、スナップショットと実機の画面が一致する
3. **SDL の開発用パッケージの入れ方** — 推奨: **A. ADR-0010 のとおり、ビルダーの派生イメージに `libsdl2-dev` を足した新しいタグを作る**
   - A: ADR-0010 の「SDL2 が必要になったら、同じイメージに足す(新しいタグ)」に沿う。CI もそのまま。外部のリポジトリ(builder-esp32)での作業とイメージの公開が要る(**誰が行うかを決めてほしい**)
   - B: このリポジトリの Dockerfile から実行時に派生イメージを作る(phase02 の文書用イメージと同じ形)。外部の作業は要らない。CI で毎回 18 秒ほど増える
4. **QEMU の表示** — 推奨: **`sim` と `sim-test` の QEMU を `-display sdl` で動かし、画面のない環境では `SDL_VIDEODRIVER=offscreen` にする**
   - `sim-test` は monitor の `screendump` で画面を取り、4 分の 1 にしてホストのスナップショットと**画素単位で比べる**(同じ描画の経路なので一致するはず)
   - `sim`(常駐)は、開発機ではウィンドウを出せる(X の受け渡しは Step 3 と同じ)
5. **ファームウェアの表示の選び方** — 推奨: **同じファームウェアで、起動時に QEMU の仮想パネルを試し、`ESP_ERR_NOT_SUPPORTED` なら SSD1315(I2C、SCL=GPIO22、SDA=GPIO23)**
   - 実機の起動ログに I2C のスキャン結果(応答したアドレス)を出し、アドレスを確かめる
6. **スナップショット** — 推奨: タスク `scripts/run.sh snapshot` が `kyou-host` の画面を `build/doc/screens/<名前>.png`(4 倍、1bit)に出す。今回は仮の画面 1 枚
   - 設計書には、手書きの章(`05-display-input.md`)に `![...](screens/<名前>.png)` と書き、`doc` が先に snapshot を作って `--resource-path` で読む
7. **実機の確認手順**(人がすること) — 書き込み(`flash`)の前に承認を取る。人が OLED の画面を目で見て写真を撮り、`monitor` のログ(I2C スキャン、表示の初期化)を残す

### 作業計画(Step 1 以降)

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | LVGL 9.6.0 をホストに取り込み(FetchContent の tarball)、共通の `lv_conf.h`、表示の HAL(`present()`)と LVGL の接続、仮の画面、ホストのメモリの実装。描画を検査する単体テスト。ADR(LVGL の取り込み、HAL の形) | 追加のみ(`kyou-host` の `main` からはまだ呼ばない) | なし |
| 2 | PNG の書き出しと `snapshot` タスク(`build/doc/screens/`) | 追加のみ(新しいタスク。`ci` からは呼ばない) | 1 |
| 3 | SDL の実装と `run-host` のウィンドウ(決定 3 のイメージ、X の受け渡し)。CI はウィンドウなし | 動作変更(`run-host` でウィンドウが開く) | 1 |
| 4 | ファームウェアに LVGL(component manager)と QEMU の仮想パネルの実装。`sim`・`sim-test` を `-display sdl`(offscreen)にし、`sim-test` で screendump とスナップショットを比べる | 動作変更(`sim-test` で画面を確かめる) | 1、2 |
| 5(承認) | 実機の SSD1315(I2C、起動時の選択と I2C スキャン)。書き込み・確認は人の承認の後 | 動作変更 | 4 |
| 6 | 設計書への取り込み(`doc` が snapshot を作り、05 章に画像)、CI に snapshot、U-8 の測り直し、設計書(03・05・08)、`.vscode/tasks.json`、REQ の受け入れ基準と状態 | 動作変更(PDF に画像が入る)+ 文書 | 2(3〜5 がマージ済みならその内容も書く) |

- 順序: 1 をマージ → 2 と 3 は main から並べて作れる(どちらも 1 にだけ依存)→ 2 のマージ後に 4 → 4 のマージ後に 5 → 最後に 6。積むのは最大 1 段
- Step は 6 つ、成果物は「同じ画面を 3 ターゲットに出し、設計書に載せる」の 1 つなので、**分割しない**
- 調査用のタスク・ソース(`probe-*`、`scripts/probe/lvgl-*`)は、phase02 と同じく残す(出し直し用)

## 要約

- LVGL 9.6.0 の同じ画面のコード(`ui/`)で、ホスト(SDL ウィンドウ)・QEMU(仮想パネル)・実機(OLED、SSD1315)に同じ画面が出る。表示の HAL は「128×64 の 1bit のフレームの出力先」(ADR-0013)
- `scripts/run.sh snapshot` で画面を PNG にし、設計書の PDF(6 章)に図として入る。`sim-test` は QEMU の画面とスナップショットを画素単位で比べる

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt | #30 | 文書のみ |
| Step 0 | #31 | 文書のみ(調査用のタスクを含む) |
| Step 1 | #32 | 追加のみ |
| Step 2 | #34(#33 は base が `p03/s1-lvgl-host` のままマージされ main に入らなかったため出し直し) | 追加のみ |
| Step 3 | #35 | 動作変更 |
| Step 4 | #36 | 動作変更 |
| Step 5 | #38 | 動作変更 |
| Step 6 | #40 | 動作変更 + 文書 |
| close | #41 | 文書のみ |

このほか: #37(roadmap に U-13 を追加)、#39(OLED の写真の追加と、全写真の EXIF などの削除。人の指示)。

## REQ 達成状況

| REQ | 結果状態 | 根拠(テスト名・確認手順・ログ) |
|---|---|---|
| [REQ-101](../requirements/REQ-101.md) | verified | SDL ウィンドウ: `scripts/run.sh run-host` を人が目視で確認(2026-11-29)、`Req101_SdlWindow.ShowsTheFrameScaled`(dummy ドライバで 4 倍のウィンドウの画素を読み返す)。単体テスト・run.sh のタスクは phase01a で確認済み |
| [REQ-111](../requirements/REQ-111.md) | verified | PNG: `scripts/run.sh snapshot`(2 回で同じ sha256、`captures/phase03/step2/`)、`Req111_Png.*`、`Req111_Framebuffer.*`。PDF: `scripts/run.sh doc` の 6 章の図、CI の artifact の PDF で確認(#40、run 46209843798、6 ページに 512×256 の画像) |

- 3 ターゲットで同じ画面(prompt の完了条件、ADR-0003): ホスト(SDL、人が目視)、QEMU(`sim-test` で `differing pixels 0`、`captures/sim-test/screen.png`)、実機(OLED、人が目視と写真 `docs/hw/photos/2026-11-29-01-oled-placeholder.jpg`)
- `scripts/run.sh ci` は手元で通り、GitHub Actions も通る(#40 の run 46209843798、5 分 25 秒)

## 判断と理由

- LVGL の取り込みと表示の HAL: [ADR-0013](../adr/0013-lvgl-import-display-hal.md)。LVGL の SDL ドライバは使わず、全ターゲットで同じ 1bit のフレームを HAL に渡す。そのため QEMU の画面とスナップショットが画素単位で一致する
- ホストの SDL: [ADR-0014](../adr/0014-host-builder-sdl.md)。Step 0 では A(ビルダーの新しいタグ)を推奨して承認されたが、人の判断で B(このリポジトリの Dockerfile から実行時に派生イメージ)に変えた(prompt の Addendum)
- QEMU は `-display sdl`(画面がなければ `SDL_VIDEODRIVER=offscreen`)。`-display none` では仮想パネルの更新が戻らない(Step 0 の調査 4)
- QEMU と実機は同じファームウェアのまま。起動時に QEMU の仮想パネルを試し、なければ I2C をスキャンして OLED を使う
- OLED の向きは左右・上下とも反転(推定で決め、実機で人が確認)

- U-8(doc を別ジョブにするか): 測り直した(#36 の CI: 取得 115 秒、build 111 秒、test 47 秒、sim-test 10 秒、doc 9 秒、全体 約 5 分)。増えたのは LVGL のビルド(build・test)で、doc を分けても縮むのは数秒なので 1 ジョブのまま。回路図が入る phase04 で再度測る
- 画面スナップショットは CI の独立したステップにせず、`sim-test`(比べる相手)と `doc`(取り込み)がそれぞれ `snapshot` を呼ぶ(ホストは `test` でビルド済みなので速い)

## 設計書・文書の更新

- 更新: `docs/architecture/05-display-input.md`(6 章: 表示の HAL と実装、起動時の選び方、OLED、スナップショットの節と図)、`03-software.md`(ディレクトリ構成)、`08-build-test-ci.md`(タスク、ホスト用のビルダー、CI の時間)、`09-decisions.md`、[ADR-0013](../adr/0013-lvgl-import-display-hal.md)、[ADR-0014](../adr/0014-host-builder-sdl.md)、`.vscode/tasks.json`、`docs/hw/photos/`
- 未反映(roadmap の「フェーズ未割当の課題」へ): `docs/hw/wiring.md` の「不明・未確認」の OLED の I2C アドレス(0x3C と確認済み)。phase03 の設計書更新範囲の外なので、回路図を作る phase04 で直す(U-14)

## 新規提案 REQ

- なし

## 証拠

- Step 5(実機、人の承認の後に書き込み): 起動ログ `kyou-board i2c scan: 0x3c` → `display: oled ssd1306 i2c 0x3c (scl=22 sda=23)`(`captures/phase03/step5/monitor-2.log`)。
  OLED に仮の画面が正しい向き(左右・上下とも反転の設定)で出ることを人が目視と写真で確認した(2026-11-29、`docs/hw/photos/2026-11-29-01-oled-placeholder.jpg`。EXIF などのメタデータは消してある。元は `captures/phase03/step5/oled-placeholder.jpg`)。
  wiring.md で不明だった I2C アドレスは 0x3C(プルアップ抵抗の有無は不明のまま。内部プルアップも有効にして 400kHz で動いた)
- Step 3: `scripts/run.sh run-host` のウィンドウ(黒地に白の枠と 3 行)が見えることを人が目視で確認した(2026-11-29)。スクリーンショットはなし
- Step 4: `captures/sim-test/screen.png`(QEMU の screendump。スナップショットと差 0 画素)
- Step 6: `captures/phase03/step6-page-*.png`(PDF のページ画像。6 章の図)
- `captures/probe-lvgl-host/`: ホストの画面の PNG(2 回分、同一)
- `captures/probe-lvgl-qemu/`: QEMU の screendump(PPM・PNG)とシリアルログ
- `captures/probe-doc-image/`: 画像を入れた PDF とページ画像
- コミットした証拠: `docs/hw/photos/2026-11-29-01-oled-placeholder.jpg`
- 出し直しに使うスクリプト: `scripts/tasks/probe-display.sh`、`probe-lvgl-host.sh`、`probe-lvgl-sdl.sh`、`probe-lvgl-qemu.sh`、`probe-doc-image.sh`、`scripts/probe/lvgl-host/`、`scripts/probe/lvgl-qemu/`

## 問題・学び

- **#33(Step 2)が main に入らなかった**(phase02 の #16 と同じ): Step 1 のブランチに積んだ #33 が、#32 の main へのマージの 30 秒後に、base が `p03/s1-lvgl-host` のままマージされた。
  リポジトリの設定は今も `delete_branch_on_merge=false`(2026-11-29 に `gh api` で確認)なので、base が付け替わらない。#34 として main に出し直した(U-10)
- #32 は squash ではなくマージコミットで入った(実害なし)
- Step 0 の承認の Addendum を、#31 のマージ前に足せなかった(phase02 と同じ)。Step 1 の PR(#32)で追記した
- 並行する PR(#34・#35・#36)が、results の PR の表と `host/CMakeLists.txt` の同じ行を別々に変えて衝突した。マージ方式に関係なく起きる(U-13)
- **sim-test が CI でだけ不安定だった**: ファームウェアが画面を出し終えたあとでも、QEMU の screendump が真っ黒のことがあった(#36 以降の CI 約 16 回のうち 3 回。この close の #41 も)。
  手元では 8 回とも成功。原因は画面への反映の遅れと推定(QEMU の中は未確認)。一致するまで 1 秒おきに取り直し、何回目で一致したかをログに出すようにした(#43)
- LVGL 9.6 の CMake: 設定ファイルは `LV_BUILD_CONF_PATH`(`LV_CONF_PATH` ではない)。examples・demos・ThorVG を既定でビルドする(975 ステップ → 止めて 515)。`lv_conf.h` の include guard は `LV_CONF_H` でないと「読めていない」警告が出る
- SDL は画面のない環境で見えないドライバ(offscreen)を選ぶことがある。明示されていなければウィンドウなしとして終わるようにした
- 開発機は Wayland(XWayland)。コンテナに X のソケットと `XAUTHORITY` を渡せばウィンドウが出る。GPU は渡さないので `LIBGL_ALWAYS_SOFTWARE=1` で Mesa の警告を抑えた

### ハーネスの観点

- PR: 11 本(prompt、Step 0〜6、Step 2 の出し直し、U-13、写真、close。最大の差分 +498 行(#31、調査用のタスクとソースを含む)、積んだ段数の最大 1)
- マージ待ちで止まった回数: 9 回(prompt、Step 0、Step 1+2、Step 3、Step 4、Step 5、写真、Step 6、close)。長かったもの: なし
- 承認ゲート以外で人の介入が必要だった場面: 回路図を phase04 に分ける指示(#30)、SDL の入れ方の判断の変更(A → B)、SDL ウィンドウと OLED の目視・写真、写真の EXIF の削除の指示、並行 PR の衝突とマージ方式の質問
- 手順書どおりにいかなかった箇所: open-pr の「積む」(#33 の base が付け替わらなかった)、start-phase の Step 0 の Addendum(マージが先)、open-pr の手順 5(results の PR の表)で並行 PR が衝突し、PR 番号を書くための追加のコミットも毎回要った
- ハーネスに反映したこと: harness #28(harness ブランチの運用を任意に、衝突時はマージ用のブランチ。U-12、main へは #29)
- 反映しなかった改善候補: 並行 PR の衝突を減らす(U-13)、積んだ PR の base の付け替え(U-10、リポジトリの設定)。人がハーネスの改善を先に行う予定(2026-11-29)

## 次フェーズへの申し送り

- phase04(回路図): kicad-cli のイメージ(U-3)。回路図が文書に入るときに CI の時間を測り直す(U-8)。wiring.md の OLED の I2C アドレスを 0x3C に直す(U-14)。
  回路図の画像は、画面スナップショットと同じく章から `<名前>.svg` などで参照し、`doc` の `--resource-path` で `build/doc` から読める
- 実機の OLED: SSD1315 は ESP-IDF の SSD1306 ドライバで動く(0x3C、400kHz、内部プルアップ有効)。モジュール上のプルアップ抵抗の有無は不明のまま
- 画面レイアウト・日本語フォント([REQ-001](../requirements/REQ-001.md))は phase08。今の画面は確認用の仮の画面(`Ui::show_placeholder`)
- [REQ-108](../requirements/REQ-108.md) のタグでの Release は `m1` で確認(U-11)。リポジトリの設定(U-10、人)
