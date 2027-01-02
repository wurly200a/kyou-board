# Roadmap

マイルストーン > トラック(並行する系統。必要なときだけ)> フェーズ(番号は通し)。
フェーズごとに **目的1行と対象 REQ の ID** だけを書く。要件の本文は `docs/requirements/` を見る。
REQ-ID は要件ファイルへのリンクで書く。フェーズを分割したら子の行 `01a` / `01b` を追加する(`docs/workflow.md` §1)。
Phase 列の番号の脇に、prompt と results ができ次第リンクを付ける(例: `01 [prompt](prompts/phase01.md) [results](results/phase01.md)`)。
状態: `planned` / `in-progress` / `done` / `dropped`

---

## M1: 試作機(ブレッドボード)

**ゴール**: ブレッドボード上の試作機で、ゴミ出しリマインダーがホスト・QEMU・実機の 3 ターゲットで動く。
アーキテクチャ設計書(回路図・画面スナップショット込み)が PDF で出る。

**完了条件**
- 下の表の対象 REQ がすべて implemented 以上
- `scripts/run.sh ci` が通り、CI も通る
- タグ `m1` で Release が作られ、設計書 PDF が添付されている

**✅ 完了(2026-12-17)。** 対象 REQ はすべて verified。タグ `m1`(`21c7cfb`)の [Release](https://github.com/wurly200a/kyou-board/releases/tag/m1)に、設計書 PDF、回路図(PDF、KiCad のプロジェクト)、ファームウェアを添付した。

| Phase | 目的 | 対象 REQ | 状態 |
|---|---|---|---|
| 01 [prompt](prompts/phase01.md) [results](results/phase01.md) | 開発基盤: 3 ターゲットで "hello" をログに出す。run.sh タスク・ビルダー・QEMU・CI を整える | [REQ-101](requirements/REQ-101.md), [REQ-102](requirements/REQ-102.md), [REQ-103](requirements/REQ-103.md), [REQ-104](requirements/REQ-104.md), [REQ-105](requirements/REQ-105.md), [REQ-106](requirements/REQ-106.md), [REQ-109](requirements/REQ-109.md) | done |
| 01a [prompt](prompts/phase01a.md) [results](results/phase01a.md) | ビルダー対応(QEMU・GoogleTest)、ホスト・FW ビルド、QEMU スモークテスト、CI | [REQ-101](requirements/REQ-101.md)(SDL 以外), [REQ-102](requirements/REQ-102.md), [REQ-105](requirements/REQ-105.md), [REQ-106](requirements/REQ-106.md), [REQ-109](requirements/REQ-109.md) | done |
| 01b [prompt](prompts/phase01b.md) [results](results/phase01b.md) | 実機への書き込み、シリアルモニタ、常駐タスクの起動・停止 | [REQ-103](requirements/REQ-103.md), [REQ-104](requirements/REQ-104.md) | done |
| 02 [prompt](prompts/phase02.md) [results](results/phase02.md) | 設計書の PDF 化と Release、要件の突き合わせ(要求一覧・トレーサビリティの自動生成) | [REQ-108](requirements/REQ-108.md) | done |
| 03 [prompt](prompts/phase03.md) [results](results/phase03.md) | 表示: LVGL を 3 ターゲットで動かす(ホストは SDL ウィンドウ)、画面スナップショット | [REQ-101](requirements/REQ-101.md)(SDL), [REQ-111](requirements/REQ-111.md) | done |
| 04 [prompt](prompts/phase04.md) [results](results/phase04.md) | 成果物定義と組み立て・試し方のガイド、OLED までの KiCad 回路図と ERC、設計書への取り込み | [REQ-112](requirements/REQ-112.md) | done |
| 04a [prompt](prompts/phase04a.md) [results](results/phase04a.md) | 成果物定義、組み立て・試し方のガイド、README の先頭 | — | done |
| 04b [prompt](prompts/phase04b.md) [results](results/phase04b.md) | KiCad のイメージ、OLED までの回路図、CI の ERC | [REQ-112](requirements/REQ-112.md)(ERC) | done |
| 04c [prompt](prompts/phase04c.md) [results](results/phase04c.md) | 回路図の設計書への取り込み、ガイドの接続表を回路図から生成 | [REQ-112](requirements/REQ-112.md)(設計書・wiring.md との整合) | done |
| 05 [prompt](prompts/phase05.md) [results](results/phase05.md) | 入力と LED: BOOT ボタン / キー / UART 注入、外付け LED・ボタンの配置提案と配線、回路図更新 | [REQ-107](requirements/REQ-107.md)([REQ-003](requirements/REQ-003.md) の入力部分) | done |
| 05a [prompt](prompts/phase05a.md) [results](results/phase05a.md) | 入力のイベントと LED の HAL(配線なし): ホストのキー、QEMU の UART、実機の BOOT | —([REQ-003](requirements/REQ-003.md) の入力の土台) | done |
| 05b [prompt](prompts/phase05b.md) [results](results/phase05b.md) | 外付けのボタン(2 個)と LED: ピンの選定、配線、回路図、ブレッドボードの配置図、ガイド | [REQ-107](requirements/REQ-107.md), [REQ-113](requirements/REQ-113.md), [REQ-114](requirements/REQ-114.md) | done |
| 06 [prompt](prompts/phase06.md) [results](results/phase06.md) | コアロジック: 収集ルールとスケジューラ(ホスト単体テスト) | [REQ-004](requirements/REQ-004.md) | done |
| 07 [prompt](prompts/phase07.md) [results](results/phase07.md) | 時刻とネットワーク: NTP / JST、Wi-Fi(実機)と open_eth(QEMU)、秘密情報の扱い | [REQ-005](requirements/REQ-005.md), [REQ-110](requirements/REQ-110.md) | done |
| 08 [prompt](prompts/phase08.md) [results](results/phase08.md) | リマインダーの統合: 表示・通知・「済み」 | [REQ-001](requirements/REQ-001.md), [REQ-002](requirements/REQ-002.md), [REQ-003](requirements/REQ-003.md) | done |
| 08a [prompt](prompts/phase08a.md) [results](results/phase08a.md) | 表示: 日本語のフォント、ルールの書式と埋め込み(U-24)、今日・明日の画面、日付の変わり目、未同期、アプリのタスク | [REQ-001](requirements/REQ-001.md) | done |
| 08b [prompt](prompts/phase08b.md) [results](results/phase08b.md) | 通知と「済み」: 前の晩・当日の朝の LED と画面、ボタンの済み・取り消し、通知の章(U-7)、マニュアル | [REQ-002](requirements/REQ-002.md), [REQ-003](requirements/REQ-003.md) | done |
| 09 [prompt](prompts/phase09.md) [results](results/phase09.md) | 保存: 設定・状態の永続化と再起動からの復帰(スタックの残りの見張り(U-25)も) | [REQ-006](requirements/REQ-006.md) | done |

- 2026-11-29: 回路図を phase03 から phase04 に分け、旧 phase04〜08 を 05〜09 に 1 つずつずらした(人の指示)。それより前の prompt・results・ADR に書かれたフェーズ番号は当時の番号のまま(旧 04 → 05、05 → 06、06 → 07、07 → 08、08 → 09)。

---

## M2: ブレッドボードの筐体

**ゴール**: M1 のブレッドボードの構成を 3D プリントの筐体に収め、机や棚に置いて日常で使えるようにする。
筐体はコードベース CAD(build123d)で作り、コードと設定のテキストから同じものを作り直せる。

**完了条件**(phase10 の Step 0 で確定。wurly200a の承認、#183、2026-12-19)
- 下の表の対象 REQ がすべて verified(印刷して実機で確かめることが受け入れ基準に入っているため)
- `scripts/run.sh ci` が通り、CI も通る
- タグ `m2` で Release が作られ、これまでのもの(設計書 PDF、回路図、ファームウェア)に加えて、筐体のモデル(STEP・STL)の zip が添付されている

**✅ 完了(2026-12-26)。** 対象 REQ はすべて verified。タグ `m2`(`76e97e8`)の [Release](https://github.com/wurly200a/kyou-board/releases/tag/m2)に、設計書 PDF、回路図(PDF、KiCad のプロジェクト)、ファームウェア、筐体のモデル(STEP・STL の zip)を添付した。

| Phase | 目的 | 対象 REQ | 状態 |
|---|---|---|---|
| 10 [prompt](prompts/phase10.md) [results](results/phase10.md) | ブレッドボードの筐体: 収め方・寸法・道具を決め、build123d でモデルと画像を作り、印刷して実機で確かめる | [REQ-115](requirements/REQ-115.md) | done |

- 2026-12-19: M2 を「ブレッドボードの筐体」だけにし、それまで M2 に予定していたもの(製品化とクラウド対応)を M3 以降に移した(wurly200a の指示、会話)。
  それより前の prompt・results・ADR に書かれた「M2」(基板、電池、クラウド、OTA、RTC、スマートフォンからの設定など)は、今の M3 以降のこと。

---

## M3: 誰でも使えて、家で運用できる(一区切り)

**ゴール**: M2 のハードウェアのまま、自分の地域や使い方に合わせて設定すれば誰でも使え、作った人の家でも日常の運用ができる状態にする。

**範囲**
- ゴミ出し(地域に合わせて設定できる)、天気予報(雨の知らせ)、go-han(今日・明日・明後日の予定と、直前の変更の知らせ)
- 食事の予定のローカル版: go-han のサーバがなくても、本体に家の中から予定を入れて表示できる(2026-12-30 に追加)
- 機能ごとの有効化、表示の切り替え、優先表示
- − / + / Enter のボタン操作(3 個目はボードの BOOT)
- 書き込んだ後の Wi-Fi の設定(本体のアクセスポイント)と、家のネットワークから開く設定画面。ボタンの操作で初期設定に戻せる
- ビルドせずに書き込み・更新できる
- 対象は日本国内・日本語。商用利用は、一旦、対象外

**完了条件**
- 下の表の対象 REQ と、M3 で変わる [REQ-003](requirements/REQ-003.md) がすべて verified
- 家で 2 週間、USB を抜き差しせずに運用できる
- 作者以外の人(難しければ、初期化した実機)が、ガイドだけで書き込みから地域の設定まで終えられる
- `scripts/run.sh ci` が通り、CI も通る
- タグ `m3` で Release が作られ、M2 と同じ種類のもの(設計書 PDF、回路図、ファームウェア、筐体のモデル)が添付されている
- README・ガイド・マニュアル・サイトが M3 の姿と一致している

順番は、家で早く使い始めて、使いながら公開の形に仕上げる。

| Phase | 目的 | 対象 REQ | 状態 |
|---|---|---|---|
| 11 [prompt](prompts/phase11.md) [results](results/phase11.md) | 3 ボタン、アプリの切り替え、知らせの仕組み、go-han(接続先はビルド時に指定)。家での利用を始める | [REQ-003](requirements/REQ-003.md), [REQ-007](requirements/REQ-007.md), [REQ-008](requirements/REQ-008.md), [REQ-009](requirements/REQ-009.md), [REQ-010](requirements/REQ-010.md), [REQ-011](requirements/REQ-011.md), [REQ-016](requirements/REQ-016.md), [REQ-020](requirements/REQ-020.md), [REQ-021](requirements/REQ-021.md) | done |
| 11a [prompt](prompts/phase11a.md) [results](results/phase11a.md) | 3 ボタン、画面の並び、知らせの仕組み。ゴミ出しをこの仕組みに移す | [REQ-003](requirements/REQ-003.md), [REQ-007](requirements/REQ-007.md), [REQ-009](requirements/REQ-009.md) | done |
| 11b [prompt](prompts/phase11b.md) [results](results/phase11b.md) | go-han の表示と変更の知らせ、漢字の一式。家での利用を始める | [REQ-008](requirements/REQ-008.md), [REQ-010](requirements/REQ-010.md), [REQ-011](requirements/REQ-011.md), [REQ-016](requirements/REQ-016.md) | done |
| 11c [prompt](prompts/phase11c.md) [results](results/phase11c.md) | 画面の自動消灯(1 分)、固まったときの再起動、README とサイト | [REQ-020](requirements/REQ-020.md), [REQ-021](requirements/REQ-021.md) | done |
| 12 [prompt](prompts/phase12.md) [results](results/phase12.md) | Wi-Fi の初期設定、設定の保存、設定画面の土台([REQ-008](requirements/REQ-008.md) の、設定を変えて保存する基準と、[REQ-021](requirements/REQ-021.md) の、Wi-Fi が長く切れて戻る実機の確認を含む) | [REQ-008](requirements/REQ-008.md), [REQ-012](requirements/REQ-012.md), [REQ-013](requirements/REQ-013.md), [REQ-014](requirements/REQ-014.md), [REQ-021](requirements/REQ-021.md) | done |
| 12a [prompt](prompts/phase12a.md) [results](results/phase12a.md) | Wi-Fi の初期設定(本体のアクセスポイント)、設定の保存、初期設定に戻す。Wi-Fi が長く切れて戻る実機の確認 | [REQ-012](requirements/REQ-012.md), [REQ-013](requirements/REQ-013.md), [REQ-021](requirements/REQ-021.md) | done |
| 12b [prompt](prompts/phase12b.md) [results](results/phase12b.md) | 家のネットワークから開く設定画面、情報の画面、機能の有効・無効と順。README とサイト | [REQ-008](requirements/REQ-008.md), [REQ-014](requirements/REQ-014.md) | done |
| 13 [prompt](prompts/phase13.md) [results](results/phase13.md) | ゴミ出しの地域の設定(いろいろな自治体の形、プリセット、年に 1 回の設定)と、設定の書き出し・読み込み | [REQ-015](requirements/REQ-015.md), [REQ-018](requirements/REQ-018.md), [REQ-023](requirements/REQ-023.md) | done |
| 14 [prompt](prompts/phase14.md) [results](results/phase14.md) | 天気予報と雨の知らせ([REQ-021](requirements/REQ-021.md) の、古い天気を出し続けない基準を含む)。パスワードを毎回入れないログイン | [REQ-017](requirements/REQ-017.md), [REQ-021](requirements/REQ-021.md), [REQ-025](requirements/REQ-025.md) | in-progress |
| 16 | 食事の予定のローカル版(本体がサーバになり、家の中からだけ予定を入れる)。phase15 より先に行う | [REQ-022](requirements/REQ-022.md) | planned |
| 15 | Web インストーラ、ガイド、仕上げ、`m3` の Release | [REQ-019](requirements/REQ-019.md) | planned |

**一区切りの意味**: M3 の Release で、このリポジトリの開発を一区切りにする。そのあとは、不具合の修正と微修正を想定する。機能を足すマイルストーン(M4 など)が入ることはありうる(今は予定を決めていない)。
ハードウェアの変更のような大きな変更は予定しない。ブレッドボード版が、このリポジトリのハードウェアの完成形。リポジトリはアーカイブしない。

**このリポジトリではやらないこと**: 専用の基板、電池と電源管理、基板・電池を収める筐体、クラウド対応(保存先の追加・同期、クラウド経由の閲覧・設定)、OTA、WASM。

- 2026-12-30: 食事の予定のローカル版([REQ-022](requirements/REQ-022.md))を M3 に足し、phase16 とした。順は 14 → 16 → 15(wurly200a の依頼、#239 のコメント。wurly200a の回答、会話。[phase12](prompts/phase12.md) の Addendum)。
- 2026-12-27: M3 の範囲・完了条件・フェーズを上のようにした(wurly200a の依頼と回答、会話。[task-20261227-m3-plan](prompts/task-20261227-m3-plan.md))。
  「できれば」だった Wi-Fi の設定と天気を必須にし、下の 2026-12-26 の「スマートフォンからの閲覧・設定」をやらないという判断は、「クラウド経由はやらない。家のネットワーク内の設定画面は作る」に改めた。収集ルールと知らせの時刻も、設定画面から変えられるようにする。
- 2026-12-26: 「M3 以降: 製品化とクラウド対応」をやめ、上の M3 にした(wurly200a の依頼と回答、会話。[task-20261226-m3-direction](prompts/task-20261226-m3-direction.md))。
  - **このリポジトリではやらないことにしたもの**: 専用の基板(JLCPCB)、電池と電源管理、基板・電池を収める筐体、クラウド対応(保存先の追加・同期、スマートフォンからの閲覧・設定)、OTA、WASM。基板と電池は、別のプロジェクトで扱う。
  - それより前の prompt・results・ADR・要件・status に「M2」「M3 以降」で行うと書かれたもののうち、上に挙げたものは、このリポジトリでは予定しない。挙げていないもの(RTC、収集ルールや知らせの時刻を本体から変えることなど)も、今は予定がない。Wi-Fi の設定を本体から変えることだけは、M3 の「できれば」に入っている。

---

## フェーズ外作業

roadmap のフェーズに属さない作業(ハーネスの改善、リポジトリの設定、単発の作業)。ID は `task-YYYYMMDD-<slug>`(`docs/workflow.md` §1「フェーズ外作業」)。
ID の脇に、prompt と results ができ次第リンクを付ける。状態はフェーズと同じ。
「公開」はこのプロジェクト固有の列で、種類が `ハーネス` の task を harness ブランチに移したか(`—` 対象外 / `未` / 移した PR の番号)。
移し方は `docs/harness-publishing.md`、移していないものの一覧は `scripts/run.sh harness-sync`。

| ID | 種類 | 目的 | 出所 | 公開 | 状態 |
|---|---|---|---|---|---|
| task-20261205-harness-from-main [prompt](prompts/task-20261205-harness-from-main.md) [results](results/task-20261205-harness-from-main.md) | ハーネス | ハーネスの変更を main に先に入れ、harness へは main から cherry-pick で一方向に移す | 会話(2026-12-05)、#60 | #65 | done |
| task-20261205-combine-close [prompt](prompts/task-20261205-combine-close.md) [results](results/task-20261205-combine-close.md) | ハーネス | ハーネス以外の task で、作業の PR に close を含めてよい条件を作法に書く | 会話(2026-12-05) | #73 | done |
| task-20261206-human-attribution [prompt](prompts/task-20261206-human-attribution.md) [results](results/task-20261206-human-attribution.md) | ハーネス | 記録の「人」を GitHub のユーザー名(`@` なし)で書く(作法の「人」は役割のまま) | 会話(wurly200a、2026-12-06) | #74 | done |
| task-20261206-deliverables [prompt](prompts/task-20261206-deliverables.md) [results](results/task-20261206-deliverables.md) | ハーネス | 成果物定義(`docs/deliverables.md`)を必須にし、フェーズの計画と close で読む | 会話(wurly200a、2026-12-06) | #85 | done |
| task-20261206-readme-ownership [prompt](prompts/task-20261206-readme-ownership.md) [results](results/task-20261206-readme-ownership.md) | ハーネス | README をプロジェクトのものにし、ハーネスの説明をリンク付きで文書の地図(`docs/README.md`)と workflow.md に移す | 会話(wurly200a、2026-12-06) | #86 | done |
| task-20261217-third-party-notices [prompt](prompts/task-20261217-third-party-notices.md) [results](results/task-20261217-third-party-notices.md) | 保守 | Release の zip に第三者のライセンス表示を同梱し、設計書の PDF に埋め込んだフォントの表示を足す | U-18 | — | done |
| task-20261226-m3-direction [prompt](prompts/task-20261226-m3-direction.md) [results](results/task-20261226-m3-direction.md) | その他 | 今後の方向(M3 で一区切り)と置き場所を brief・README・roadmap などに反映し、README の概要に 3 通りの置き方の図を載せる | 会話(wurly200a、2026-12-26) | — | done |
| task-20261226-github-pages [prompt](prompts/task-20261226-github-pages.md) [results](results/task-20261226-github-pages.md) | その他 | GitHub Pages で、今の紹介・ガイド・マニュアルをそのままサイトとして公開する | 会話(wurly200a、2026-12-26) | — | done |
| task-20261227-m3-plan [prompt](prompts/task-20261227-m3-plan.md) [results](results/task-20261227-m3-plan.md) | その他 | M3 の範囲・クローズ条件・フェーズの順を決め、要件を登録して、画面と設定画面を試作する | 会話(wurly200a、2026-12-27) | — | done |

---

## フェーズ未割当の課題

**番号を振り直さずに課題を置いておく場所。** 作業中に見つけたずれ(要件・設計・実装の不一致、文書の未反映)、
未確定事項、ハーネスの改善候補もここに置く。着手できる状態になったら上のフェーズに移すか、新しいフェーズを起こす。
クローズした課題は行を消さず、番号と本文に取り消し線を引き、経緯を書き足す(例: `~~U-1~~ | **✅ クローズ(日付、phaseXX)。** ~~本文~~。経緯`、
フェーズに移したら `**➡ phaseXX へ移した(日付)。**`)。

| # | 課題 | 出所 | 温度感 |
|---|---|---|---|
| ~~U-1~~ | **✅ クローズ(2026-11-28、phase01)。** ~~ビルダーイメージに QEMU が含まれるか~~。含まれていなかったため、QEMU・GoogleTest 入りの派生イメージを作った(ADR-0010) | キックオフ、`docs/results/phase01.md` | — |
| ~~U-2~~ | **✅ クローズ(2026-11-28、phase02 Step 0)。** ~~設計書 PDF のエンジン~~。Typst にした(ADR-0012) | キックオフ、ADR-0008、`docs/results/phase02.md` | — |
| ~~U-3~~ | **✅ クローズ(2026-12-12、phase04b)。** ~~KiCad 用のコンテナイメージ~~。公式の `kicad/kicad:10.0.8` を手元の uid で使う(ADR-0016) | キックオフ、ADR-0009 | — |
| ~~U-4~~ | **✅ クローズ(2026-12-16、phase09)。** ~~保存形式~~。NVS に、版付きの短い文字列で保存する(ADR-0028) | キックオフ、ADR-0006 | — |
| ~~U-5~~ | **✅ クローズ(2026-11-28、harness #5)。** ~~`docs/workflow.md` §5 の既定のビルダーイメージの記述が元のイメージのまま~~。値を書かず `scripts/lib/builder.sh` と `ci.yml` を参照する書き方にした | phase01 | — |
| U-6 | ハーネスの改善候補: `builder-info` の QEMU の検出(今のイメージでは PATH 上にあるので実害なし) | `docs/results/phase01a.md` | 低い |
| ~~U-7~~ | **✅ クローズ(2026-12-15、phase08b)。** ~~[REQ-002](requirements/REQ-002.md)(前の晩と当日の朝に知らせる)を `reqs:` に持つ設計書の章がない~~。`docs/architecture/05-display-input.md` に「通知と「済み」」の節を足し、`reqs:` に入れた | `scripts/run.sh trace` の警告(phase02 Step 2、#19) | — |
| ~~U-8~~ | **✅ クローズ(2026-12-12、phase04c)。** ~~CI の doc を別ジョブにして build と並列にするか(ハーネスの「ジョブは 1 つ」の規則の変更)。#21 の計測では doc 11 秒 / 全体 約 3.5 分で、効果が小さいので見送り。phase03 で測り直し(#36: doc 9 秒、全体 約 5 分。増えたのは build・test の LVGL)、doc を分けても縮むのは数秒なので 1 ジョブのまま~~。CI は領域ごとのジョブになった(#47、#49)ので、doc を分ける問題は済んだ。回路図はジョブ `hw` に置き、取得 19 秒・`erc` 9 秒(#101)。ほかのジョブと並ぶので全体の時間は延びない | PR #21、phase03 Step 6 | — |
| U-9 | `doc`・`trace`・生成スクリプトを harness に移すか(ハーネスの作法だけに依存していて、他のプロジェクトでも使える) | `docs/results/phase02.md` Step 0 の決定 5 | phase02 の close で判断 |
| ~~U-10~~ | **✅ クローズ(2026-11-29、harness #55)。** ~~リポジトリの設定が workflow.md §7「リポジトリの設定」と違う(`delete_branch_on_merge=false`、`allow_rebase_merge=true`)。積んだ PR の base が付け替わらず、#16 が main に入らなかった。phase03 でも #33 が同じ理由で入らず #34 で出し直した~~。2026-11-29 に `scripts/run.sh repo-settings` で、マージ方式とブランチの自動削除が §7 のとおりになっていることを確認した | `docs/results/phase02.md`「問題・学び」 | — |
| ~~U-11~~ | **✅ クローズ(2026-12-17)。** ~~[REQ-108](requirements/REQ-108.md) のタグ(`m*`)での Release を確認して verified にする(手動実行の draft では確認済み)~~。タグ `m1` の [Release](https://github.com/wurly200a/kyou-board/releases/tag/m1)で確認した | `docs/results/phase02.md` | — |
| ~~U-12~~ | **✅ クローズ(2026-11-29、harness #28、main へは #29)。** ~~ハーネスの改善候補: harness ブランチの運用を「任意」として書き分ける。衝突があるときはマージ用のブランチで main 側で解決し、マージコミットで入れること(#12・#23 の形)を workflow.md §7 に明記する~~ | phase02 の作業中(#18・#23 の議論) | — |
| ~~U-13~~ | **✅ クローズ(2026-11-29、harness #52、main へは #57)。** ~~ハーネスの改善候補: 並行する PR の衝突を減らす。(1) results の「PR」の表は Step ごとの PR では足さず、close でまとめて書く(open-pr.md の手順 5)。(2) CMake などで並べるソースは 1 ファイル 1 行にする。#34・#35・#36 で、results の表と `host/CMakeLists.txt` の同じ行を別々に変えて衝突した(マージ方式に関係なく起きる)~~。(1) results の「PR」の表は close でまとめて書く、(2) 並べるものは 1 項目 1 行、に加えて U-番号の重なりは後からマージする側が振り直す、を workflow.md §7「並行する PR の衝突を減らす」に書いた | phase03 の作業中(#35・#36) | — |
| ~~U-14~~ | **✅ クローズ(2026-12-12、phase04a)。** ~~`docs/hw/wiring.md` の「不明・未確認」の OLED の I2C アドレスを 0x3C に直す(phase03 Step 5 で実機の I2C スキャンで確認。プルアップ抵抗の有無は不明のまま)~~。部品の表に 0x3C を書いた | `docs/results/phase03.md` | — |
| U-15 | ハーネスの改善候補: 汎用のハーネスでは merge commit を使わなくなった(task-20261205-harness-from-main)。workflow.md §7「リポジトリの設定」の「Allow merge commits を有効」と、`scripts/tasks/repo-settings.sh` のその確認・harness ブランチの保護の確認を見直すか | `docs/results/task-20261205-harness-from-main.md`、#64 | 人の判断。急がない |
| ~~U-16~~ | **✅ クローズ(2026-12-12、#108)。** ~~リポジトリは公開だが、kyou-board 自身の `LICENSE` がなく、ファームウェアに入る第三者のソフトウェア(ESP-IDF、LVGL など)のライセンス表示もない~~。ルートの `LICENSE` を MIT-0 にした(wurly200a の依頼、会話、2026-12-12)。MIT-0 でない同梱物(KiCad のシンボル)を README の「ライセンス」に書いた。ファームウェアの第三者の表示は U-18 に分けた | phase04a Step 0(#93) | — |
| U-17 | ハーネスの改善候補: `scripts/run.sh check` で、`.github/ci-areas` の領域が `ci.yml` の `areas` ジョブの `outputs:` にあるかを検査する。#101 で `hw` を書き忘れ、ジョブが飛ばされた(`checkpoint` が落としたので実害なし) | `docs/results/phase04b.md`、#101 | 人の判断 |
| ~~U-18~~ | **✅ クローズ(2026-12-17、task-20261217-third-party-notices)。** ~~ファームウェアのバイナリ(Release の zip)に、第三者のソフトウェア(ESP-IDF、LVGL、`espressif/esp_lcd_qemu_rgb` など)のライセンス表示を同梱する。設計書の PDF に埋め込むフォント(SIL OFL 1.1)の表示も確かめる。画面のフォント(PixelMplus から作った `src/ui/fonts/kyou_font_12.c`、M+ FONT LICENSE。phase08a)も~~。ビルドのたびに `THIRD-PARTY-NOTICES.txt` を作って zip に同梱し、表にないものがリンクされたら CI が失敗する(ADR-0029)。PDF のフォントは設計書の 10 章に書いた | U-16 から分けた(2026-12-12) | — |
| U-19 | 設計書の図を mermaid で書く。章の Markdown に mermaid を書いて正とし(GitHub はそのまま図にする)、`doc` で SVG に変えて PDF に差し込む。試した結果: `minlag/mermaid-cli`(12.0.0、1.48GB、取得 28 秒)に日本語のフォントがあり、3 章の図が 4 秒で SVG になった。HTML のラベルを使わない設定(`htmlLabels: false`)なら Typst で描ける。箱の折り返しの幅などは要調整。依存(コンテナのイメージ)が増えるので、task の契約と ADR が要る。CI の `doc` ジョブは約 30 秒延びる見込み。今は 3 章の図を手書きの SVG(`docs/images/architecture/system.svg`)にしている | #120 の会話(wurly200a の希望、2026-12-12) | 棚上げ(wurly200a の判断、2026-12-12) |
| U-20 | ハーネスの改善候補: 設計書の PDF の書式(表の罫線、列の幅、図の書き方、コードブロックの使いどころ)を、プロジェクトに合わせて人が判断する・判断を促す手順を入れるか。phase05a のあとに wurly200a が PDF を見て、崩れ(アスキーアートの和文の幅、コードブロックの折り返し、ページからはみ出す表)と、表の形の好み(格子の罫線)に気づき、#120 で直した。それまで誰も PDF の見た目を確かめる手順がなかった。案: (1) PDF を初めて出すフェーズ(またはキックオフ)で、人が PDF を見て書式を決め、ADR か workflow.md に残す。(2) close-phase で PDF を開いて崩れがないかを見る項目を足す。(3) 崩れやすい書き方(コードブロックの長い行・和文のアスキーアート)を `check` か `doc` で警告する | #120 の会話(wurly200a、2026-12-12) | 人の判断 |
| U-21 | ブレッドボードの配置図の道具([REQ-113](requirements/REQ-113.md))を、このプロジェクトの中のスクリプトではなく、専用の道具として別のプロジェクトで開発する案。CLI で使いやすく、メジャーなものが見つからなかった(会話での調査、2026-12-12)ので、ほかのプロジェクトでも使える形にする価値がある。まずこのプロジェクトで作って形を固めてから切り出すか、最初から別にするかも決める | wurly200a の発案(会話、2026-12-12) | 人の判断 |
| U-22 | ガイドの「線を挿す」の表(`docs/guide/assemble.md`)を、配置のテキスト(`docs/hw/breadboard.toml`)から作り、CI で同じかを確かめる(接続の表と同じ形)。今は手で書いていて、phase05b Step 5 で GND の溝またぎの線(f2–g2)が抜けていた(#131 で直した)。線の番号・色・役目の書き方を toml に持たせる必要がある | phase05b results | 人の判断 |
| U-23 | ハーネスの改善候補: 証拠の写真をコミットするときは、位置情報などのメタデータを消す(`convert -strip` など)と `docs/workflow.md` §5 に書く。phase05b で、スマートフォンの写真(HEIC)に GPS の情報が入っていた(コミットしたものは消してある) | phase05b results | 人の判断 |
| ~~U-24~~ | **✅ クローズ(2026-12-13、phase08a)。** ~~収集ルールとスケジューラ(`kyou::collection`、`src/rules/default.rules`)は未接続のまま main にある。表示につなぎ、ルールのデータをファームウェアに埋め込む。今日の日付は時刻の HAL(`kyou::Clock` と `to_jst`。phase07)から得る~~。ルールはビルド時に埋め込み(ADR-0026)、時刻の HAL から今日の日付を得て画面につないだ(#153〜#156) | `docs/results/phase06.md` | phase08 |
| ~~U-25~~ | **✅ クローズ(2026-12-16、phase09)。** ~~タスクのスタックの残りを、CI で確かめていない。phase08b で、`app_main` の残りが 92 バイトしかないことに `sim-test` では気づけなかった(8192 に上げた)。案: ファームウェアが残りをログに出し、`sim-test` が下限を確かめる。入力のタスク(3072 バイト)の残りは測っていない~~。ファームウェアが `app_main` と入力のタスクの残りをログに出し、`sim-test` が下限(2048 と 1024 バイト)を確かめる(#170) | `docs/results/phase08b.md` | — |
| U-26 | ハーネスの改善候補: herdr のペインで動かすと、呼び出し側で一時的に設定した環境変数が、`RUN_PASS_ENV` にあるもの以外は何も言わずに捨てられる(例: `SIM_TEST_STACK_MIN_MAIN`)。案: タスクが使う変数を `RUN_PASS_ENV` に足せるようにする、または渡らなかったことを知らせる。今は `RUN_BACKEND=direct` を付ければ渡る | `docs/results/phase09.md` | 人の判断 |
| ~~U-27~~ | **➡ phase13 へ移した(2026-12-31)。** ~~ガイドに、ゴミの日を自分の地域に合わせる手順がない。`src/rules/default.rules` は wurly200a の地域のデータ(2027 年 3 月までの表から)で、書き換えることはマニュアルの「困ったとき」にだけ書いてある。ガイドのとおりに作ると、ほかの地域では違う日に知らせる~~ | [task-20261226-github-pages](prompts/task-20261226-github-pages.md) の調査 | M3 で扱う(wurly200a の回答、会話、2026-12-26)。[REQ-015](requirements/REQ-015.md) にした(2026-12-27) |
| U-28 | ハーネスの改善候補: `test` と `snapshot`(`snapshot-check`)は同じ `build/host` に書くので、同時に動かすとビルドの記録が壊れることがある。phase11a で、依存の記録が空のオブジェクトが残り、ヘッダーを変えても作り直されず、正しいコードのテストが落ちた(同時に動かしたことが原因、は推定)。案: `scripts/tasks/build-host.sh` を `flock` で 1 つずつにする | `docs/results/phase11a.md` | 人の判断 |
| U-29 | README の「筐体に収めたところ」と並べる、当日の朝の知らせの写真を、筐体に入れた姿で撮り直す(今の朝の写真はブレッドボードのとき)。家族の名前と予定が写らないようにし、位置情報を消す | `docs/results/phase11c.md` | 写真が撮れたら(wurly200a)。急がない |
| U-30 | ハーネスの改善候補: `docs/procedures/open-pr.md` は、文書だけの PR でも `scripts/run.sh ci` の全ステップを求めるので、時間がかかる。案: GitHub の CI と同じ領域の分け方で、関係するステップだけを手元で動かす。全ステップを並列に動かす形も合わせて決める | `docs/results/phase11c.md`(wurly200a の指摘、会話、2026-12-29) | 人の判断 |
| U-31 | ゴミ出しの設定で、自分の自治体とコースを一覧から選べるようにする。[japan-gomi-data](https://github.com/tecolicom/japan-gomi-data)(CC BY 4.0、75 自治体)を、設定のページを開いたブラウザが読む案。外のデータの正しさと形の変更に頼る | `docs/results/phase13.md` Step 0 の決めること 3 | 人の判断。急がない |
| ~~U-32~~ | **✅ クローズ(2027-01-02)。** ~~phase13 の実機の確認の残り: 変えた時刻(17:00)に知らせが出ること、電源の抜き差しのあとに表・時刻・「済み」が残ること、1 年の一覧が自治体の表と合うこと。終わったら、本体の仮の設定を元に戻し、[REQ-015](requirements/REQ-015.md)・[REQ-018](requirements/REQ-018.md)・[REQ-023](requirements/REQ-023.md) を verified にするかを決める~~。すべて確かめ、元の設定に戻した | `docs/results/phase13.md` の Addendum 2027-01-02 | — |
