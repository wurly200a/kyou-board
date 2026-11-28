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
