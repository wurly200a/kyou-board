# 成果物定義(deliverables)

> このプロジェクトが、何を成果物として、どこに・いつ提供(更新)し、どう確かめるか。何が成果物かはプロジェクトが決める。
> 規約の正本は `docs/workflow.md` §2「deliverables.md」。フェーズの prompt を作るとき(start-phase)と、閉じるとき(close-phase)に読む。
> 成果物が無いなら、表の代わりに「無し」と理由を書く。

## 成果物

| 成果物 | 置き場所 | 提供・更新の時期 | 確かめ方 |
|---|---|---|---|
| 製品の紹介(何か、今の姿、今できること、3 通りの置き方の図、成果物の画像) | [`README.md`](../README.md) の先頭と「成果物」。成果物の小さい画像は `docs/images/readme/`(`scripts/run.sh readme-images` で作り直す。OCP CAD Viewer の画面は手で撮る)。置き方の図は、筐体のモデルから `scripts/run.sh enclosure` で線画(`docs/images/enclosure/place-*.svg`)を作り、`readme-images` で PNG にする | 外から見える動き・成果物が変わったフェーズの close | 写真・画面・「今できること」が今の動きと一致するか、置き方の図と成果物の画像が今の回路図・設計書・筐体と一致するかを見る |
| 組み立て・試し方のガイド(電子工作の初心者向け。Ubuntu native と Docker の環境) | [`docs/guide/`](guide/README.md)(Release の説明からリンクする) | 部品・配線・書き込み・試し方が変わったフェーズの close | 手順が今の配線・タスクと一致するかを見る。書き込みの手順が変わったら、人が実機で試す |
| 回路図(PDF、KiCad のプロジェクト) | [`docs/hw/kicad/`](hw/kicad/)、CI の artifact `schematic`・`kicad`、GitHub Release | 配線が変わったフェーズの close。Release はマイルストーンのタグ `m*` | CI の ERC。Release に PDF と zip が添付されているかを見る |
| アーキテクチャ設計書(PDF) | CI の artifact `design-doc`(実行ごと)、GitHub Release | Release はマイルストーンのタグ `m*` | Release に PDF が添付されているかを見る |
| ファームウェア(第三者のライセンス表示 `THIRD-PARTY-NOTICES.txt` を同梱) | CI の artifact `firmware`(実行ごと)、GitHub Release | Release はマイルストーンのタグ `m*`。それより前は、ガイドのとおりに自分でビルドする | Release に zip が添付され、`THIRD-PARTY-NOTICES.txt` が入っているかを見る |
| 筐体のモデル(部品ごとの STEP・STL)と、印刷・組み立てのガイド | CI の artifact `enclosure`(実行ごと)、GitHub Release(`kyou-board-enclosure-<タグ>.zip`)。ガイドは [`docs/guide/enclosure.md`](guide/enclosure.md) | Release はマイルストーンのタグ `m*`(最初は `m2`) | Release に zip が添付されているかを見る。印刷して合うかは、形を変えたフェーズで人が確かめる |
| 使う人向けのマニュアル | [`docs/manual/`](manual/README.md)(Release の説明からリンクする) | 画面・ボタン・通知が変わったフェーズの close | 画面の画像・ボタン・時刻が、今の動きと一致するかを見る |
| 紹介とガイドのサイト | <https://wurly200a.github.io/kyou-board/>(GitHub Pages)。トップページは `site/`、ガイドとマニュアルは `docs/` から作る(ADR-0031) | main に入ると自動で公開する。トップページの文は、外から見える動きが変わったフェーズの close で直す | リンク切れは CI の `site`。公開のあとに、サイトを開いて見る |

## Release のタイミング

- マイルストーンの完了時に、タグ `m*`(最初は `m1`)を push して公開の Release を作る(`.github/workflows/release.yml`)。マイルストーンは [`docs/roadmap.md`](roadmap.md)。
- フェーズごとの Release・プレリリースは作らない。
- リポジトリのライセンスは MIT-0(README の「ライセンス」)。ファームウェアに入る第三者のソフトウェアの表示は、zip に同梱する(ADR-0029)。

## 決めた経緯

- 2026-12-06: 成果物の一覧と、マニュアルを phase08 からにすることを決めた(wurly200a との会話、wurly200a の回答、#91 のコメント、2026-12-06)。
- 2026-12-12: 書き込みを Ubuntu native の今の環境に限定し、フェーズごとのプレリリースをやめた(wurly200a の依頼、会話、2026-12-12。wurly200a が #93 をマージ、2026-12-12)。
- 2026-12-12: リポジトリのライセンスを MIT-0 にした(wurly200a の依頼、会話、2026-12-12)。
- 2026-12-13: マニュアルを `docs/manual/README.md` に置くことを決めた(wurly200a の回答、会話。phase08 の Addendum)。phase08b で作った。
- 2026-12-17: 回路図を Release に添付することを決めた(wurly200a の依頼、会話、2026-12-17)。
- 2026-12-26: 筐体のモデルを成果物に足した(phase10 Step 0 の決めること 8、wurly200a の承認、#183)。README の「成果物」に、回路図・配置図・設計書・筐体・OCP CAD Viewer・画面の小さい画像を載せ、クリックで拡大できるようにした(wurly200a の依頼、会話、2026-12-26)。
- 2026-12-26: README の概要に、3 通りの置き方の図を足した(wurly200a の依頼、会話、2026-12-26。task-20261226-m3-direction)。
- 2026-12-26: GitHub Pages のサイトを足した(wurly200a の依頼、会話、2026-12-26。task-20261226-github-pages)。
