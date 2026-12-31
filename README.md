# kyou-board(今日ボード)

家族が毎日の小さな用事を忘れないための、キッチンなどに置く小さなデバイスです。
最初の機能はゴミ出し日のリマインダー。前の晩と当日の朝に知らせ、ボタンで「済み」にします。

**紹介・作り方・使い方のサイト: <https://wurly200a.github.io/kyou-board/>**

- **はんだ付けなしで作れます。** 市販の部品をブレッドボードに挿して、そのまま日常で使います(ピンヘッダが付いた部品を選びます。[ガイドの「部品」](docs/guide/README.md#部品))。3D プリンターがあれば筐体に収められ、なくても使えます。
- **AI と一緒に開発した事例です。** 筐体・回路・ソフトウェア・文書を、AI エージェントと同時に進めました。[進め方](#開発の進め方)と記録も含めて、[MIT-0](LICENSE) で公開しています。

使い方は[マニュアル](docs/manual/README.md)を見てください(画像はクリックすると拡大します)。

| 筐体に収めたところ | 筐体なし(ブレッドボード) |
|---|---|
| <a href="docs/hw/photos/2026-12-26-01-enclosure-notify-evening.jpg"><img src="docs/hw/photos/2026-12-26-01-enclosure-notify-evening.jpg" width="360" alt="白い 3D プリントの筐体に収めた kyou-board。左下の窓の OLED に「明日 可燃」の白い帯が出て、窓の右の LED が光っている。上に板ばねのボタンが 3 つ、中央にスリット"></a> | <a href="docs/hw/photos/2026-12-15-01-notify-morning.jpg"><img src="docs/hw/photos/2026-12-15-01-notify-morning.jpg" width="360" alt="ブレッドボードに ESP32、OLED、タクトスイッチ 2 個、赤い LED を載せたところ。OLED の「今日 可燃」の行が白い帯になり、LED が光っている"></a> |

| | 内容 |
|---|---|
| 今できること | 今日と明日のゴミの品目を、小さな画面(OLED)に出す。前の晩(20:00〜24:00)と当日の朝(6:00〜9:00)に、LED の点滅と画面の帯で知らせる。3 つのボタン(− / + / Enter)で画面を切り替え、「済み」にする。もう一度押すと取り消せる。画面は 1 分で消え、ボタンを押すと点く。「済み」は電源を切っても残る。時刻は家の Wi-Fi で合わせる。Wi-Fi は、スマートフォンから本体に設定する。使うものと画面の順は、家の Wi-Fi につないだスマートフォンやパソコンのブラウザで変えられる。固まったときは自分で再起動する |
| 使う人だけ | go-han(食事の予定を入力・表示する自作のシステム)につなぐと、家族の 3 日分の食事の予定を出し、今日と明日の変更を知らせる |
| 筐体 | 3D プリント(PLA)。なくても使える。蓋の上から 3 つのボタンを押せる。形はコード(build123d)と寸法のテキストから作る |
| これから作るもの | 天気予報(雨の知らせ)、ブラウザの設定画面で変えられるものを増やすこと(地域のゴミの日など)、家の中から本体に食事の予定を入れる機能、ビルドなしの書き込み(M3。[roadmap](docs/roadmap.md)) |

- 部品: ESP32-DevKitC-VE(ESP32-WROVER-E)、0.96 インチ 128×64 の OLED(SSD1315)、タクトスイッチ 2 個、LED と抵抗、ブレッドボード
- 言語: C++(ESP-IDF 5.5)、UI: LVGL。Docker のビルダーコンテナでビルドする(手元と CI で同じイメージ)
- 実機のほかに、**パソコンのウィンドウ(Linux + SDL)と QEMU** でも同じ画面が動く。ハードウェアがなくても `scripts/run.sh run-host` で試せる

筐体に収めた場合は、次の 3 通りで置けます。青は、筐体の裏に隠れている磁石とネジです。

| スタンドで立てる | 冷蔵庫に磁石で付ける | 壁に掛ける |
|---|---|---|
| <a href="docs/images/readme/place-stand.png"><img src="docs/images/readme/place-stand.png" width="240" alt="線画。スタンドに載せて机に置いた筐体。少し後ろへ傾いている"></a> | <a href="docs/images/readme/place-magnet.png"><img src="docs/images/readme/place-magnet.png" width="240" alt="線画。冷蔵庫の扉に付けた筐体。背面の四隅に磁石(青)があり、となりにメモと取っ手がある"></a> | <a href="docs/images/readme/place-wall.png"><img src="docs/images/readme/place-wall.png" width="240" alt="線画。壁のネジ(青)に掛けた筐体。となりに照明のスイッチがある"></a> |

## 作って試す

組み立てから書き込み、筐体の印刷までの手順は [組み立て・試し方のガイド](docs/guide/README.md) を参照(Ubuntu と Docker が必要)。

## 成果物

回路図・設計書・ファームウェア・筐体のモデルは、マイルストーンごとに [Release](https://github.com/wurly200a/kyou-board/releases) に添付します。一覧・置き場所・更新の時期は [`docs/deliverables.md`](docs/deliverables.md)。画像はクリックすると拡大します。

| 回路図(KiCad 10) | ブレッドボードの配置図 | アーキテクチャ設計書(PDF) |
|---|---|---|
| <a href="docs/images/readme/schematic.png"><img src="docs/images/readme/schematic.png" width="240" alt="KiCad の回路図。ESP32-DevKitC-VE、OLED、タクトスイッチ 2 個、LED と抵抗"></a> | <a href="docs/images/readme/breadboard.png"><img src="docs/images/readme/breadboard.png" width="240" alt="ブレッドボードの配置図。どの穴に部品と線を挿すか"></a> | <a href="docs/images/readme/design-doc.png"><img src="docs/images/readme/design-doc.png" width="240" alt="設計書の PDF の 5 ページ(表紙、システム構成、回路図、筐体、画面)"></a> |
| [KiCad のプロジェクト](docs/hw/kicad/)。PDF と zip は Release | 配置のテキスト [`breadboard.toml`](docs/hw/breadboard.toml) から生成 | [章の Markdown](docs/architecture/) から生成。PDF は Release |
| **筐体のモデル(build123d)** | **OCP CAD Viewer での表示** | **画面のスナップショット** |
| <a href="docs/images/readme/enclosure.png"><img src="docs/images/readme/enclosure.png" width="240" alt="筐体の分解図の線画。蓋を持ち上げた底"></a> | <a href="docs/images/readme/ocp-cad-viewer.png"><img src="docs/images/readme/ocp-cad-viewer.png" width="240" alt="VS Code の OCP CAD Viewer で、半透明の筐体の中にブレッドボード、ESP32、OLED、スイッチ、LED の簡単な形が見える"></a> | <a href="docs/images/screens/notify-evening.png"><img src="docs/images/screens/notify-evening.png" width="240" alt="前の晩の知らせの画面。4 行目の「明日 可燃」が白い帯"></a> |
| [`enclosure/`](enclosure/) のコードと寸法から生成。STEP・STL は Release | `scripts/run.sh enclosure-show` | ソースから描いた PNG。CI で QEMU の画面と比べる([マニュアル](docs/manual/README.md)) |

## ライセンス

このリポジトリは [MIT No Attribution(MIT-0)](LICENSE) です。使うときにライセンスの表示は要りません。

次のものは MIT-0 ではありません。

- `docs/hw/kicad/kyou-board.kicad_sym` のシンボル: CC-BY-SA 4.0(設計とそこから作ったファイルへの例外付き)。出所と条件は [`docs/hw/kicad/README.md`](docs/hw/kicad/README.md)
- `src/ui/fonts/kyou_font_12.c`(画面のフォント): PixelMplus から作った生成物。元のフォントは M+ FONT LICENSE(使用・改変・再配布が自由)。出所と条件は [`src/ui/fonts/README.md`](src/ui/fonts/README.md)
- ビルドのときに取得するもの(ESP-IDF、LVGL など): リポジトリには含みません。それぞれのライセンスに従います。ファームウェアのバイナリに入るものの表示とライセンス文は、Release の zip の `THIRD-PARTY-NOTICES.txt` にあります(手元では `scripts/run.sh build` のあと `scripts/run.sh notices`。一覧は [`src/firmware/third_party.toml`](src/firmware/third_party.toml))

## 開発の進め方

AI エージェント(GitHub Copilot CLI / VS Code / Claude Code など)と一緒に、
**フェーズ単位の契約(prompt)と記録(results)**で進めます。

- 文書の地図(文書の種類、置き場所、役割): [`docs/`](docs/README.md)
- エージェントの入口: [`AGENTS.md`](AGENTS.md)、作法の正本: [`docs/workflow.md`](docs/workflow.md)
- 実行はすべて `scripts/run.sh <task>` から([`docs/workflow.md`](docs/workflow.md) §5。`scripts/run.sh list` でタスクの一覧)

| マイルストーン | ゴール |
|---|---|
| M1 | ブレッドボード上の試作機が 3 ターゲットで動き、設計書が PDF で出る |
| M2 | ブレッドボード版を 3D プリントの筐体に収める([Release](https://github.com/wurly200a/kyou-board/releases/tag/m2)) |
| M3 | 自分の地域や使い方に合わせて設定すれば誰でも使え、家で運用できる状態にする。ここで一区切りにする(これから) |

計画は [`docs/roadmap.md`](docs/roadmap.md)、現在地は [`docs/status.md`](docs/status.md) の末尾の節。

## このプロジェクトのディレクトリ

ハーネスのもの(`docs/` の文書、`scripts/`、CI など)は[文書の地図](docs/README.md)にあります。ここにはこのプロジェクト固有のものだけを書きます。

| 場所 | 中身 |
|---|---|
| [`src/`](src/) | ソース(`core/`、`ui/`、`firmware/`(ESP-IDF)、`host/`(Linux + SDL)、`rules/`(収集ルールのデータ)) |
| [`enclosure/`](enclosure/) | 筐体のモデル(build123d のコード、寸法のテキスト `parts.toml`、テスト) |
| [`docker/`](docker/) | コンテナの定義(ビルダー、設計書 PDF、筐体) |
| [`docs/guide/`](docs/guide/README.md) | 組み立て・試し方のガイド |
| [`docs/manual/`](docs/manual/README.md) | 使う人向けのマニュアル |
| [`docs/hw/`](docs/hw/) | 配線(ブレッドボード配置)、写真、KiCad |
| [`docs/images/`](docs/images/) | 画面スナップショット、筐体の線画、README の画像、判断の根拠にした画像 |
| [`docs/harness-publishing.md`](docs/harness-publishing.md) | ハーネスの公開(harness ブランチへの移し方。このプロジェクト固有) |
| `build/` | ビルドの出力(git 管理外) |
