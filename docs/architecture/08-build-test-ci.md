---
reqs: [REQ-101, REQ-103, REQ-104, REQ-105, REQ-106, REQ-108, REQ-109, REQ-111, REQ-112, REQ-005, REQ-110, REQ-115, REQ-020, REQ-021, REQ-012, REQ-013, REQ-008, REQ-014, REQ-015, REQ-018]
state: draft
---

# 9. ビルド・テスト・CI

## 実行の窓口

- すべての実行は `scripts/run.sh <task>` 経由。ログは `logs/<task>.log`。
- CI(GitHub Actions)の各ステップも `scripts/run.sh <task>` で、並びは `scripts/tasks/ci.sh` と同じ。手元の `scripts/run.sh ci` が通れば CI も通る。
- ci の手順: `check` → `secret-scan` → `test` → `snapshot-check` → `build` → `notices` → `sim-test` → `trace` → `doc` → `site` → `erc` → `schematic-check` → `enclosure-check` → `enclosure`。

### CI のジョブ

ジョブは領域ごとに分かれ、並んで走る(`.github/ci-areas`、docs/workflow.md §5「CI の領域」)。
PR では変更のあった領域のジョブだけが走り、ほかは skipped になる。main への push と Release では全部が走る。

| ジョブ | 走るとき | 中身 |
|---|---|---|
| `areas` | 常に | 変更のあった領域を決める |
| `check` | 常に | `check`、`secret-scan` |
| `program` | `src/` などが変わったとき | ビルダーイメージの取得(別ステップ)、`test` 〜 `sim-test`、ファームウェア |
| `doc` | `docs/`、`site/` などが変わったとき | `trace`、`doc`(設計書の PDF)、`site`(サイトが作れるか、リンク切れがないか)。ビルダーは使わない |
| `hw` | `docs/hw/kicad/`、`docs/images/schematic/`、`docs/guide/assemble.md` が変わったとき | KiCad のイメージの取得、`erc`、`schematic-check` |
| `enclosure` | `enclosure/`、`docker/enclosure/`、`docs/images/enclosure/`、`docs/hw/breadboard.toml` が変わったとき | 筐体のイメージの取得(別ステップ)、`enclosure-check`、`enclosure`(STEP・STL を artifact に) |
| `checkpoint` | 常に | ほかのジョブが、走るべきときに走って通ったかを確かめる |

### 所要時間の目安

| 測ったとき | 内訳 | 合計 |
|---|---|---|
| 2026-11-29、PR #36 | イメージの取得 115 秒、build 111 秒、test 47 秒、sim-test 10 秒、doc 9 秒 | 約 5 分 |
| phase02、#21 | build 65 秒、test 10 秒 | 約 3.5 分(phase03 で LVGL のビルドが増えた) |
| #101 の `hw` | KiCad のイメージの取得 19 秒、`erc` 9 秒 | ジョブ全体 32 秒(ほかのジョブと並ぶので、全体の時間は延びない) |

- ビルダーイメージは展開後に約 16GB あるが、GitHub の標準ランナー(ubuntu-latest)は空きが 87GB あり、そのまま取得できる(2026-11-28 確認)。

## タスク(phase04b 時点)

| タスク | 内容 | 出力 |
|---|---|---|
| `build-host` | ホスト用にビルド(CMake + Ninja、ホスト用のビルダー内) | `build/host/` |
| `run-host` | ホストの実行ファイルを実行。開発機では SDL のウィンドウに画面を出す(X を渡す。`--seconds N` で自動で閉じる) | ログに hello の行 |
| `test` | ホストの単体テスト(GoogleTest、ctest) | テスト結果 |
| `snapshot` | 画面スナップショットを描き直す(各画面を 4 倍の 1bit PNG に)。画面を変えたら実行してコミットする | `docs/images/screens/<名前>.png` |
| `snapshot-check` | コミット済みの画面スナップショットが、今のソースで描いたものと同じか(違えば失敗) | 終了コード |
| `build` | ファームウェアのビルド(`idf.py`、コンテナ内)。`.env.local` の go-han の接続先とトークンを `build/secrets/` に渡す(ADR-0024、ADR-0034)。Wi-Fi の値は使わない(ADR-0037)。`sdkconfig.defaults` が新しければ `sdkconfig` を作り直す | `build/firmware/` |
| `notices` | ファームウェアに入る第三者のライセンス表示を作る。`.map` と表(`src/firmware/third_party.toml`)を突き合わせ、表にないアーカイブがあれば失敗する(ADR-0029) | `build/firmware/THIRD-PARTY-NOTICES.txt` |
| `secret-scan` | `.env.local` が git に無視され、その値(Wi-Fi、go-han)が追跡中のファイル・これから足すファイル・履歴にないこと、CI が認証情報を持たないことを確かめる(値は表示しない。ADR-0024) | 終了コード |
| `sim`(常駐) | QEMU でファームウェアを動かし続ける。開発機では仮想パネルのウィンドウも出す。時刻はコンテナの中の SNTP サーバで合わせる。停止は `run.sh stop sim` | `logs/sim.log` |
| `sim-test` | QEMU のスモークテスト(hello の行が出て、open_eth で IP を得て時刻が同期し、仮想パネルの画面が、前の晩の知らせ → 「済み」 → 取り消しの順にコミット済みのスナップショットと画素単位で一致し、タスクのスタックの残りが下限以上なら成功) | 終了コード、`captures/sim-test/` の PNG |
| `flash` | 実機に書き込む(`esptool.py write_flash @flash_args`、コンテナ内。再ビルドしない。モニタが動いていれば止める) | 終了コード |
| `monitor`(常駐) | 実機のシリアルログを読み続ける(起動時にリセット。`--no-reset` も可)。停止は `run.sh stop monitor` | `logs/monitor.log` |
| `backup-flash` | 実機のフラッシュを読み出す(読み取りのみ。既定 8MB) | `CAPTURE_DIR` の `.bin` |
| `erc` | 回路図の ERC(KiCad の公式イメージ `kicad/kicad:10.0.8`、手元の uid。違反があれば失敗。ADR-0016) | 終了コード、`captures/erc/erc.rpt` |
| `schematic` | 回路図を PDF・SVG・ネットリストに出し、設計書用の SVG(枠・背景なし、絵のある範囲に切り詰め、日時なし)、ガイドの接続表(`docs/guide/assemble.md` の印の間。`scripts/lib/wiring_table.py`)、ブレッドボードの配置図(`docs/hw/breadboard.toml` から。`scripts/lib/breadboard.py`。ADR-0019)を書き直す。回路図か配置を変えたら実行してコミットする | `build/hw/`、`docs/images/schematic/kyou-board.svg`、`docs/images/breadboard/kyou-board.svg` |
| `schematic-check` | コミット済みの回路図の画像・ガイドの接続表・ブレッドボードの配置図が、今の回路図・配置から出したものと同じか、配置から求めたつながりが回路図のネットリストと同じか(違えば失敗。ADR-0017、ADR-0019) | 終了コード |
| `font` | 画面のフォント(`src/ui/fonts/kyou_font_12.c`)を作り直す。PixelMplus の zip(SHA-256 で固定)と `lv_font_conv`(`node:22-alpine`)。入れる字の範囲か道具を変えたら実行してコミットする(ADR-0025)。CI には入れない | `src/ui/fonts/` |
| `enclosure` | 筐体のモデルを作る(build123d、筐体のイメージ。ADR-0030)。部品ごとの STEP・STL と、線画の SVG(数方向と、3 通りの置き方の図) | `build/enclosure/`、`docs/images/enclosure/` |
| `enclosure-check` | 筐体を確かめる(pytest): 寸法の出どころ、ブレッドボードの配置からの部品の位置、筐体と中の部品が重ならないこと、ボタン・窓・ツメ、コミット済みの SVG が作り直したものと同じか | 終了コード |
| `enclosure-show` | 筐体の形を、手元の OCP CAD Viewer(ポート 3939)に送る。CI には入れない | ビューアの画面 |
| `viewer-venv` | VS Code の OCP CAD Viewer 拡張が使う `.venv` を作る(`ocp_vscode` と `nanocct` だけ。版はイメージに合わせる)。CI には入れない | `.venv/` |
| `readme-images` | README の「成果物」の小さい画像を作り直す(回路図・配置図・筐体の SVG を白い背景の PNG に、設計書の PDF のページを並べた PNG に)。手元の google-chrome、poppler、ImageMagick を使う。CI には入れない | `docs/images/readme/` |
| `trace` | 要求一覧とトレーサビリティの章を生成し、REQ・設計書・テスト・results のずれを警告で出す(失敗にはしない) | `build/doc/01-requirements.md`、`10-traceability.md` |
| `doc` | `trace` の生成を含めて、設計書を `book.yaml` の順で 1 つの PDF にする(文書用コンテナ) | `build/doc/kyou-board-architecture.pdf` |
| `site` | 紹介とガイドのサイトを作る(文書用コンテナと `scripts/lib/site.py`)。中のリンク・画像・見出しが切れていれば失敗する(ADR-0031) | `build/site/` |

`build` 以外の実機のタスクは CI に入れない(ランナーに実機がない)。

## 実機との接続(ADR-0011)

- ポートは `ESPPORT`(`.env.local` に書ける)。未設定なら `/dev/serial/by-id/` がちょうど 1 つのときにそれを使う(`scripts/lib/esp_port.sh`)。
- コンテナには `--device <ポート>` と `--group-add <デバイスの gid>` を付けて渡す(`in_builder` は `-u uid:gid` で起動するため、グループを明示する)。
- モニタは `scripts/lib/serial_monitor.py`(pyserial)。ANSI のカラーコードと CR を落として行単位で出す。

## コンテナ

| 用途 | イメージ | ADR |
|---|---|---|
| ファームウェアのビルド、QEMU、実機への書き込み・モニタ | `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5`(QEMU・GoogleTest 入りの派生版) | 0001, 0010, 0011 |
| ホストのビルド・実行・単体テスト・スナップショット | `docker/builder-host/Dockerfile`(上のビルダー + `libsdl2-dev`)。実行時に `docker build`(公開しない) | 0014 |
| 設計書の PDF 化、サイトの変換 | `docker/doc/Dockerfile`(`pandoc/typst:3.14` + Noto CJK)。`doc`・`site` の実行時に `docker build`(公開しない) | 0008, 0012, 0031 |
| 回路図の ERC・出力 | kicad-cli を含むイメージ(phase04 で決定) | 0009 |
| 筐体のモデル | `ghcr.io/wurly200a/kyou-board/enclosure:0.15.0-2`(build123d 0.15.0。タグの正は `docker/enclosure/TAG`)。手動のワークフローで作って公開する | 0030 |

## テストの種類

| 種類 | ターゲット | 例 |
|---|---|---|
| 単体テスト | ホスト | 収集ルールの計算(GoogleTest。テスト名に REQ ID: `Req101_HelloMessage`) |
| スモークテスト | QEMU | 起動してログに期待文字列が出て、画面がコミット済みのスナップショットと一致する(`sim-test`、既定のタイムアウト 30 秒) |
| シナリオテスト | QEMU | UART でボタンを注入し、ログ・画面を確認。`sim-test` が QEMU の標準入力(FIFO)に `btn enter press`(済み。もう一度で取り消し)を書き、`reminder: done` / `undo` と `led: off` / `blink` のログを待って、画面を `done-evening.png`・`notify-evening.png` と比べる(phase08b) |
| リマインダーの画面 | QEMU | `sim-test` の SNTP サーバが固定の時刻(`SIM_TEST_TIME` = 2026-12-16 20:00 JST。前の晩の知らせの時刻)を返し、同期のあとの画面を `notify-evening.png` と画素単位で比べる。見出しの時刻は分までなので、同期から 60 秒のうちに終える(phase08a、08b)。当日の朝は単体テストとスナップショットで確かめる |
| 再起動からの復元 | QEMU | `sim-test` の最後に、「済み」にしてから QEMU を止め、同じフラッシュイメージで起動し直す。`storage: restored done` のログが出て、画面が `done-evening.png` と一致し、LED が点滅しないことを確かめる(phase09、REQ-006) |
| 画面の自動消灯 | QEMU | `sim-test` が UART の `screen off` で画面を消し、真っ黒になること、消えている間の予定の変更で LED だけが点滅すること、最初の Enter で帯が見え、次の Enter で確認になることを確かめる(phase11c、[REQ-020](../requirements/REQ-020.md)) |
| 固まったときの再起動 | QEMU | `sim-test` が、別の QEMU で UART の `hang` を送って画面のループを固まらせる。見張りが 30 秒で再起動させ、起動し直しても「済み」が残ることを確かめる(`scripts/lib/sim_hang.sh`。ほかの確認と並べて動かす。phase11c、[REQ-021](../requirements/REQ-021.md)) |
| Wi-Fi の初期設定 | QEMU | `sim-test` が、別の QEMU で初期設定の画面とページを出す(UART のコマンド。QEMU だけ)。入力の誤りを断る → 保存 → つながらない → 失敗を画面とページに出す → 保存し直す → 確認済み、までを通し、画面をスナップショットと比べ、名前とパスワードがログに出ないことを見る(`scripts/lib/sim_setup.py`。phase12a、[REQ-012](../requirements/REQ-012.md))。QEMU はファームウェアからの再起動のあとに落ちるので、`-no-reboot` で終わらせて起動し直す。アクセスポイント、検索、実際の接続は、実機でしか確かめられない |
| 初期設定に戻す | QEMU | `sim-test` が、別の QEMU で − と + の長押しを送る。途中で離すと消えないこと、5 秒で `wifi_cfg` が丸ごと消え、「済み」は残ることを確かめる(`scripts/lib/sim_reset.py`。phase12a、[REQ-013](../requirements/REQ-013.md)) |
| 設定画面と名前 | QEMU | `sim-test` が、別の QEMU で本物のページと API を使う。ログインなしと別のサイトからの読み書きを断る → 保存 → 再起動のあとの新しい並び → 名前で見つかる → 続けて間違えると受け付けない → すべて消すと 2 つの領域が空になる → 回線が切れたときの情報の画面、までを通し、本体のパスワードなどがログに出ないことを見る(`scripts/lib/sim_home.py`。phase12b、[REQ-014](../requirements/REQ-014.md))。名前は、仮想の LAN につないだ端末の役から聞く。ブラウザでの操作は `scripts/run.sh probe-home-browser`(手元だけ。Chrome が要る) |
| ゴミの日の設定、書き出しと読み込み | QEMU | 出荷時の空の状態から始め、誤りのある表・別のファイル・新しい版を断る → 保存 → 再起動のあとの画面、書き出し → すべて消す → 読み込み → 同じ中身になる、までを通す。書き出しに秘密の値がないことも見る(`scripts/lib/sim_home.py`。phase13)。ほかの `sim-test` は、架空の地域の表(`src/host/sample_area.rules`)を先に保存した状態から始める。ページの操作は `PROBE_PAGE=garbage scripts/run.sh probe-home-browser`(手元だけ) |
| go-han の取得 | QEMU | `sim-test` が模擬サーバ(`scripts/lib/gohan_mock.py`)から予定を取り、トークンの違い(401)とサーバの停止(503)を見分け、戻ったら取り直せることと、予定の変更が帯と LED で出て Enter で止まることを確かめる。UART の `gohan fetch`(QEMU だけ)で、次の時刻を待たずに取る。HTTPS は QEMU の試し(`probe-gohan-expiry`)と実機で確かめる(phase11b、REQ-010) |
| スタックの残り | QEMU | ファームウェアが、`app_main`・入力・go-han の取得のタスクのスタックの残りの最小を、減るたびに `kyou-board stack: free main <バイト> input <バイト> gohan <バイト>` と出す。`sim-test` が最後の行を下限(`app_main` 2048、入力 1024、go-han 2048。`SIM_TEST_STACK_MIN_MAIN`・`SIM_TEST_STACK_MIN_INPUT`・`SIM_TEST_STACK_MIN_GOHAN` で変えられる)と比べる(phase09、U-25) |
| ネットワークと時刻 | QEMU | `sim-test` が、QEMU と同じコンテナで SNTP サーバ(`scripts/lib/sntp_server.py`)を動かし、`kyou-board net: got ip 10.0.2.15` と `kyou-board time: synced ` を待つ。外のネットワークに頼らない。一般のユーザーで UDP 123 を開けるため、コンテナに `--sysctl net.ipv4.ip_unprivileged_port_start=0` を付ける(`scripts/lib/qemu.sh`。phase07) |
| 実機確認 | 実機 | 人が手順に沿って確認し、results に記録 |

## 設計書の PDF(ADR-0012)

- 前処理(`scripts/tasks/doc.sh`): 各章の front matter を外し、`state: draft` の章は見出しの直後に「未確定(draft)」の注記を入れる。
  `generated: true` の章(要求一覧、トレーサビリティ)は `scripts/lib/trace.sh` が `build/doc/` に生成したものを使う。
- 表紙: 生成日時(JST)、git のリビジョン(`git describe --always --dirty`)、REQ の状態集計。
- 見た目の調整(表の左揃え・格子の罫線・ページをまたぐ表、セルの両端揃えなし、等幅フォント)は `docker/doc/header.typ` だけに書く。表の列の幅は中身に合わせる(pandoc の `--columns=1000`)。エンジンを変えるときは doc.sh の pandoc の引数とこのファイルを差し替える。
- 画像: 章のファイルからの相対パスで書く(例: `../images/screens/today-tomorrow.png`)。前処理した章は `build/doc/src/` にあるので、pandoc の `--resource-path=.:docs/architecture` で元の章の場所から探させる。
- 図(mermaid など)はまだ扱わない(必要になったら SVG にする手順を足す)。

## サイト(GitHub Pages、ADR-0031)

- 元: `docs/guide/` と `docs/manual/` の Markdown、トップページ `site/index.html`、ひな形と CSS(`site/`)。トップページの費用は、ガイドの「部品」から読む。
- 公開: `.github/workflows/pages.yml`。main への push(元が変わったとき)と手動実行で、`https://wurly200a.github.io/kyou-board/` に出す。Pages が有効でなければ、公開を飛ばす。

## 成果物

- CI の実行ごと(artifact): `logs`(ログと captures)、`design-doc`(設計書 PDF)、`firmware`(`kyou-board.bin`、ブートローダ、パーティションテーブル、`flasher_args.json`、第三者のライセンス表示 `THIRD-PARTY-NOTICES.txt`)、`schematic`(回路図の PDF)、`kicad`(KiCad のプロジェクト)、`enclosure`(筐体の部品ごとの STEP・STL)
- Release(`.github/workflows/release.yml`。`ci.yml` を呼び、同じ実行の artifact を添付する):
  - タグ `m*`(マイルストーン。例: `m1`)の push → 公開の Release。`kyou-board-architecture-<タグ>.pdf`、`kyou-board-schematic-<タグ>.pdf`、`kyou-board-kicad-<タグ>.zip`、`kyou-board-firmware-<タグ>.zip`、`kyou-board-enclosure-<タグ>.zip`(筐体の STEP・STL。M2 から)
  - 手動実行(`workflow_dispatch`)→ draft の Release `draft-<実行番号>`(確認用。書き込み権限のある人にしか見えない)
