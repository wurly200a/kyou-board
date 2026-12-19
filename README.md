# kyou-board(今日ボード)

家族が毎日の小さな用事を忘れないための、卓上(玄関)に置く小さなデバイスです。
最初の機能はゴミ出し日のリマインダー。前の晩と当日の朝に知らせ、ボタンで「済み」にします。

**ブレッドボードの試作機で、リマインダーが動いています。** 使い方は[マニュアル](docs/manual/README.md)を見てください。

<img src="docs/hw/photos/2026-12-15-01-notify-morning.jpg" width="480" alt="ブレッドボードに ESP32、OLED、タクトスイッチ 2 個、赤い LED を載せた試作機。OLED の「今日 可燃」の行が白い帯になり、LED が光っている">

| | 内容 |
|---|---|
| 今できること | 今日と明日のゴミの品目を、小さな画面(OLED)に出す。前の晩(20:00〜24:00)と当日の朝(6:00〜9:00)に、画面の帯と LED の点滅で知らせる。ボタンで「済み」にすると止まり、もう 1 つのボタンで取り消せる。「済み」は電源を切っても残る。時刻は家の Wi-Fi で合わせる |
| これから作るもの | 試作機を収める 3D プリントの筐体([roadmap](docs/roadmap.md) の M2)。そのあと、基板・電池を備えた製品の形、家族のスマートフォンからの閲覧と設定(M3 以降) |

- 部品: ESP32-DevKitC-VE(ESP32-WROVER-E)、0.96 インチ 128×64 の OLED(SSD1315)、タクトスイッチ 2 個、LED と抵抗、ブレッドボード
- 言語: C++(ESP-IDF 5.5)、UI: LVGL。Docker のビルダーコンテナでビルドする(手元と CI で同じイメージ)
- 実機のほかに、**パソコンのウィンドウ(Linux + SDL)と QEMU** でも同じ画面が動く。ハードウェアがなくても `scripts/run.sh run-host` で試せる

## 試作機を作って試す

組み立てから書き込みまでの手順は [組み立て・試し方のガイド](docs/guide/README.md) を参照(Ubuntu と Docker が必要)。

## 成果物

成果物の一覧、置き場所、リリースは [`docs/deliverables.md`](docs/deliverables.md) を参照。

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
| M2 | ブレッドボードの試作機を 3D プリントの筐体に収める |
| M3 以降 | 単体の製品にする(JLCPCB 基板・電池・筐体)、クラウド対応 |

計画は [`docs/roadmap.md`](docs/roadmap.md)、現在地は [`docs/status.md`](docs/status.md) の末尾の節。

## このプロジェクトのディレクトリ

ハーネスのもの(`docs/` の文書、`scripts/`、CI など)は[文書の地図](docs/README.md)にあります。ここにはこのプロジェクト固有のものだけを書きます。

| 場所 | 中身 |
|---|---|
| [`src/`](src/) | ソース(`core/`、`ui/`、`firmware/`(ESP-IDF)、`host/`(Linux + SDL)、`rules/`(収集ルールのデータ)) |
| [`docker/`](docker/) | コンテナの定義(ビルダー、設計書 PDF) |
| [`docs/guide/`](docs/guide/README.md) | 組み立て・試し方のガイド |
| [`docs/manual/`](docs/manual/README.md) | 使う人向けのマニュアル |
| [`docs/hw/`](docs/hw/) | 配線(ブレッドボード配置)、写真、KiCad |
| [`docs/images/`](docs/images/) | 画面スナップショット、判断の根拠にした画像 |
| [`docs/harness-publishing.md`](docs/harness-publishing.md) | ハーネスの公開(harness ブランチへの移し方。このプロジェクト固有) |
| `build/` | ビルドの出力(git 管理外) |
