# 現在地

各節の詳細は `docs/results/` の該当ファイルを参照する。
**日付ごとの節は当時のスナップショットで、書き換えない。** 状況が変わったら、新しい節を**末尾に**足す(`docs/workflow.md` §2「status.md」)。
フェーズに割り当てていない課題・ずれ・未確定事項は `docs/roadmap.md` の「フェーズ未割当の課題」に置く。

## 2026-11-28 時点(キックオフ)

- **キックオフ完了**。要件(planned 18)・ADR・roadmap・設計書の骨格を作成した。
  - 未確定事項は roadmap の「フェーズ未割当の課題」(U-1〜U-4)。
  - 次: `docs/procedures/start-phase.md` で phase01 の prompt を作り、承認を得る。

## 2026-11-28 時点(status の形式を移行。phase02 Step 3 まで)

- status.md を日付ごとの節の形に移した(harness #22)。それまでの「文書の未反映リスト」「未確定事項」は roadmap の「フェーズ未割当の課題」(U-3〜U-9)に移した。
- **phase01(開発基盤)完了**(子 01a・01b とも)。詳細は `docs/results/phase01.md`、`phase01a.md`、`phase01b.md`。
  - ホスト・QEMU・実機で同じ hello の行が出る。ビルダーは QEMU・GoogleTest 入りの派生イメージ(ADR-0010)。書き込み・モニタはコンテナ内(ADR-0011)。
  - 実機: ボードには kyou-board のファームウェアが入っている。書き込み・確認は `flash` → `monitor`(`docs/results/phase01.md`「実機確認の手順と結果」)。
- **phase02(設計書の PDF 化と Release、要件の突き合わせ)進行中**。詳細は `docs/results/phase02.md`。
  - Step 0 承認(Typst、ADR-0012)。Step 1 `doc`(#15)、Step 2 `trace`(#19)、Step 3 CI に trace・doc と artifact(#21)はマージ済み。
  - 次: Step 4 Release の workflow(`workflow_dispatch` で draft の Release を作って確かめる前に、人の承認を取る)→ Step 5 設計書・REQ の整合 → close。

## 2026-11-29 時点(phase02 完了)

- **phase02(設計書の PDF 化と Release、要件の突き合わせ)完了**。詳細は `docs/results/phase02.md`。
  - `scripts/run.sh doc` で設計書を 1 つの PDF に(pandoc + Typst、ADR-0012)。表紙に生成日時・git・REQ 状態集計、draft の章に「未確定」の印。
  - `scripts/run.sh trace` で要求一覧とトレーサビリティの章を生成し、ずれを警告に。CI の実行ごとに PDF とファームウェアが artifact に残る。`release.yml` でタグ `m*` の Release に添付。
  - 確かめ: PDF のページ画像、わざとずらした入力での警告、#21 の CI の artifact、手動実行の draft の Release(確認後に削除)。
  - [REQ-108](requirements/REQ-108.md) は implemented。タグでの Release は `m1` で確認する(U-11)。
  - 持ち越し・新しい課題: U-10(リポジトリの設定が workflow.md §7 と違う。人が直す)、U-12(harness 運用を任意として書き分ける)。U-2 はクローズ済み。
  - 次: U-12 の harness の PR → `docs/procedures/start-phase.md` で phase03(表示: LVGL、画面スナップショット、回路図と ERC)の prompt を作る。

## 2026-11-29 時点(セッションの区切り)

- phase02 の close(#26)はマージ済み。ここでセッションを区切る。
- **次のセッションは U-12 から始める**: ハーネスの改善候補。harness ブランチの運用を「任意」として書き分け、
  衝突があるときはマージ用のブランチで main 側で解決してマージコミットで入れること(#12・#23 の形)を workflow.md §7 に明記する。
  `harness` から `harness-change/<slug>` を切り、harness への PR にする(案は roadmap の U-12)。
  - 書き分けの案: 基本は harness ブランチを持たず、ハーネスの変更も main への普通の PR(タイトル `harness:`、squash)。
    harness ブランチを持つ運用(このリポジトリの今の運用)は任意の節にまとめる。AGENTS.md と手順書は「harness ブランチがあれば harness、なければ main」と書き分ける。
- U-10(リポジトリの設定が workflow.md §7 と違う)は保留。設定の意味を人が理解してから、直すかを決める。
- U-12 の後: `docs/procedures/start-phase.md` で phase03(表示: LVGL、画面スナップショット、回路図と ERC)の prompt を作る。

## 2026-11-29 時点(phase03 開始)

- U-12 はクローズ: harness ブランチの運用を任意として書き分けた(harness #28、main への取り込みは #29)。
- roadmap を変えた: 回路図([REQ-112](requirements/REQ-112.md)、U-3)を別の成果物として phase04 に分け、旧 phase04〜08 を 05〜09 に 1 つずつずらした(人の指示。REQ の `phase:` と設計書の番号も合わせた。過去の prompt・results・ADR は当時の番号のまま)。
- **phase03(表示: LVGL を 3 ターゲットで、画面スナップショット)開始**。prompt は `docs/prompts/phase03.md`。
  - 目的: LVGL v9 の同じ UI コードでホスト(SDL)・QEMU・実機の OLED に画面を出す。ホストから画面の PNG を撮り、設計書の PDF に取り込む。
  - 対象 REQ: [REQ-101](requirements/REQ-101.md)(SDL ウィンドウ)、[REQ-111](requirements/REQ-111.md)。移した課題: U-8(doc を別ジョブにするかの測り直し)。
  - 次: prompt の PR が人にマージされたら、main から `p03/s0-<slug>` を切って Step 0(調査・計画)を始める。

## 2026-11-29 時点(phase03 Step 0 承認)

- phase03 の Step 0(#31)を承認(提案どおり)。承認内容は `docs/prompts/phase03.md` の Addendum、詳細は `docs/results/phase03.md`「Step 0 の結果」。
  - LVGL 9.6.0 を全ターゲットで共有し、表示の HAL は 1bit のフレームの出力先。QEMU は SDL の offscreen で画面を取り、ホストのスナップショットと比べる。実機は同じファームウェアで OLED に切り替える。
  - 作業計画は 6 Step(分割しない): 1 LVGL と HAL(ホスト)→ 2 snapshot / 3 SDL ウィンドウ → 4 QEMU → 5 実機(承認)→ 6 設計書への取り込み。
  - 未定: SDL 入りのビルダーのタグ(builder-esp32)を誰が作るか。Step 3 の前に人に確認する。
  - 次: Step 1(`p03/s1-lvgl-host`)の PR のマージ後、Step 2 と Step 3 を main から並べて進める。

## 2026-11-29 時点(phase03 完了)

- **phase03(表示: LVGL を 3 ターゲットで、画面スナップショット)完了**。詳細は `docs/results/phase03.md`。
  - LVGL 9.6.0 の同じ画面のコード(`ui/`)で、ホスト(`run-host` の SDL ウィンドウ)・QEMU(仮想パネル)・実機(OLED、SSD1315、I2C 0x3C)に同じ仮の画面が出る。表示の HAL は 1bit のフレームの出力先(ADR-0013)。ホスト用のビルダーは SDL 入りの派生イメージ(ADR-0014)。
  - `scripts/run.sh snapshot` で画面を PNG にし、設計書の PDF の 6 章に図として入る。`sim-test` は QEMU の画面とスナップショットを画素単位で比べる。
  - [REQ-101](requirements/REQ-101.md)・[REQ-111](requirements/REQ-111.md) は verified。CI は約 5 分(LVGL のビルドで増えた。doc は 1 ジョブのまま、U-8)。
  - 持ち越し・新しい課題: U-13(並行 PR の衝突を減らす。ハーネス)、U-14(wiring.md の I2C アドレス。phase04)、U-10(#33 でも再発。リポジトリの設定、人)。
  - 次: **人がハーネスの改善を先に行う**。phase04(回路図: KiCad と ERC、[REQ-112](requirements/REQ-112.md)、U-3)の prompt は、その指示があるまで作らない。

## 2026-12-05 時点(task-20261205-harness-from-main 開始)

- フェーズ外作業(task)の仕組みを入れた(harness #60、main へは #61)。roadmap に「フェーズ外作業」の表を足した。harness → main の取り込みは #61 を最後にする。
- **task-20261205-harness-from-main 開始**。prompt は `docs/prompts/task-20261205-harness-from-main.md`。
  - 目的: ハーネスの変更を main に先に入れ、harness ブランチへは main の `harness:` コミットを cherry-pick で一方向に移す(harness はハーネスの公開用)。
  - 次: prompt の PR が人にマージされたら、main から `harness-change/harness-from-main` を切って作法を書き換える。その後 `harness-port/harness-from-main` で harness に移す。
  - phase04(回路図)の prompt は、この task の後に人の指示で作る。

## 2026-12-05 時点(task-20261205-harness-from-main 完了)

- **task-20261205-harness-from-main 完了**。詳細は `docs/results/task-20261205-harness-from-main.md`。
  - ハーネスの変更は、ほかの作業と同じく main から切った `harness-change/<slug>` で main に入れる(#64)。harness → main の取り込みと `merge/<slug>` はなくなった。
  - harness ブランチへの公開はこのプロジェクト固有の運用: 手順は `docs/harness-publishing.md`、移していないものは `scripts/run.sh harness-sync` と roadmap の task の表の「公開」の列(#63)。最初の移しは #65。
  - 確かめ: 各 PR で `scripts/run.sh ci`、マージ後の `harness-sync` で未移行 0。
  - 持ち越し: U-15(merge commit の設定と `repo-settings.sh` の見直し。人の判断)。
  - 次: 人の指示で、phase04(回路図: KiCad と ERC、[REQ-112](requirements/REQ-112.md)、U-3)の prompt を `docs/procedures/start-phase.md` で作る。

## 2026-12-05 時点(task-20261205-combine-close 開始)

- **task-20261205-combine-close 開始**。prompt は `docs/prompts/task-20261205-combine-close.md`。
  - 目的: ハーネス以外の task で、作業が 1 PR でマージ後に確かめることがなければ、作業の PR に close(results・roadmap・status)を含めてよい、と作法に書く。
  - 次: prompt の PR が人にマージされたら、main から `harness-change/combine-close` を切って task.md と workflow.md §1 に書き足す。
  - その後: 人の指示で phase04 の prompt(前の節のとおり)。

## 2026-12-05 時点(task-20261205-combine-close 完了)

- **task-20261205-combine-close 完了**。詳細は `docs/results/task-20261205-combine-close.md`。
  - 種類がハーネスでなく、作業が 1 PR で、マージ後に確かめることがない task は、作業の PR に close を含めてよい(#68。`docs/procedures/task.md`)。
  - 公開: 未(#68 のコミット。`scripts/run.sh harness-sync` に出る。移すタイミングは人が決める)。
  - 次: 人の指示で、phase04(回路図: KiCad と ERC、[REQ-112](requirements/REQ-112.md)、U-3)の prompt を `docs/procedures/start-phase.md` で作る。

## 2026-12-06 時点(task-20261206-human-attribution 開始)

- **task-20261206-human-attribution 開始**。prompt は `docs/prompts/task-20261206-human-attribution.md`。
  - 目的: 起きたことの記録(回答・判断・承認・依頼)では「人」ではなく GitHub のユーザー名(`@` なし)と根拠を書く。作法の「人」は役割のまま。
  - 次: prompt の PR が wurly200a にマージされたら、main から `harness-change/human-attribution` を切って workflow.md・テンプレート・手順書に書き足す。
  - その後: wurly200a の指示で phase04 の prompt。

## 2026-12-06 時点(task-20261206-human-attribution 完了)

- **task-20261206-human-attribution 完了**。詳細は `docs/results/task-20261206-human-attribution.md`。
  - 起きたことの記録では「人」ではなく、`@` を付けないユーザー名と根拠と日付を書く(#71。`docs/workflow.md` §2「人の書き方」)。作法の「人」は役割のまま。
  - 公開: 未(#68 の ce46f55 と #71 の 3cab3c9。`scripts/run.sh harness-sync` に出る。移すタイミングは wurly200a が決める)。
  - 次: wurly200a の指示で、phase04(回路図: KiCad と ERC、[REQ-112](requirements/REQ-112.md)、U-3)の prompt を `docs/procedures/start-phase.md` で作る。

## 2026-12-06 時点(task-20261206-deliverables 開始)

- **task-20261206-deliverables 開始**。prompt は `docs/prompts/task-20261206-deliverables.md`。
  - 目的: 何を成果物として・いつ提供するかを、各プロジェクトが `docs/deliverables.md`(成果物定義)に書くことを必須にする。無いなら「無し」と書く。中身はプロジェクトが決める。
  - 次: prompt の PR が wurly200a にマージされたら、main から `harness-change/deliverables` を切って、骨組み・check の必須化と未記入の警告・作法と手順書の書き足しを 1 つの PR にする。
  - その後: wurly200a の指示で phase04 の prompt。Step 1 でこのプロジェクトの成果物定義、組み立て・試し方のガイド(`docs/guide/`)、README の先頭の書き直し。その後に回路図(KiCad と ERC、[REQ-112](requirements/REQ-112.md)、U-3)。

## 2026-12-06 時点(task-20261206-deliverables 完了)

- **task-20261206-deliverables 完了**。詳細は `docs/results/task-20261206-deliverables.md`。
  - `docs/deliverables.md`(成果物定義: 何を・どこに・いつ提供し、どう確かめるか)をどのプロジェクトでも必須にした(#77。`docs/workflow.md` §2「deliverables.md」)。
    start-phase で prompt に「成果物の更新」を書き、close-phase で更新を確かめる。このリポジトリには骨組みだけがあり、check が未記入の警告を出す。
  - 公開: 未(#77 の 6c51a1c。`scripts/run.sh harness-sync` に出る。移すタイミングは wurly200a が決める)。
  - 次: wurly200a の指示で、phase04 の prompt を `docs/procedures/start-phase.md` で作る。合意済みの範囲(会話、wurly200a、2026-12-06):
    - Step 1(ガイドが先): このプロジェクトの成果物定義(Release のタイミング `m*` を含む)、組み立て・試し方のガイド(`docs/guide/`。読者は電子工作の初心者で、esptool で書き込める人。手元の esptool での書き込みも正式な道にする)、README の先頭を製品の今の姿にする。使う人向けのマニュアルは phase08 から(成果物定義に書く)。
    - その後: 回路図(KiCad と ERC、[REQ-112](requirements/REQ-112.md)、U-3)。最後にガイドの接続表の正を回路図に切り替える。

## 2026-12-06 時点(task-20261206-readme-ownership 開始)

- **task-20261206-readme-ownership 開始**。prompt は `docs/prompts/task-20261206-readme-ownership.md`。
  - 目的: README をプロジェクトのもの(製品の顔)にし、ハーネスの説明(文書の分類、実行の窓口、ディレクトリ)をリンク付きで `docs/workflow.md` に移す。
  - 次: prompt の PR が wurly200a にマージされたら、main から `harness-change/readme-ownership` を切って workflow.md と kickoff.md を書き足す。
    そのマージ後に `t/readme-ownership/readme` で README からハーネスの説明を除き、リンクに置き換える。
  - その後: wurly200a の指示で phase04 の prompt(前の節「task-20261206-deliverables 完了」の合意のとおり)。

## 2026-12-06 時点(task-20261206-readme-ownership 完了)

- **task-20261206-readme-ownership 完了**。詳細は `docs/results/task-20261206-readme-ownership.md`。
  - 最上位の README はプロジェクトのもの(製品の説明と、ハーネスへのリンク)。ハーネスの説明は、文書の地図 `docs/README.md`(ハーネスのもの。必須ファイル)と
    `docs/workflow.md`(§0 は節の目次)に移した(#80、#82。範囲の変更は #81 の Addendum)。
  - 公開: 未(#80 の 7311370。#77 の 6c51a1c と合わせて `scripts/run.sh harness-sync` に出る。移すタイミングは wurly200a が決める)。
  - 次: wurly200a の指示で、phase04 の prompt を `docs/procedures/start-phase.md` で作る。範囲は「task-20261206-deliverables 完了」の節の合意のとおり
    (Step 1 で成果物定義・組み立て・試し方のガイド・README の先頭、その後に回路図)。

## 2026-12-06 時点(phase04 開始)

- **phase04 開始**。prompt は `docs/prompts/phase04.md`(wurly200a の指示、会話、2026-12-06)。
  - 目的: 成果物定義(`docs/deliverables.md`)を書き、初心者が組み立て・書き込み(手元の esptool も正式な道)・試しができるガイド(`docs/guide/`)を作り、README の先頭を製品の今の姿にする。
    その後に OLED までの KiCad 回路図と CI の ERC、設計書への取り込み。最後にガイドの接続表の正を回路図に切り替える。
  - 対象 REQ: [REQ-112](requirements/REQ-112.md)。取り込む `proposed` の REQ はなし。移した課題: U-3、U-8、U-14。
  - 大きいので、Step 0 の承認後に 3 つの子フェーズに分ける予定(wurly200a の提案と回答、会話、2026-12-06):
    04a 成果物定義・ガイド・README の先頭 / 04b KiCad のイメージ・OLED までの回路図・CI の ERC / 04c 回路図の設計書への取り込みとガイドの接続表の切り替え。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p04/s0-<slug>` を切って Step 0(全体の調査・計画と、04a〜04c ごとの作業計画)。

## 2026-12-06 時点(phase04 Step 0 承認)

- **phase04 Step 0 承認**(wurly200a の回答、#91 のコメント。wurly200a が #91 をマージ、2026-12-06)。詳細は `docs/results/phase04.md`、決まったことは `docs/prompts/phase04.md` の Addendum。
  - 04a / 04b / 04c に分割。プレリリースを子フェーズの close ごとに公開(例: `p04a`、結合イメージ付き)。ガイドの書き込みは esptool v5 の 1 行。
    回路図は最初の版をエージェントがテキストで書き、以後は `.kicad_sch` が正(人が GUI で整えてよい)。
- **phase04a 開始**。prompt は `docs/prompts/phase04a.md`。
  - 目的: 成果物定義、README の先頭、プレリリースの仕組み、組み立て・試し方のガイド。人がガイドどおりに書き込んで試す。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p04a/s0-<slug>` を切って Step 0(残りの確認)。

## 2026-12-12 時点(phase04a の範囲の変更)

- **書き込みを Ubuntu native の今の環境(`scripts/run.sh build` → `flash`)に限定**(wurly200a の依頼、会話、2026-12-12)。手元の esptool の道、結合イメージ、プレリリースはやめる。
  04b・04c は変わらない。詳細は `docs/prompts/phase04.md`・`phase04a.md` の Addendum 2026-12-12。
  - 次: phase04a Step 0 の PR(#93)が wurly200a にマージされたら、main から `p04a/s1-<slug>` を切って Step 1(成果物定義と README の先頭)。

## 2026-12-12 時点(phase04a Step 0 承認)

- **phase04a Step 0 承認**(wurly200a が #93 をマージ、2026-12-12)。作業計画は `docs/results/phase04a.md`: Step 1 成果物定義と README の先頭 / Step 2 ガイドと U-14 / Step 3(承認)人がガイドどおりに試す。
  - 次: Step 1 の PR(`p04a/s1-deliverables`)。マージ後に main から Step 2。

## 2026-12-12 時点(phase04a 完了)

- **phase04a 完了**。詳細は `docs/results/phase04a.md`。
  - できたこと: 成果物定義(`docs/deliverables.md`)、組み立て・試し方のガイド(`docs/guide/`)、README の先頭。
  - 確かめたこと: wurly200a が `scripts/run.sh flash` で実機に書き込み、OLED に仮の画面が出ることを目で確認(2026-12-12)。組み立てのページを最初から試すことはしていない。
  - 課題: U-14 をクローズ。U-16(ライセンスの表示。`m1` の前)を追加。
  - 次: main から `p04b/prompt` を切り、phase04b(KiCad のイメージ、OLED までの回路図、CI の ERC、[REQ-112](requirements/REQ-112.md))の prompt を `docs/procedures/start-phase.md` で作る。
    範囲と決まったことは `docs/prompts/phase04.md` の Addendum と `docs/results/phase04.md`「作業計画」の 04b。

## 2026-12-12 時点(phase04b 開始)

- **phase04b 開始**。prompt は `docs/prompts/phase04b.md`。
  - 目的: ESP32-DevKitC と OLED の接続を KiCad の回路図にし、CI で ERC を通す([REQ-112](requirements/REQ-112.md) の 1 つ目の受け入れ基準)。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p04b/s0-<slug>` を切って Step 0(残りの確認: CI の uid、ファイル構成、描き方、CI の `hw` ジョブの形)。

## 2026-12-12 時点(phase04b Step 0 承認)

- **phase04b Step 0 承認**(wurly200a が #99 をマージ、2026-12-12)。作業計画は `docs/results/phase04b.md`: Step 1 KiCad のタスクとシンボルの同梱 / Step 2(承認)回路図と CI の ERC。
  - 次: Step 1 の PR(`p04b/s1-kicad-tasks`)。マージ後に main から Step 2。

## 2026-12-12 時点(phase04b 完了)

- **phase04b 完了**。詳細は `docs/results/phase04b.md`。
  - できたこと: OLED までの回路図(`docs/hw/kicad/kyou-board.kicad_sch`)、タスク `erc`・`schematic`、CI のジョブ `hw`(ERC)。DevKitC のシンボルはピン配置図の並び([ADR-0016](adr/0016-kicad-runtime-and-symbols.md))。
  - 確かめたこと: ERC は手元と CI(uid 1001)で違反 0 件。ネットリストは wiring.md と一致。wurly200a が GUI で開き、ピンの並びが実物と合っていることを確認(2026-12-12)。
  - [REQ-112](requirements/REQ-112.md): 受け入れ基準の 1 つ目を満たした。planned のまま phase を 04c に。課題: U-3 をクローズ、U-17(check で `areas` の outputs を検査)を追加。
  - 次: main から `p04c/prompt` を切り、phase04c(回路図の設計書への取り込み、ガイドの接続表を回路図から生成、U-8)の prompt を `docs/procedures/start-phase.md` で作る。

## 2026-12-12 時点(phase04c 開始)

- **phase04c 開始**。prompt は `docs/prompts/phase04c.md`。
  - 目的: 回路図の画像を設計書の PDF に自動で入れ、ガイドの接続表を回路図から作って CI で一致を確かめる([REQ-112](requirements/REQ-112.md) の残りの受け入れ基準)。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p04c/s0-<slug>` を切って Step 0(SVG の形、コミットの場所、接続表の形と生成)。

## 2026-12-12 時点(phase04c Step 0 承認)

- **phase04c Step 0 承認**(wurly200a が #104 をマージ、2026-12-12)。作業計画は `docs/results/phase04c.md`: Step 1 回路図の SVG を設計書へ / Step 2(承認)OLED のシンボル、ガイドの接続表の生成、U-8、[REQ-112](requirements/REQ-112.md)。
  - 次: Step 1 の PR(`p04c/s1-schematic-svg`)。

## 2026-12-12 時点(phase04c 完了、phase04 完了)

- **phase04c 完了**。詳細は `docs/results/phase04c.md`。
  - できたこと: 回路図の画像を設計書の PDF に入れた(ADR-0017)。ガイドの接続表を回路図のネットリストから作る。どちらも CI の `schematic-check` が回路図と同じかを確かめる。OLED にピン名の付いたシンボル。
  - 確かめたこと: wurly200a がガイドの接続表を wiring.md と実物に見比べて確認(2026-12-12)。main の CI の artifact の PDF に回路図の図が入っている。
  - [REQ-112](requirements/REQ-112.md) を verified。U-8 をクローズ。
- **phase04 完了**(04a・04b・04c がすべて done)。詳細は `docs/results/phase04.md`。
  - 次: wurly200a の指示で、phase05(入力と LED: BOOT ボタン / キー / UART 注入、外付け LED・ボタンの配置提案と配線、回路図更新、[REQ-107](requirements/REQ-107.md))の prompt を `docs/procedures/start-phase.md` で作る。
    回路図を変えたら `scripts/run.sh schematic` で画像とガイドの表を書き直す。U-17(ハーネスの改善候補)は wurly200a の判断待ち。

## 2026-12-12 時点(phase05 開始)

- **phase05 開始**(wurly200a の指示、会話、2026-12-12)。prompt は `docs/prompts/phase05.md`。
  - 目的: 外付けのボタンと LED を足し、3 ターゲット(ホストのキー、QEMU の UART、実機のボタン)で同じボタンのイベントを受け取り、LED を点けられるようにする。ピンの選定と配置を記録し、回路図とガイドを更新する([REQ-107](requirements/REQ-107.md))。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p05/s0-<slug>` を切って Step 0(部品、ピンの選定、回路、配置、ソフトウェアの形、テスト、分割の判断)。

## 2026-12-12 時点(phase05 Step 0 承認)

- **phase05 Step 0 承認**(wurly200a の回答、#112 のコメント。wurly200a が #112 をマージ、2026-12-12)。`docs/prompts/phase05.md` の Addendum。
  - 05a(入力のイベントと LED の HAL。配線なし)と 05b(外付けのボタンと LED、[REQ-107](requirements/REQ-107.md))に分けた。BOOT ボタンを入力に使う。[REQ-003](requirements/REQ-003.md) は phase08 のまま。
  - 外付けのピンは、ESP32 の上側のピン列(GPIO4・18・19・21)から 05b の Step 0 で決める(wurly200a の希望: ブレッドボードの a4〜f9 のあたりに置く)。

## 2026-12-12 時点(phase05a 開始)

- **phase05a 開始**。prompt は `docs/prompts/phase05a.md`。
  - 目的: 配線なしで、3 ターゲット(ホストの Space、QEMU の UART のコマンド、実機の BOOT)で同じボタンのイベントを受け取り、LED の HAL(代わりのログ)を呼ぶ。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p05a/s0-<slug>` を切って Step 0(コードの置き場所、ログの形、GPIO0 の読み方、ホストのキーのテスト)。

## 2026-12-12 時点(phase05a Step 0 承認)

- **phase05a Step 0 承認**(wurly200a の回答、#114 のコメント。wurly200a が #114 をマージ、2026-12-12)。作業計画は `docs/results/phase05a.md`: Step 1 core の入力と LED / Step 2 ホスト / Step 3 ファームウェアと `sim-test` / Step 4(承認)実機の確認と文書。
  - 次: Step 1 の PR(`p05a/s1-core-input`)。マージ後に Step 2 と 3 を main から並べて出せる。

## 2026-12-12 時点(phase05a 完了)

- **phase05a 完了**。詳細は `docs/results/phase05a.md`。
  - できたこと: 配線なしで、3 ターゲットで同じボタンのイベント(ホストの Space、QEMU の UART の `btn press` / `btn release`、実機の BOOT ボタン)。押すたびに LED の HAL で反転し、LED の代わりにログ(ホストはウィンドウのタイトルにも)。チャタリングの除去と UART のコマンドの解釈は core(単体テスト)、QEMU は `sim-test` が UART から押下を送り込んで確かめる。
  - 確かめたこと: wurly200a がホストの Space(#116)と実機の BOOT ボタン(`captures/phase05a-boot/`)で確認(2026-12-12)。
  - [REQ-003](requirements/REQ-003.md) は planned のまま(phase08)。課題の追加・クローズはなし。
  - 次: main から `p05b/prompt` を切り、phase05b(外付けのボタンと LED: 上側のピン列の GPIO4・18・19・21 からピンを選ぶ、配線、回路図、ガイド、[REQ-107](requirements/REQ-107.md))の prompt を `docs/procedures/start-phase.md` で作る。

## 2026-12-12 時点(phase05b 開始)

- **phase05b 開始**(wurly200a の指示、会話、2026-12-12)。prompt は `docs/prompts/phase05b.md`。
  - 目的: 外付けのタクトスイッチと LED をブレッドボードに足し、05a のボタンのイベントと LED の HAL を実機の GPIO につなぐ。ピンの選定と配置を記録し、回路図・ガイド・設計書を更新する([REQ-107](requirements/REQ-107.md))。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p05b/s0-<slug>` を切って Step 0(GPIO4・18・19・21 からのピンの選定、a4〜f9 のあたりの配置、抵抗の値、ソフトウェアと回路図の形)。

## 2026-12-12 時点(phase05b Step 0 承認)

- **phase05b Step 0 承認**(wurly200a の回答、会話。wurly200a が #124 をマージ、2026-12-12)。`docs/prompts/phase05b.md` の Addendum。
  - ピン: ボタン = GPIO21、LED = GPIO19(赤、470 Ω)。配置は a4〜f9 のあたり(`docs/results/phase05b.md` の決めること 2)。
  - [REQ-113](requirements/REQ-113.md)(ブレッドボードの配置図)を 05b に入れた(planned)。作業計画は 5 Step: 1 ピンの ADR とファームウェア / 2 回路図 / 3 配置図と CI の照合 / 4(承認)配線 / 5 ガイド・設計書・README。
  - 次: Step 1 の PR(`p05b/s1-pins-firmware`)と Step 2 の PR(回路図)を main から並べて出す。

## 2026-12-12 時点(phase05b 範囲の追加: 2 個目のボタン)

- **phase05b の範囲を広げた**(wurly200a の依頼と回答、会話、2026-12-12)。`docs/prompts/phase05b.md` の 2 つ目の Addendum。Step 1〜5 は #125〜#129 でマージ済み。
  - [REQ-114](requirements/REQ-114.md)(外付けのボタンを 2 個にする)を作り、05b に入れた(planned)。
  - ピンの変更: SW2 = GPIO19、LED = GPIO32(下側のブロックへ移した)。SW1 = GPIO21 のまま。wurly200a が組み直し済み(写真 `captures/phase05b-wiring/`)。
  - 注意: 今の main のファームウェアは GPIO19 を LED の出力にしているので、組み直した基板には書き込まない。
  - 次: Addendum の PR がマージされたら、`p05b/s6-button2` で Step 6(ADR、ファームウェア、回路図、配置図、wiring.md、ガイド・設計書)と Step 7(承認: 実機で 2 個のボタン)。

## 2026-12-12 時点(phase05b・phase05 完了)

- **phase05b 完了**。詳細は `docs/results/phase05b.md`。
  - できたこと: 外付けのタクトスイッチ 2 個(SW1 = GPIO21 は `button`、SW2 = GPIO19 は `button2`)と LED(GPIO32 → 470 Ω → GND)。どちらのボタンでも LED が反転する(確認用の動き)。
    回路図に SW1・SW2・D1・R1。ブレッドボードの配置は `docs/hw/breadboard.toml` が正で、図を作り、つながりが回路図と一致することを CI の `schematic-check` が確かめる(ADR-0019)。ガイド・設計書・README を更新。
  - 確かめたこと: wurly200a が組み、実機で 2 個のボタンと LED を確認(`docs/hw/wiring.md`、2026-12-12)。
  - [REQ-107](requirements/REQ-107.md)、[REQ-113](requirements/REQ-113.md)、[REQ-114](requirements/REQ-114.md) は verified。
  - 新しい課題: U-22(ガイドの線の表を配置のテキストから作る)、U-23(写真のメタデータを消す。ハーネスの候補)。どちらも人の判断。
- **phase05 完了**(親。05a・05b を閉じた)。詳細は `docs/results/phase05.md`。
  - 注意: ADR-0018 のころのファームウェア(GPIO19 = LED の出力)を、今の基板に書き込まない(SW2 を押すと出力が GND に直結する)。
  - 次: main から `p06/prompt` を切り、phase06(コアロジック: 収集ルールとスケジューラ、ホストの単体テスト、[REQ-004](requirements/REQ-004.md))の prompt を `docs/procedures/start-phase.md` で作る。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23。


## 2026-12-13 時点(phase06 開始)

- **phase06 開始**(wurly200a の指示、会話、2026-12-13)。prompt は `docs/prompts/phase06.md`。
  - 目的: 収集ルール(曜日、第 n 曜日、隔週、例外)をデータとして持ち、任意の日付の品目を求めるロジックを core に作り、ホストの単体テストで確かめる([REQ-004](requirements/REQ-004.md))。画面・通知・時刻の取得にはつながない。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p06/s0-<slug>` を切って Step 0(日付の計算に `std::chrono` の暦を使えるか、ルールの表し方、祝日・年末年始、データの形と入力手段、wurly200a の地域のルール)。

## 2026-12-13 時点(phase06 Step 0 承認)

- **phase06 Step 0 承認**(wurly200a の回答、会話。wurly200a が #134 をマージ、2026-12-13)。`docs/prompts/phase06.md` の Addendum。
  - 決まったこと: C++20 の `std::chrono` の暦で日付を計算する(ホストと core を C++20 に)。ルールは毎週・第 n 曜日・n 週ごと・日付の例外で、1 行 1 ルールの独自のテキスト(`data/rules/default.rules`)に書く。祝日の表は持たない。
  - 作業計画は `docs/results/phase06.md`: Step 1 C++20 と ADR / Step 2 ルールのモデルと品目を求めるロジック / Step 3 テキストの読み込みと地域のルール / Step 4 設計書と [REQ-004](requirements/REQ-004.md) の verified。
  - 次: Step 1 の PR(`p06/s1-cxx20`)。Step 2 以降は、前の PR のマージ後に main から切る。

## 2026-12-13 時点(phase06 完了)

- **phase06 完了**。詳細は `docs/results/phase06.md`。
  - できたこと: 収集ルール(毎週・第 n 曜日・n 週ごと・日付の例外)を 1 行 1 ルールのテキスト(`src/rules/default.rules`。wurly200a の地域の令和 8 年度)で持ち、任意の日付の品目と次の収集日を core(`kyou/collection.hpp`)で求める。ホストと core を C++20 にした(ADR-0021、ADR-0022)。
  - 確かめたこと: ホストの単体テスト `Req004_*`(`default.rules` を読んで年末年始の品目を確かめる)。[REQ-004](requirements/REQ-004.md) は verified。
  - 新しい課題: U-24(収集ルールは未接続。phase08 で表示につなぎ、データをファームウェアに埋め込む)。
  - 次: main から `p07/prompt` を切り、phase07(時刻とネットワーク: NTP / JST、Wi-Fi(実機)と open_eth(QEMU)、秘密情報の扱い、[REQ-005](requirements/REQ-005.md)、[REQ-110](requirements/REQ-110.md))の prompt を `docs/procedures/start-phase.md` で作る。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23。

## 2026-12-13 時点(phase07 開始)

- **phase07 開始**(エージェントが #139 の報告で「マージ後に phase07 の prompt を作る」と伝え、wurly200a が #139 をマージした。会話、2026-12-13)。prompt は `docs/prompts/phase07.md`。
  - 目的: 3 ターゲットで今の日時(JST)を得る。実機は Wi-Fi、QEMU は open_eth でつなぎ NTP で同期し、ホストは PC の時計。秘密情報をリポジトリと CI の成果物に入れずにビルド・実行でき、入っていないことを確かめる手段を持つ([REQ-005](requirements/REQ-005.md)、[REQ-110](requirements/REQ-110.md))。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p07/s0-<slug>` を切って Step 0(QEMU の open_eth で DHCP・NTP が通るか(手元と CI)、JST の扱い、時刻の HAL、未同期のときの動き、認証情報の渡し方、秘密情報の確認の手段、分割の判断)。

## 2026-12-13 時点(phase07 Step 0 承認)

- **phase07 Step 0 承認**(wurly200a の回答、会話。wurly200a が #141 をマージ、2026-12-13)。`docs/prompts/phase07.md` の Addendum。
  - 決まったこと: 時刻の HAL は core、JST は固定の +9 時間。未同期を扱い、起動ごとに同期。Wi-Fi の認証情報はビルド時に `.env.local` から。秘密情報の検査を `check` に。`sim-test` はコンテナの中の SNTP サーバ。アプリの領域 2 MB のパーティション表(ネットワークを足すと 1 MB を超える見込み)。
  - 作業計画は `docs/results/phase07.md`: 1 時刻の HAL とホスト / 2 パーティション表 / 3 ファームウェアのネットワークと NTP、sim-test / 4 Wi-Fi と秘密情報 / 5(承認)実機 / 6 文書。
  - 次: Step 1(`p07/s1-time-hal`)と Step 2(`p07/s2-partitions`)を main から並べて出す。Step 3 は両方のマージ後。

## 2026-12-13 時点(phase07 完了)

- **phase07 完了**。詳細は `docs/results/phase07.md`。
  - できたこと: 3 ターゲットで今の日時(JST)を得る。実機は Wi-Fi、QEMU は open_eth でつなぎ NTP で同期、ホストは PC の時計。時刻の HAL(`kyou::Clock`)と JST の変換は core。Wi-Fi の認証情報は `.env.local` からビルド時に渡し、`secret-scan` で確かめる(ADR-0024)。パーティション表でアプリの領域を 2 MB に(ADR-0023)。
  - 確かめたこと: 実機で Wi-Fi につながり `kyou-board time: synced ... JST`(wurly200a の承認でエージェントが書き込み・確認、2026-12-13)。QEMU は `sim-test`(手元と CI)。[REQ-005](requirements/REQ-005.md)、[REQ-110](requirements/REQ-110.md) は verified。README の今できることを更新。
  - 課題: 新しいものはなし。U-24 に、今日の日付を時刻の HAL から得ることを書き足した。
  - 注意: 手元の `build/` と `.env.local` には Wi-Fi のパスワードが入る(git 管理外)。人に渡さない。
  - 次: main から `p08/prompt` を切り、phase08(リマインダーの統合: 表示・通知・「済み」、[REQ-001](requirements/REQ-001.md)、[REQ-002](requirements/REQ-002.md)、[REQ-003](requirements/REQ-003.md)。U-24、U-7 も)の prompt を `docs/procedures/start-phase.md` で作る。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23。

## 2026-12-13 時点(phase08 開始)

- **phase08 開始**(エージェントが #147 の報告で「マージ後に phase08 の prompt を作る」と伝え、wurly200a が #147 をマージした。会話、2026-12-13)。prompt は `docs/prompts/phase08.md`。
  - 目的: ゴミ出しリマインダーとして使える形にする。今日・明日の品目を画面に出し、前の晩と当日の朝に LED と画面で知らせ、ボタンで「済み」にすると通知が止まる([REQ-001](requirements/REQ-001.md)、[REQ-002](requirements/REQ-002.md)、[REQ-003](requirements/REQ-003.md))。U-24(収集ルールの接続)と U-7(REQ-002 の設計書の章)をこの phase に移した。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p08/s0-<slug>` を切って Step 0(日本語のフォントの大きさと見え方、時刻を固定したテスト、画面の案、通知の時刻と LED、「済み」と取り消し、アプリ層の形、マニュアルの形、分割の判断)。

## 2026-12-13 時点(phase08 Step 0 承認、08a・08b に分割)

- **phase08 Step 0 承認**(wurly200a の回答、会話。wurly200a が #149 をマージ、2026-12-13)。`docs/prompts/phase08.md` の 2 つ目の Addendum。
  - 決まったこと: PixelMplus 12 の 1bit フォント(生成した C をコミット、作り直しは `node` と `lv_font_conv`)、12 px の 4 行の画面(案は `docs/images/mockups/phase08/`)、通知は前の晩 20:00〜24:00・朝 6:00〜9:00 で LED は点滅、SW1 = 済み・SW2 = 取り消し、アプリのロジックは core、ルールの `item` に `short=`・`icon=`、マニュアルは `docs/manual/README.md`。
  - 分割: 08a 表示([REQ-001](requirements/REQ-001.md))、08b 通知と「済み」([REQ-002](requirements/REQ-002.md)、[REQ-003](requirements/REQ-003.md))。REQ の `phase:` を書き換えた。
  - 次: 08a の prompt(`docs/prompts/phase08a.md`、この PR)。08b の prompt は 08a を閉じてから。

## 2026-12-13 時点(phase08a 開始)

- **phase08a 開始**。prompt は `docs/prompts/phase08a.md`(親は `docs/prompts/phase08.md`)。
  - 目的: 今日・明日の品目を日本語(漢字 + アイコン)で画面に出し、日付が変わると描き直し、未同期は「時刻を合わせています」。3 ターゲットで同じ画面を、時刻を固定したスナップショットと `sim-test` で確かめる([REQ-001](requirements/REQ-001.md)。U-24 もここ)。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p08a/s0-<slug>` を切って Step 0(4 行目に出すもの、描き直しの間隔、アプリのロジックの型、フォントの字の集め方、ルールの埋め込み方、`sim-test` の固定の時刻)。

## 2026-12-13 時点(phase08a Step 0 承認)

- **phase08a Step 0 承認**(wurly200a の回答、#151 のコメント。wurly200a が #151 をマージ、2026-12-13)。`docs/prompts/phase08a.md` の Addendum。
  - 決まったこと: 4 行目は次の収集がいちばん近いほかの品目、文字列は core が作り画面は描くだけ、`sim-test` は `2026-12-16 15:00:00 JST` に固定。
  - 作業計画は `docs/results/phase08a.md`: 1 フォント / 2 ルールの書式と埋め込み / 3 表示のロジック / 4 画面とホスト / 5 ファームウェアと sim-test / 6(承認)実機と文書。
  - 次: Step 1(`p08a/s1-font`)と Step 2(`p08a/s2-rules-embed`)を main から並べて出す。

## 2026-12-13 時点(phase08a 完了)

- **phase08a 完了**。詳細は `docs/results/phase08a.md`。親の phase08 は 08b が残っているので、まだ閉じない。
  - できたこと: 今日・明日の品目を日本語(漢字 2 文字 + アイコン)で OLED に出す。日付が変わると描き直し、時刻が合うまでは「時刻を合わせています」。フォントは PixelMplus 12 の 1bit(ADR-0025)、ルールは表示名・アイコン付きでビルド時に埋め込み(ADR-0026)。ホスト・QEMU・実機で同じ画面。
  - 確かめたこと: wurly200a が実機の OLED で画面・字・アイコンを確認(写真 `docs/hw/photos/2026-12-13-01-reminder-screen.jpg`)。`sim-test` は固定の時刻(2026-12-16 15:00 JST)で画面を照合。[REQ-001](requirements/REQ-001.md) は verified。U-24 をクローズ。
  - 次: main から `p08b/prompt` を切り、phase08b(通知と「済み」: 前の晩 20:00〜24:00・朝 6:00〜9:00 の LED の点滅と反転の帯、SW1 = 済み・SW2 = 取り消し、通知の設計書の章(U-7)、マニュアル `docs/manual/README.md`、README の先頭、[REQ-002](requirements/REQ-002.md)、[REQ-003](requirements/REQ-003.md))の prompt を `docs/procedures/start-phase.md` で作る。親の Step 0(`docs/results/phase08.md`)で形は決まっている。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23。

## 2026-12-14 時点(phase08b 開始)

- **phase08b 開始**(phase08a の close #158 を wurly200a がマージしたあと、wurly200a の依頼「次のフェーズに進んでください」、会話、2026-12-14)。prompt は `docs/prompts/phase08b.md`(親は `docs/prompts/phase08.md`)。
  - 目的: 前の晩 20:00〜24:00・当日の朝 6:00〜9:00 に LED(点滅)と画面(反転の帯)で知らせ、SW1 で「済み」、SW2 で取り消し。3 ターゲットで同じ動きにし、通知の章(U-7)・マニュアル `docs/manual/README.md`・README の先頭を更新して phase08 を閉じる([REQ-002](requirements/REQ-002.md)、[REQ-003](requirements/REQ-003.md))。取り込む `proposed` の REQ はなし。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p08b/s0-<slug>` を切って Step 0(`View` に通知・「済み」を足す形、時間帯の境目、イベントのキューと LED の点滅、SW2 の入力、`sim-test` で確かめること、通知の章の置き場所、マニュアルの目次)。

## 2026-12-15 時点(phase08b Step 0 承認)

- **phase08b Step 0 承認**(wurly200a の回答、#160 のコメント。wurly200a が #160 をマージ、2026-12-15)。`docs/prompts/phase08b.md` の Addendum。
  - 決まったこと: 「済み」は収集日に付ける(前の晩に済みにすると翌朝も知らせない)。時間帯は 20:00〜24:00 = 翌日、0:00〜9:00 = 当日(知らせるのは 20〜24 時と 6〜9 時)。`ButtonId`(First = 済み、Second = 取り消し)、UART の `btn2 press`、ホストの Backspace。LED は 0.5 秒点灯・0.5 秒消灯、ログはモードの変化だけ。`sim-test` は 2026-12-16 20:00 JST で通知 → 済み → 取り消し。通知の設計書は 05 章の節(U-7)。
  - 作業計画は `docs/results/phase08b.md`: 1 ロジック / 2 画面とフォント / 3 3 ターゲットと sim-test / 4(承認)実機 / 5 文書・マニュアル・README。
  - 次: Step 1(`p08b/s1-logic`)。2 以降は前の PR のマージ後に main から切る。

## 2026-12-16 時点(phase08b・phase08 完了)

- **phase08b 完了、親の phase08 も完了**。詳細は `docs/results/phase08b.md`、`docs/results/phase08.md`。
  - できたこと: 前の晩(20:00〜24:00)と当日の朝(6:00〜9:00)に LED の点滅と画面の反転の帯で知らせ、SW1 で「済み」、SW2 で取り消し(ADR-0027)。ホスト・QEMU・実機で同じ動き。マニュアル `docs/manual/README.md` を作り、README とガイドを更新した。
  - 確かめたこと: 実機で当日の朝(2026-12-15、実際の時刻)と前の晩・翌朝(2026-12-16、時計だけを差し替えたファームウェア)。`sim-test` は 2026-12-16 20:00 JST で知らせ → 済み → 取り消し。[REQ-002](requirements/REQ-002.md)、[REQ-003](requirements/REQ-003.md) は verified。U-7 をクローズ。
  - 直したこと: `app_main` のスタックの残りが 92 バイトしかなかったので、8192 バイトに上げた(#166)。実機には、この修正入りの通常のファームウェアが入っている。
  - 新しい課題: U-25(スタックの残りを CI で確かめていない)。
  - 次: main から `p09/prompt` を切り、phase09(保存: 設定・「済み」の永続化と再起動からの復帰、[REQ-006](requirements/REQ-006.md)。U-4 の保存形式も)の prompt を `docs/procedures/start-phase.md` で作る。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-25。

## 2026-12-16 時点(phase09 開始)

- **phase09 開始**(phase08b・phase08 の close #167 を wurly200a がマージしたあと、wurly200a の依頼「次のフェーズをはじめてください」、会話、2026-12-16)。prompt は `docs/prompts/phase09.md`。
  - 目的: 電源を抜いても「済み」と設定が残るようにする。保存処理はインターフェースの裏に置き、QEMU でも再起動をまたいで確かめる([REQ-006](requirements/REQ-006.md))。保存の処理を足す前に、スタックの残りを `sim-test` で見張る(U-25。wurly200a の回答、会話、2026-12-16)。U-4(保存形式)もこの phase に移した。取り込む `proposed` の REQ はなし。M1 の最後のフェーズ。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p09/s0-<slug>` を切って Step 0(保存するものの範囲、形式、版の管理、インターフェース、NVS の初期化、スタックの下限、再起動をまたぐテスト、実機の確認の方法)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23。

## 2026-12-16 時点(phase09 Step 0 承認)

- **phase09 Step 0 承認**(wurly200a の回答、会話。wurly200a が #169 をマージ、2026-12-16)。`docs/prompts/phase09.md` の Addendum。
  - 決まったこと: M1 で保存するのは「済み」だけ。形式は NVS(キー 1 つに、版付きの短い文字列)。読めない値は「済み」なしとして動く。スタックの残りの下限は `app_main` 2048・入力 1024 バイト。`sim-test` に起動し直しを足す。
  - 作業計画は `docs/results/phase09.md`: 1 スタックの見張り(U-25)/ 2 保存のロジック / 3 NVS・ホスト・起動し直しのテスト / 4(承認)実機 / 5 文書。
  - 次: Step 1(`p09/s1-stack-check`)と Step 2(`p09/s2-storage-logic`)を main から並べて出す。3 以降は前の PR のマージ後に main から切る。

## 2026-12-17 時点(phase09 完了)

- **phase09 完了**。詳細は `docs/results/phase09.md`。M1 のフェーズはこれですべて done。
  - できたこと: 電源を抜いても、書き込み直しても、「済み」と取り消しが残る(NVS に版付きの短い文字列。ADR-0028)。ホストの `run-host` は `build/host-state` に保存する。収集ルールと知らせの時刻はアプリに入っていて、保存はしない(変える手段と一緒に M2)。
  - 確かめたこと: 実機の USB の抜き差しと書き込み直し(wurly200a、2026-12-16)。`sim-test` は、QEMU を同じフラッシュイメージで起動し直す確認と、スタックの残りの下限(`app_main` 2048・入力 1024 バイト)を見る。[REQ-006](requirements/REQ-006.md) は verified。U-4、U-25 をクローズ。
  - 確かめていないこと: 書き込みの最中の電源断、NVS を消して初期化し直す処理。
  - 新しい課題: U-26(herdr のペインに環境変数が渡らないことがある)。
  - 次: **M1 の Release(タグ `m1`)の準備。** 先に U-18(ファームウェアと PDF に入る第三者のソフトウェア・フォントのライセンス表示)を、フェーズ外作業(`docs/procedures/task.md`)として契約を作って片づける。そのあと、人の承認でタグ `m1` を push し、Release を確かめて [REQ-108](requirements/REQ-108.md) を verified にする(U-11)。M2 のフェーズは、M1 の完了時に番号を振る(10 から)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-17 時点(task-20261217-third-party-notices 開始)

- **task-20261217-third-party-notices 開始**(wurly200a の依頼、会話、2026-12-17)。prompt は `docs/prompts/task-20261217-third-party-notices.md`。
  - 目的: M1 の Release の前に、ファームウェアに入る第三者のソフトウェア・フォントのライセンス表示を zip に同梱し、設計書の PDF のフォントの表示も足す(U-18)。
  - 次: prompt の PR が wurly200a にマージされたら、main から `t/third-party-notices/notices` を切って作業する(close も同じ PR に含める)。そのあと、承認を得てタグ `m1` の Release(U-11)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-17 時点(task-20261217-third-party-notices 完了)

- **task-20261217-third-party-notices 完了**。詳細は `docs/results/task-20261217-third-party-notices.md`。
  - できたこと: ファームウェアの artifact と Release の zip に `THIRD-PARTY-NOTICES.txt` が入る。表(`src/firmware/third_party.toml`)にないものがリンクされると CI の `notices` が失敗する(ADR-0029)。設計書に、PDF に埋め込んだフォントの表を足した。U-18 をクローズ。
  - 次: **M1 の Release。** wurly200a の承認を得て、main にタグ `m1` を push する(`.github/workflows/release.yml` が公開の Release を作る)。PDF と zip が添付され、zip に `THIRD-PARTY-NOTICES.txt` が入っていることを確かめ、[REQ-108](requirements/REQ-108.md) を verified にして U-11 をクローズし、M1 を閉じる。そのあと M2 のフェーズを 10 から切る。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-17 時点(M1 完了)

- **M1(試作機)完了**。wurly200a の承認(「リリースを作成してください」、会話、2026-12-17)で、エージェントが main の `21c7cfb` にタグ `m1` を push し、公開の [Release](https://github.com/wurly200a/kyou-board/releases/tag/m1) ができた。
  - 添付: 設計書 PDF、回路図(PDF、KiCad のプロジェクトの zip)、ファームウェアの zip(`THIRD-PARTY-NOTICES.txt` 入り)。説明文から、その版のマニュアルとガイドへリンクしている(#178、#179)。ダウンロードして中身を確かめた。
  - 注意: Release のファームウェアには Wi-Fi の設定が入っていない(ADR-0024)ので、実機で使うには自分でビルドする。説明文にも書いた。
  - 要件: 20 件すべて verified([REQ-108](requirements/REQ-108.md) を最後に確認)。U-11 をクローズ。
  - 次: **M2(製品化とクラウド対応)の計画。** 内容は `docs/roadmap.md` の M2 の表(クラウド対応・OTA、基板・電池、筐体)だけで、要件はまだない。wurly200a と、何から始めるか・何がほしいかを話し、`docs/procedures/intake-requirement.md` で要件にしてから、フェーズを 10 から切る。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-19 時点(phase10 開始)

- **M2 の範囲を変えた**(wurly200a の指示、会話、2026-12-19。#181)。M2 は「ブレッドボードの筐体」だけにし、それまで M2 に予定していたもの(基板、電池、クラウド、OTA)は M3 以降に移した。筐体の要件を [REQ-115](requirements/REQ-115.md) として登録した。
- **phase10 開始**(wurly200a の依頼、会話、2026-12-19)。prompt は `docs/prompts/phase10.md`。
  - 目的: M1 のブレッドボードの試作機を 3D プリントの筐体に収める。筐体は build123d のコードと設定のテキストから作り、手元と CI で同じモデルと画像を作る。[REQ-115](requirements/REQ-115.md) を取り込んだ(planned)。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p10/s0-<slug>` を切って Step 0(収め方、ボタンの押し方、置き方、寸法と出どころ、build123d を動かす場所、タスクと CI、画像の確かめ方、印刷の条件、M2 の完了条件、成果物)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-19 時点(phase10 Step 0 承認)

- **phase10 Step 0 承認**(wurly200a の回答、#183 のコメント。wurly200a が #183 をマージ、2026-12-19)。`docs/prompts/phase10.md` の Addendum。
  - 決まったこと: 筐体は底・蓋・スタンドの 3 つ(スタンドは壁のネジと同じだるま穴で載せる)。ボタンは蓋と一体の板ばね。build123d は筐体用のイメージで動かし、イメージは手動のワークフローで ghcr に push して手元と CI で使う。コードと寸法はリポジトリ直下の `enclosure/`、部品の位置は `docs/hw/breadboard.toml` から読む。線画の SVG をコミットし、形は数値で確かめる。M2 の完了は、[REQ-115](requirements/REQ-115.md) が verified で、タグ `m2` の Release に筐体の zip があること。
  - 作業計画は `docs/results/phase10.md`: 1a イメージ / 1b タスクと CI / 2 形と画像 / 3(承認)印刷と実機 / 4 文書と Release。
  - 待っているもの: 印刷の条件と 8 項目の実測(wurly200a、Step 2 まで)。
  - 次: Step 1a(`p10/s1a-image`)。マージのあと、ワークフローを手動で実行してイメージを公開し、Step 1b へ。

## 2026-12-26 時点(phase10 Step 3 完了)

- **phase10 Step 3(印刷・組み立て・実機)完了**。wurly200a が印刷して組み立て、筐体に収めた状態で表示・知らせ・「済み」と取り消しが動くことを確かめた(会話、2026-12-26)。蓋の上から押す 3 つのボタン(SW1・SW2・BOOT)とも押せる。
  - 印刷は底 2 回・蓋 4 回。合わなかった寸法は実測で直した(#191〜#194。ブレッドボードの実寸、規制とツメ、OLED の窓の位置と斜めの羽根、BOOT の板ばね、スリット 5 本、OLED と LED の間の仕切り)
  - 写真は `docs/hw/photos/2026-12-26-*`。知らせの写真は、時計だけを差し替えたファームウェア(`scripts/probe/photo-clock/`)で撮り、撮影のあと通常のファームウェアに書き戻した
  - [REQ-115](requirements/REQ-115.md) の受け入れ基準のうち、収めた状態で使える・BOOT・スリット・実機の記録を満たした
  - 次: Step 4(文書・成果物): ガイド(印刷と組み立て)、設計書の 04・08 章、`docs/deliverables.md`、README の先頭、`release.yml`(筐体の zip)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-26 時点(phase10 Step 4 の PR)

- **phase10 Step 4(文書・成果物)の PR**: 筐体のガイド(`docs/guide/enclosure.md`)、設計書の 04 章(筐体)と 08 章(ジョブ・タスク・イメージ・Release)、`docs/deliverables.md` の筐体の行、README の先頭と「成果物」の画像(`docs/images/readme/`、`scripts/run.sh readme-images`)、`release.yml` に筐体の zip、マニュアルのボタンの押し方。[REQ-115](requirements/REQ-115.md) の受け入れ基準はすべて満たした。
  - 次: PR が wurly200a にマージされたら、phase10 を閉じる(close-phase)。そのあと、承認を得てタグ `m2` の Release。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-26 時点(phase10 完了)

- **phase10(ブレッドボードの筐体)完了**。詳細は `docs/results/phase10.md`。PR は #182〜#196(すべて wurly200a がマージ)。
  - できたこと: M1 のブレッドボードの試作機を、3D プリントの筐体(底・蓋・スタンド・磁石の詰め物)に収めて使える。蓋の上から SW1・SW2・BOOT が押せる。筐体は `enclosure/`(build123d と `parts.toml`)から `scripts/run.sh enclosure` で作り、CI のジョブ `enclosure` が形を確かめ、artifact に STEP・STL を出す。ガイドは `docs/guide/enclosure.md`、設計書は 04 章の「筐体」。
  - 確かめたこと: `scripts/run.sh ci` が通る(2026-12-26)。印刷して組み立て、実機で表示・知らせ・「済み」と取り消しが動く(wurly200a、2026-12-26)。[REQ-115](requirements/REQ-115.md) を verified にした。
  - 持ち越し・新しい課題: なし。
  - 次: **M2 の Release。** wurly200a の承認を得て、main にタグ `m2` を push する(`.github/workflows/release.yml` が公開の Release を作る)。設計書 PDF・回路図・ファームウェアの zip に加えて、筐体の zip(`kyou-board-enclosure-m2.zip`)が添付され、中に部品ごとの STEP・STL があることを確かめて、M2 を閉じる。そのあと、M3 以降の分け方とフェーズを wurly200a と決める。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-26 時点(M2 完了)

- **M2(ブレッドボードの筐体)完了**。wurly200a の承認(「m2 のリリースに進んでください」、会話、2026-12-26)を受け、wurly200a が close の PR(#197)をマージしたあとに、エージェントが main の `76e97e8` にタグ `m2` を push した。それで公開の [Release](https://github.com/wurly200a/kyou-board/releases/tag/m2) ができた。
  - 添付: 設計書 PDF、回路図(PDF、KiCad のプロジェクトの zip)、ファームウェアの zip、筐体の zip(`kyou-board-enclosure-m2.zip`)。筐体の zip をダウンロードして、底・蓋・スタンド・詰め物の 4 部品の STEP と STL(8 ファイル)が入っていることを確かめた。説明文から、その版の筐体のガイドへリンクしている。
  - 要件: [REQ-115](requirements/REQ-115.md) は verified(phase10 の close)。
  - 次: **M3 以降(製品化とクラウド対応)の計画。** 内容は `docs/roadmap.md` の M3 以降の表(クラウド対応と OTA、基板と電池、基板の筐体)だけで、要件はまだない。wurly200a と何から始めるかを話し、`docs/procedures/intake-requirement.md` に従って要件にしてから、フェーズを 11 から切る。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-26 時点(task-20261226-m3-direction 開始)

- **task-20261226-m3-direction 開始**(wurly200a の依頼、会話、2026-12-26)。prompt は `docs/prompts/task-20261226-m3-direction.md`。
  - 目的: M3 で一区切りにし(機能を足す M4 はありうる。ハードウェアの大きな変更は予定しない)、ブレッドボード版をこのリポジトリのハードウェアの完成形とする方向と、置き場所(主にキッチン。スタンド・磁石・壁)を、brief・README・roadmap・設計書に反映する。README の先頭に 3 通りの置き方の図を載せる。
  - 次: prompt の PR が wurly200a にマージされたら、main から `t/m3-direction/docs` を切って文書を直し、そのあと `t/m3-direction/placement-image` で図を作る。close のあと、M3 の要件を `docs/procedures/intake-requirement.md` で登録する。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-26 時点(task-20261226-m3-direction 完了)

- **task-20261226-m3-direction 完了**。詳細は `docs/results/task-20261226-m3-direction.md`。
  - できたこと: M3 で一区切りにする方向、ブレッドボード版をハードウェアの完成形とすること、主な置き場所をキッチンとすることを、brief・README・roadmap・設計書に反映した。やらないことと、過去の「M2」「M3 以降」の読み替えは、roadmap の M3 の節にある。README の概要とガイドに、3 通りの置き方の図を載せた。
  - 持ち越し・新しい課題: なし。
  - 次: **M3 の要件の登録。** `docs/procedures/intake-requirement.md` に従い、必須の範囲(go-han の情報の表示、アプリの切り替え、3 つのボタンでの操作)と、できればの範囲(本体からの Wi-Fi 設定、天気)を wurly200a と話して REQ にし、フェーズを 11 から切る。ボタンの割り当ては、今の「済み」と「取り消し」の動き([REQ-003](requirements/REQ-003.md))も変えるので、そのときに決める。公開リポジトリなので、go-han の接続先、家族の名前、実際の予定は書かない。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-26 時点(task-20261226-github-pages 開始)

- **task-20261226-github-pages 開始**(wurly200a の依頼、会話、2026-12-26)。prompt は `docs/prompts/task-20261226-github-pages.md`。
  - 目的: GitHub Pages で、紹介・ガイド・マニュアルのサイトを公開する。今ある情報をそのまま載せ、`docs/guide/`・`docs/manual/` の中身は変えない。ゴミの日を自分の地域に合わせる手順は M3 で扱う(roadmap の U-27)。
  - 次: prompt の PR が wurly200a にマージされたら、main から `t/github-pages/site` を切って始める。M3 の要件の登録は、この task のあと。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-26 時点(task-20261226-github-pages 完了)

- **task-20261226-github-pages 完了**。詳細は `docs/results/task-20261226-github-pages.md`。
  - できたこと: <https://wurly200a.github.io/kyou-board/> に、トップページ・ガイド・マニュアルを公開した。`docs/` か `site/` の変更は、main に入るとすぐ公開される。PR では CI の `site` がリンク切れを確かめる。
  - 持ち越し・新しい課題: U-27(ゴミの日を自分の地域に合わせる手順。M3 で扱う)。
  - 次: M3 の前に wurly200a がやりたいことの残りを聞く。そのあと、M3 の要件の登録(`docs/procedures/intake-requirement.md`。範囲は roadmap の M3 の節)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-27 時点(task-20261227-m3-plan 開始)

- **task-20261227-m3-plan 開始**(wurly200a の依頼、会話、2026-12-27)。prompt は `docs/prompts/task-20261227-m3-plan.md`。
  - 目的: M3 の範囲・クローズ条件・フェーズの順を文書にして要件を登録し、実装の前に画面・ボタン操作・設定画面を試作して仕様を決める。
  - 次: prompt の PR が wurly200a にマージされたら、main から `t/m3-plan/docs` を切って文書の変更と要件の登録を行い、そのあと `t/m3-plan/mock` で試作する。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-27 時点(task-20261227-m3-plan 完了)

- **task-20261227-m3-plan 完了**。詳細は `docs/results/task-20261227-m3-plan.md`。
  - できたこと: M3 の範囲・完了条件・phase11〜15 を roadmap に書き、要件 REQ-007〜021 を登録した。画面・操作・設定画面を試作し、決まったことを要件に反映した。
  - 持ち越し: phase11 の Step 0 で、大きさとメモリの計測、go-han のデータの形・画面の形・直前の変更の時間を決める。phase14 の Step 0 で、雨の通知の条件を決める。
  - 次: **phase11 を始める**(`docs/procedures/start-phase.md`。対象の REQ は roadmap の M3 の表)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-27 時点(phase11 開始)

- **phase11 開始**(wurly200a の依頼、会話、2026-12-27)。prompt は `docs/prompts/phase11.md`。
  - 目的: 3 つのボタンで画面を切り替え、ゴミ出しと go-han の知らせを同じ操作で扱う。go-han の 3 日分の予定と直前の変更を出し、家での利用を始める。対象は [REQ-003](requirements/REQ-003.md)(Enter への変更)、[REQ-007](requirements/REQ-007.md)〜[REQ-011](requirements/REQ-011.md)、[REQ-016](requirements/REQ-016.md)、[REQ-020](requirements/REQ-020.md)、[REQ-021](requirements/REQ-021.md)(planned)。
  - 注意: go-han の #12 はまだマージしない(外からの http のポートが開いている)。本体は HTTPS だけを使う。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p11/s0-<slug>` を切って Step 0(go-han への接続、大きさとメモリの計測、データと画面の形、直前の変更、知らせ、設定の範囲、分割案)。それまでに、wurly200a が接続先を `.env.local` に書く。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-27 時点(phase11 Step 0 承認、11a〜11c に分割)

- **phase11 Step 0 承認**(wurly200a の回答、会話。wurly200a が #214 をマージ、2026-12-27)。`docs/prompts/phase11.md` の Addendum。
  - 決まったこと: go-han は今の `/api/meals` を 5 分ごとに HTTPS で取り、3 日 × 4 人の表で出す。今日と明日の食事が変わったら知らせる。Enter は知らせの確認と「済み」。夜の消灯は 23:00〜6:00。漢字は第 2 水準まで。利用者が設定を変えて保存する基準は phase12。
  - go-han の表の記号はアイコンにする(塗った家、斜めの縞の包み、×)。絵は `scripts/probe/gohan/screen/main.cpp` の `kHouseFill`・`kWrapDiag`・`kCross`。
- **phase11a 開始**。prompt は `docs/prompts/phase11a.md`(親は `docs/prompts/phase11.md`)。
  - 目的: 3 つのボタンを − / + / Enter にし、画面の並びと知らせの仕組みを作る([REQ-003](requirements/REQ-003.md)、[REQ-007](requirements/REQ-007.md)、[REQ-009](requirements/REQ-009.md))。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p11a/s0-<slug>` を切って Step 0(画面の文と形、Enter を続けて押したときの動き、アプリの層の形)。11b の prompt は 11a を閉じてから。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-27 時点(phase11a Step 0 承認)

- **phase11a Step 0 承認**(wurly200a が #216 をマージし、進めるよう指示、会話、2026-12-27)。`docs/prompts/phase11a.md` の Addendum。
  - 決まったこと: Enter で「済み」と取り消し、二度押しを防ぐ 1 秒、知らせは朝晩とも下の帯で、残りの件数を右端に出す。知らせはためずに、各機能の状態から毎回作る。
  - 作業計画は `docs/results/phase11a.md`: 1 ボタン / 2 知らせ / 3 画面の並び / 4(承認)実機と文書。
  - 次: Step 1(`p11a/s1-buttons`)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26。

## 2026-12-27 時点(phase11a 完了)

- **phase11a 完了**。詳細は `docs/results/phase11a.md`。
  - できたこと: ボタンを − / + / Enter にし、Enter で「済み」と取り消し。知らせは朝晩とも下の帯に 1 件ずつ。機能を足すと使える、画面の並び・30 秒で戻る動き・知らせの順と残りの件数(ADR-0032)。
  - 確かめたこと: 実機で、3 つのボタン、前の晩と朝の帯、済み、取り消し、二度押し(wurly200a、会話、2026-12-27)。ボードには製品版(#219 まで)が入っている。
  - 要件: [REQ-003](requirements/REQ-003.md) は verified、[REQ-007](requirements/REQ-007.md) と [REQ-009](requirements/REQ-009.md) は implemented。
  - 持ち越し(11b): 実機での画面の切り替えと知らせの重なり、無効の機能が知らせないこと([REQ-009](requirements/REQ-009.md))、Wi-Fi をつないだ実機のメモリの計測。11c: README の朝の写真。
  - 新しい課題: U-28(ホストのビルドを同時に動かすと記録が壊れることがある)。
  - 次: **phase11b の prompt を作る**(`docs/procedures/start-phase.md`。親は `docs/prompts/phase11.md`、決まったことは `docs/results/phase11.md` と親の Addendum)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28。

## 2026-12-27 時点(phase11b 開始)

- **phase11b 開始**(wurly200a が #221 をマージ、2026-12-27)。prompt は `docs/prompts/phase11b.md`(親は `docs/prompts/phase11.md`)。
  - 目的: go-han の 3 日分の予定を表で出し、今日と明日の食事の変更を知らせる。漢字の一式を入れる。対象は [REQ-008](requirements/REQ-008.md)、[REQ-010](requirements/REQ-010.md)、[REQ-011](requirements/REQ-011.md)、[REQ-016](requirements/REQ-016.md)。11a の持ち越し([REQ-007](requirements/REQ-007.md)、[REQ-009](requirements/REQ-009.md))も実機で確かめる。
  - 注意: 公開のリポジトリなので、接続先・トークン・名前・実際の予定を入れない。go-han の #12 はまだマージしない。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p11b/s0-<slug>` を切って Step 0(知らせの文、画面の細部、保存の形、タスクの分け方、証明書の期限の確認)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28。

## 2026-12-27 時点(phase11b Step 0 承認)

- **phase11b Step 0 承認**(wurly200a の回答、会話。wurly200a が #223 をマージ、2026-12-27)。`docs/prompts/phase11b.md` の Addendum。
  - 決まったこと: 日は「27日・28月・29火」。変更の知らせは表と同じアイコンで 1 件ずつ、3 件以上はまとめて Enter 1 回。QEMU の接続先は模擬サーバに固定し、実機は `https://` だけ。
  - 作業計画は `docs/results/phase11b.md`: 1 秘密情報 / 2 漢字 / 3 解析と比較 / 4 取得と模擬サーバ / 5 画面と知らせ / 6(承認)実機と文書。1〜3 は並べて進められる。
  - 次: Step 1(`p11b/s1-secrets`)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28。

## 2026-12-27 時点(phase11b 完了)

- **phase11b 完了**。詳細は `docs/results/phase11b.md`。
  - できたこと: go-han の 3 日分の予定の画面(つないだときは、これがふだんの画面)と、今日・明日の変更の知らせ(帯、LED、Enter で確認)。漢字は第 2 水準まで。接続先がなければ今までと同じ(ADR-0033、ADR-0034)。
  - 確かめたこと: 実機で、自宅の go-han からの取得と表示、画面の切り替え、架空の予定での変更の知らせとゴミ出しとの重なり(wurly200a、会話、2026-12-27)。メモリは足りていて、PSRAM は要らない。ボードには製品版(#231 まで)が入っている。
  - 要件: [REQ-007](requirements/REQ-007.md)、[REQ-009](requirements/REQ-009.md)、[REQ-010](requirements/REQ-010.md)、[REQ-011](requirements/REQ-011.md)、[REQ-016](requirements/REQ-016.md) は verified。[REQ-008](requirements/REQ-008.md) の残り(設定の変更と保存)は phase12。
  - 実機で確かめていないこと: 3 件以上をまとめた知らせと、夜間の点滅なし(単体テストと QEMU まで)。
  - 注意: 実機のテストで、実際の go-han の予定を変えない(家族の Slack に通知が届く)。`scripts/probe/fake-meals/` を使う。
  - 次: **phase11c の prompt を作る**(`docs/procedures/start-phase.md`。親は `docs/prompts/phase11.md`。夜の消灯と焼き付き対策、固まったときの再起動、README とサイト)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28。

## 2026-12-28 時点(phase11c 開始)

- **phase11c 開始**(prompt の PR のマージで確定)。prompt は `docs/prompts/phase11c.md`(親は `docs/prompts/phase11.md`)。
  - 目的: 画面の自動消灯、固まったときの再起動、通信が止まって戻るときの確認。README とサイトを phase11 の終わりの姿に合わせる。対象は [REQ-020](requirements/REQ-020.md)、[REQ-021](requirements/REQ-021.md)。
  - 決まったこと: 起動か最後のボタンから 1 分で OLED を消し、ボタンで戻す。知らせは LED だけ。ディープスリープは使わない(wurly200a の回答、会話、2026-12-28)。親の Step 0 の「23:00〜6:00 の消灯」と表示ずらしはやめた。
  - ボードには製品版(#231 まで)が入っている。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p11c/s0-<slug>` を切って Step 0(見張りの対象と時間、復帰の確かめ方、`sim-test` での消灯の扱い)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28。

## 2026-12-28 時点(phase11c Step 0 承認)

- **phase11c Step 0 承認**(wurly200a の回答、会話。wurly200a が #233 をマージ、2026-12-28)。`docs/prompts/phase11c.md` の Addendum。
  - 決まったこと: 画面のループと入力は 30 秒、go-han の結果は 15 分届かなければ再起動する。Wi-Fi の対策は、実機で 10 分以上切って試すまで足さない。
  - 作業計画は `docs/results/phase11c.md`: 1 画面の自動消灯 / 2 見張りと再起動 / 3(承認)実機と文書 / 4 README とサイト。1 と 2 は並べて進められる。
  - 注意: 見張りによる再起動のあと、QEMU では起動に失敗した。QEMU だけの問題とみているが(推定)、Step 3 で必ず実機で確かめる。
  - 次: Step 1(`p11c/s1-screen-off`)と Step 2。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28。

## 2026-12-29 時点(phase11c 完了、phase11 完了)

- **phase11c と、親の phase11 が完了**。詳細は `docs/results/phase11c.md`。
  - できたこと: 画面は起動か最後のボタンから 1 分で消え、ボタンで点く。消えている間の知らせは LED だけ。固まったら自分で再起動する(ADR-0035、ADR-0036)。README・サイト・マニュアルも今の動きに合わせた。
  - 確かめたこと: 実機で、消灯・点灯と LED の知らせ(wurly200a、会話、2026-12-29)、固まったあとの再起動、go-han につながらない状態からの復帰。ボードには製品版(#235 まで。以降は文書だけ)が入っている。
  - 要件: [REQ-020](requirements/REQ-020.md) は verified、[REQ-021](requirements/REQ-021.md) は implemented(phase12 へ)。
  - 持ち越し(phase12): Wi-Fi が長く切れて戻る動きの実機の確認。別の SSID を設定し、その SSID を消して戻す(家の Wi-Fi は止めない)。[REQ-008](requirements/REQ-008.md) の、設定を変えて保存する基準。
  - 新しい課題: U-29(筐体に入れた朝の写真)、U-30(文書だけの PR のチェックを減らす)。
  - 次: **phase12 の prompt を作る**(`docs/procedures/start-phase.md`。Wi-Fi の初期設定、設定の保存、設定画面の土台。申し送りは `docs/results/phase11c.md`)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-30 時点(phase12 開始)

- **phase12 開始**(wurly200a の依頼、会話、2026-12-30)。prompt は `docs/prompts/phase12.md`。
  - 目的: ビルドし直さずに、本体のアクセスポイントから Wi-Fi を設定し、その後は家のネットワークのブラウザから設定を変える。対象は [REQ-012](requirements/REQ-012.md)、[REQ-013](requirements/REQ-013.md)、[REQ-014](requirements/REQ-014.md)(planned)と、[REQ-008](requirements/REQ-008.md)・[REQ-021](requirements/REQ-021.md) の残り。
  - 注意: 実機は家で使っているので、テストは wurly200a の許可を得てから行い、終わったら製品版と設定を戻す。ボードには製品版(#235 まで)が入っている。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p12/s0-<slug>` を切って Step 0(QEMU での設定画面の確認、大きさと保存の計測、初期設定の流れ、認証、設定の形、分割案)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-30 時点(phase12 Step 0 承認、12a・12b に分割)

- **phase12 Step 0 承認**(wurly200a の回答、会話。wurly200a が #240 をマージ、2026-12-30)。`docs/prompts/phase12.md` の Addendum。
  - 決まったこと: 初期設定は QR コードと文字で案内し、保存したら再起動して確かめる。一度つながった Wi-Fi が切れても、アクセスポイントには戻らない。初期設定に戻すと、Wi-Fi と本体のパスワードだけを消す。ビルド時の Wi-Fi(`.env.local`)はなくす。go-han の接続先とトークンは `.env.local` のまま。
  - 食事の予定のローカル版([REQ-022](requirements/REQ-022.md))を M3 に足し、phase16 とした(順は 14 → 16 → 15)。
- **phase12a 開始**。prompt は `docs/prompts/phase12a.md`(親は `docs/prompts/phase12.md`)。
  - 目的: スマートフォンから本体の Wi-Fi を設定し、− と + の長押しでやり直せるようにする([REQ-012](requirements/REQ-012.md)、[REQ-013](requirements/REQ-013.md)、[REQ-021](requirements/REQ-021.md))。
  - 注意: 12a の途中の版は、家の本体に入れない。実機のテストは wurly200a の許可を得てから。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p12a/s0-<slug>` を切って Step 0(状態の移り方、受け付ける Wi-Fi、画面の文、確かめ方、移行)。12b の prompt は 12a を閉じてから。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-30 時点(phase12a Step 0 承認)

- **phase12a Step 0 承認**(wurly200a の回答、会話。wurly200a が #242 をマージ、2026-12-30)。`docs/prompts/phase12a.md` の Addendum。
  - 決まったこと: Wi-Fi の設定と本体のパスワードは、専用の保存場所(16 KB)に置き、初期設定に戻すと丸ごと消す。受け付けるのは WPA2 / WPA3 だけ。`.env.local` の `KYOU_WIFI_*` は使わなくなる。
  - 作業計画は `docs/results/phase12a.md`: 1 設定の型と保存場所 / 2 Web サーバとページ / 3 初期設定の画面と流れ / 4 実機のアクセスポイント / 5 長押しで初期設定に戻す / 6(承認)実機と文書。5 は 1 のあと、2〜4 と並べて進められる。
  - 注意: 4 と 5 の両方が入るまで、家の本体に書き込まない(一度つながった Wi-Fi を変えられないため)。
  - 次: Step 1(`p12a/s1-wifi-settings`)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-30 時点(phase12a 完了)

- **phase12a 完了**(wurly200a が #249 までをマージ、2026-12-30。この節の PR のマージで閉じる)。結果は `docs/results/phase12a.md`。
  - できたこと: Wi-Fi の設定がないと、本体がアクセスポイントになり、QR コードを出す。スマートフォンのブラウザで家の Wi-Fi を設定する。つながらなければ理由を出してやり直せる。− と + の 5 秒長押しで初期設定に戻す。ビルド時の Wi-Fi(`.env.local` の `KYOU_WIFI_*`)は使わなくなった(ADR-0037、ADR-0038)。
  - 確かめたこと: 実機と iPhone で、設定、違うパスワード、長押し、電源の入れ直し、別の SSID を約 11 分(推定)切って戻す動き(wurly200a、2026-12-30)。ボードには製品版(#248 まで。以降は文書だけ)が入り、家の Wi-Fi の設定で動いている。
  - 要件: [REQ-012](requirements/REQ-012.md)、[REQ-013](requirements/REQ-013.md) は verified。[REQ-021](requirements/REQ-021.md) は implemented(残りは天気の分。phase14 へ)。
  - 持ち越し: なし。新しい課題: なし。
  - 次: **phase12b の prompt を作る**(`docs/procedures/start-phase.md`。家のネットワークから開く設定画面、情報の画面、機能の有効・無効と順。README とサイト。親は `docs/prompts/phase12.md`、決まったことは `docs/results/phase12.md` の「決めること」、申し送りは `docs/results/phase12a.md`)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-31 時点(phase12b 開始)

- **phase12b 開始**(wurly200a の依頼、会話、2026-12-31。prompt の PR のマージで確定)。prompt は `docs/prompts/phase12b.md`(親は `docs/prompts/phase12.md`)。
  - 目的: 家のネットワークのブラウザから、使う機能・表示の順・ふだんの画面を変えられるようにする。README とサイトを phase12 の終わりの姿に合わせる。対象は [REQ-008](requirements/REQ-008.md)、[REQ-014](requirements/REQ-014.md)。
  - 注意: 家のネットワークに出すページは、必ずログインを通す。実機のテストは wurly200a の許可を得てから。ボードには製品版(#248 まで)が入っている。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p12b/s0-<slug>` を切って Step 0(設定画面で Wi-Fi を変えるか、機能の組み合わせと既定、ログイン、情報の画面、確かめ方)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-31 時点(phase12b Step 0 承認)

- **phase12b Step 0 承認**(wurly200a の回答、会話。wurly200a が #252 をマージ、2026-12-31)。`docs/prompts/phase12b.md` の Addendum。
  - 決まったこと: Wi-Fi は設定画面では変えず、長押しに一本化する。画面は 1 つの並びにし、いちばん上がふだんの画面。情報の画面には帯を重ねない。「すべて消す」は「済み」と予定の記録も消す。
  - 作業計画は `docs/results/phase12b.md`: 1 設定の型とログインの決まり / 2 情報の画面と名前 / 3 並びと有効・無効の反映 / 4 Web サーバと設定のページ / 5(承認)実機と文書。1 と 2 は並べて進められる。
  - 次: Step 1(`p12b/s1-settings-model`)と Step 2。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-31 時点(phase12b・phase12 完了)

- **phase12b と、親の phase12 が完了**(wurly200a が #259 までをマージ、2026-12-31。この節の PR のマージで閉じる)。結果は `docs/results/phase12b.md` と `docs/results/phase12.md`。
  - できたこと: 家のネットワークのブラウザから、使う機能・画面の順・ふだんの画面を変えられる。本体の「ブラウザで設定」の画面に、名前(mDNS)・アドレス・パスワードが出る。ログインしなければ読み書きできない。「すべて消す」で中身を残さず消せる(ADR-0039、ADR-0040)。README の先頭とサイトも合わせた。
  - 確かめたこと: 実機と、iPhone、Windows 11 の Chrome で、並べ替え、機能を切る、電源の抜き差し、書き込み直し、すべて消す(wurly200a、2026-12-31)。ボードには製品版(#259 まで。以降は文書だけ)が入り、家の Wi-Fi と既定の並び(食事の予定が先頭)で動いている。
  - 要件: [REQ-008](requirements/REQ-008.md)、[REQ-014](requirements/REQ-014.md) は verified。
  - 持ち越し: なし。新しい課題: なし。
  - 次: **phase13 の prompt を作る**(`docs/procedures/start-phase.md`。ゴミ出しの地域の設定と、設定の書き出し・読み込み。対象は [REQ-015](requirements/REQ-015.md)、[REQ-018](requirements/REQ-018.md)。申し送りは `docs/results/phase12b.md`)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-31 時点(phase13 開始)

- **phase13 開始**(wurly200a の依頼、会話、2026-12-31。prompt の PR のマージで確定)。prompt は `docs/prompts/phase13.md`。
  - 目的: ビルドせずに、設定画面で自分の地域のゴミの日と知らせる時刻を入れられるようにし、設定をファイルに書き出し・読み込みできるようにする。対象は [REQ-015](requirements/REQ-015.md)、[REQ-018](requirements/REQ-018.md)(planned)。課題 U-27 をこのフェーズに移した。
  - 注意: 出荷時の状態から作った人の地域のルールを外すので、家の本体には、書き込んだその場で今のルールを入れ直す。実機のテストは wurly200a の許可を得てから。ボードには製品版(#259 まで)が入っている。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p13/s0-<slug>` を切って Step 0(出荷時の状態、入力の画面、誤りの伝え方、時刻、保存と書き出しの形、分割案)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30。

## 2026-12-31 時点(phase13 Step 0 承認)

- **phase13 Step 0 承認**(wurly200a の回答、会話。wurly200a が #262 をマージ、2026-12-31)。`docs/prompts/phase13.md` の Addendum。
  - 決まったこと: 書式に「特定の月だけ」と「期間」を足す。プリセットは一般的なひな形を本体に入れ、特定の自治体の表は入れない。2 年分を持ち、始まりの日に切り替える。期限を過ぎても知らせ続ける。作った人の地域はファームウェアから外す。対象に [REQ-023](requirements/REQ-023.md) を足した。
  - 作業計画は `docs/results/phase13.md`: 1 書式と検査 / 2 時刻と本体への反映 / 3 設定の API / 4 設定のページとプリセット / 5 書き出しと読み込み / 6(承認)実機と文書。
  - 次: 「設定のしかたの案」(`docs/results/phase13.md`)のレビューを wurly200a に頼む。マージされたら Step 1(`p13/s1-<slug>`)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30、U-31。

## 2027-01-02 時点(phase13 完了)

- **phase13 が完了**(wurly200a が #271 までをマージ。この節の PR のマージで閉じる)。結果は `docs/results/phase13.md`。
  - できたこと: ビルドせずに、ブラウザの設定画面で、自分の地域のゴミの日と知らせる時刻を入れられる。よくある形から選んで直し、1 年の一覧で確かめる。設定をファイルに控えて戻せる。書き込んだだけの本体には、どの地域の表も入っていない(ADR-0041、ADR-0042)。
  - 確かめたこと: 家の本体に #271 までの製品版を書き込み、パソコンで家の表を読み込み、iPhone で書き出し、読み込み、編集をした(wurly200a、2027-01-02)。
  - **残した確認(U-32):** 変えた時刻の知らせ、電源の抜き差し、自治体の表との照合。後回しにして先に進む(wurly200a、会話)。**本体には仮の設定(1/3 に可燃、前の晩は 17:00 から)が入っている。** 確認のあと、控えたファイルで元に戻す。
  - 要件: [REQ-015](requirements/REQ-015.md)、[REQ-018](requirements/REQ-018.md)、[REQ-023](requirements/REQ-023.md) は implemented。[REQ-024](requirements/REQ-024.md)(内訳の表示)と [REQ-025](requirements/REQ-025.md)(パスワードを毎回入れずに済む)は proposed。
  - 新しい課題: U-31、U-32。
  - 次: **phase14 の prompt を作る**(`docs/procedures/start-phase.md`。天気予報と雨の知らせ。対象は [REQ-017](requirements/REQ-017.md) と、[REQ-021](requirements/REQ-021.md) の古い天気を出し続けない基準。申し送りは `docs/results/phase13.md`)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30、U-31。

## 2027-01-02 時点(phase14 開始)

- **phase14 開始**(wurly200a の回答、会話、2027-01-02。prompt の PR のマージで確定)。prompt は `docs/prompts/phase14.md`。
  - 目的: 設定した地点の天気を本体で見られ、雨が降りそうなときに知らせる。設定画面に、毎回パスワードを手で入れずに入れるようにする。対象は [REQ-017](requirements/REQ-017.md)、[REQ-021](requirements/REQ-021.md)(古い天気の基準)、[REQ-025](requirements/REQ-025.md)。
  - 注意: 家の地点を、コード・テスト・文書・ログに入れない。実機のテストは wurly200a の許可を得てから。ボードには製品版(#271 まで)が入っている。phase13 の確認の残り(U-32)が終わるまでは、仮の設定のまま。
  - 次: prompt の PR が wurly200a にマージされたら、main から `p14/s0-<slug>` を切って Step 0(天気の取得元、地点の入れ方、画面、雨の条件、ログインの続け方、分割案)。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30、U-31。

## 2027-01-02 時点(phase14 Step 0 承認)

- **phase14 Step 0 承認**(wurly200a の回答、会話。wurly200a が #274 をマージ、2027-01-02)。`docs/prompts/phase14.md` の Addendum。
  - 決まったこと: 一度ログインした端末は、本体の再起動のあとも切れない。本体の画面の QR コードでもログインできる。天気は気象庁の予報を使い、区域を一覧から選ぶ。雨の知らせは、朝 6:00〜9:00 に降水確率 50% 以上(変えられる)。
  - 作業計画は `docs/results/phase14.md`: 1 ログインを残す / 2 QR コードの画面 / 3 予報と雨の判断(core) / 4 天気の画面と取得 / 5 天気の設定のページ / 6(承認)実機と文書。1 と 3 は並べて進められる。
  - 次: Step 1(`p14/s1-lasting-login`)。Step 2 のあとに、wurly200a の許可を得て、家の本体に一度書き込む。人の判断待ちの課題: U-17、U-20、U-21、U-22、U-23、U-26、U-28、U-30、U-31。U-32(phase13 の確認の残り)も続いている。
