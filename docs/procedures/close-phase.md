# 手順: フェーズを閉じる(close-phase)

> きっかけ: 「フェーズを閉じて」「phaseXX 完了」と頼まれたとき。
> 目的: フェーズの記録を残し、次のセッションが status.md の末尾の節だけで再開できる状態にする。
> 子フェーズ(`phaseXXa` など)は、子ごとにこの手順で閉じる。

## 手順

1. 完了条件を確認する
   - `docs/prompts/phaseXX.md` の完了条件と Addendum を読む
   - このフェーズの Step の PR がすべて main にマージされている(未マージがあれば閉じずに報告)
   - main から `pXX/close` を切り、`scripts/run.sh ci` を実行し、`logs/ci.log` で成功を確認する(失敗なら閉じずに報告)
   - 未接続・無効の裏に置いたままのコード(`docs/workflow.md` §8)が残っていないか確認する。残すなら results に書き、roadmap の「フェーズ未割当の課題」に積む
2. results を書く
   - `docs/results/_template.md` を元に `docs/results/phaseXX.md` を作成(Step 0 の結果を書いたファイルがあれば、それに追記する)
   - 「PR」の表を書く。材料は `gh pr list --state merged --search "phaseXX in:title" --json number,title,mergedAt`
     (タイトルの `(phaseXX ...)` で拾う。子フェーズは子の番号で)。マージ条件の型は Step 0 の作業計画から写す
   - REQ ごとの結果状態と **根拠**(テスト名、ログ、`captures/` のパス、確認手順)を書く。REQ-ID はリンクで書く
   - 判断と理由。重要な判断は ADR にしてリンク。人が決めたものは、ユーザー名と根拠を書く(`docs/workflow.md` §2「人の書き方」)
   - 作業中に見つけた要求・制約は「新規提案 REQ」に書き、`docs/procedures/intake-requirement.md` に従って登録する
3. 証拠を整理する
   - results から参照した `captures/` のうち、判断の根拠として**残すべきもの**(人が選んだ案の画像、配線の写真など)を
     `docs/images/` か `docs/hw/photos/` にコミットし、results の参照先をそちらに直す
   - 数値の出し直しに使ったスクリプトが `scripts/` にコミットされていることを確認する
4. 要件の状態を更新する
   - 根拠があるものだけ `implemented` / `verified` にする
   - 持ち越しは `planned` のまま `phase:` を次フェーズに(人に確認し、確認した人をユーザー名と根拠で results に書く)
5. 成果物の更新を確かめ、文書の未反映を記録する
   - `docs/deliverables.md` に従い、このフェーズで更新すべき成果物を更新したかを確かめ、results の「成果物の更新」に書く
     (更新が無ければ「変更なし」。更新の時期に当たったのに更新していないものは、理由を書いて下の課題に積む。`docs/workflow.md` §2「deliverables.md」)
   - `implemented` にした REQ について、`docs/architecture/` や `docs/hw/` に反映されているか確認
   - 反映されていないものは `docs/roadmap.md` の「フェーズ未割当の課題」に積む(ここで無理に書かなくてよい)
   - results に書いた持ち越し・新しい課題も同じ表に積み、このフェーズで片付いた課題はクローズする(取り消し線と経緯)
6. 運用文書を更新する
   - `docs/roadmap.md`: 該当フェーズを `done`。Phase 列に `[results](results/phaseXX.md)` がなければ付ける。必要なら後続フェーズを追加・修正
     (子フェーズの場合: 次の子があれば、その prompt を `docs/procedures/start-phase.md` で作る。最後の子なら親の行も `done`)
   - `docs/status.md`: 末尾に `## YYYY-MM-DD 時点(phaseXX 完了)` の節を足す(過去の節は書き換えない。形は `docs/workflow.md` §2)。
     何ができたか、確かめたこと、持ち越しと新しい課題(U-番号)、次にやること
7. ハーネスの見直し
   - results の「ハーネスの観点」を書く。PR の本数と大きさは、PR タイトルの `(phaseXX step N)` で
     `gh pr list --state merged --search "phaseXX in:title"` から数えられる
   - このフェーズで分かった、どのフェーズでも使う手順・環境の知見を `docs/workflow.md` か `docs/procedures/` に反映する
     (反映不要と判断した場合もそれでよい。ハーネスの変更は main から切った `harness-change/<slug>` で main への PR にし、タイトルを `harness:` で始める。
     `docs/workflow.md` §7「ブランチの役割」)
8. コールドスタートテスト
   - 「AGENTS.md と status.md の末尾の節だけで次の作業が分かるか」を自分で確認し、不足があればその節を補う(まだ PR の中なので直してよい)
9. コミットし(`docs: close phaseXX`)、`docs/procedures/open-pr.md` で PR を出して、人に要約を提示する。
   results の確定は PR のマージ時点

## してはいけないこと

- 確定した prompt の本文を書き換える(訂正は Addendum)
- 根拠なしに REQ を implemented / verified にする
- close の PR をエージェントがマージする
