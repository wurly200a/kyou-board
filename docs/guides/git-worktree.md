# git worktree の使い方(人が手で作業するときの手引き)

> ハーネスの変更を、フェーズの作業と並行して別のディレクトリで行うための手引き。
> ブランチの規約の正本は `docs/workflow.md` §7。この文書は操作の説明だけを書く。

## worktree とは

1 つのリポジトリ(`.git` の中身)を共有したまま、**作業ディレクトリを複数持てる**仕組み。

```
kyou-board/            ← 本体の作業ディレクトリ(例: main や pXX/... を checkout)
  .git/                ← 履歴・ブランチの実体はここだけ
kyou-board-harness/    ← もう 1 つの作業ディレクトリ(例: harness-change/<slug>)
  .git                 ← ファイル。「本体の .git を使う」と書いてあるだけ
```

- コミット・ブランチ・リモートは共有。どちらの worktree でコミットしても、もう一方から見える。fetch も 1 回で済む
- clone し直すのと違い、ディスクもネットワークもほとんど使わない
- 作業ディレクトリが分かれているので、stash や checkout なしで、フェーズの作業とハーネスの修正を並行できる。
  `build/`・`logs/` など git 管理外のファイルも混ざらない

### 制約: 同じブランチは 1 か所でしか checkout できない

両方の worktree でコミットするとブランチの先端がずれるため、git が禁止している。
別の worktree が使っているブランチに切り替えようとすると、次のように止まる。

```
fatal: 'harness' is already used by worktree at '/home/.../kyou-board-harness'
```

対処は「その worktree で作業する」か「その worktree で別のブランチに切り替える / worktree を消す」。

## よく使うコマンド

```bash
git worktree list                                  # 一覧(パス、HEAD、ブランチ)

# ハーネスの変更用に、origin/harness から新しいブランチを切って worktree を作る(workflow.md §7)
git fetch origin
git worktree add -b harness-change/<slug> ../kyou-board-harness origin/harness

# 既にある worktree で、次のハーネスの変更を始める
cd ../kyou-board-harness
git fetch origin
git switch -c harness-change/<slug> origin/harness

# 既存のブランチをそのまま worktree で開く
git worktree add ../kyou-board-harness harness

git worktree remove ../kyou-board-harness          # 消す(未コミットの変更があると止まる。--force で強制)
git worktree prune                                 # ディレクトリを手で消してしまったときの後始末
```

- worktree を消しても、ブランチとコミットは残る(実体は本体の `.git` にある)
- worktree の中でも `scripts/run.sh` はそのディレクトリを基準に動く(`REPO_ROOT` はその worktree)。ログもその worktree の `logs/` に出る

## magit からの操作

worktree の操作は `Z`(Worktree のメニュー)にまとまっている。

| キー | 内容 |
|---|---|
| `Z b` | 既存のブランチを、新しい worktree で checkout する |
| `Z c` | 新しいブランチを作って、新しい worktree で checkout する |
| `Z g` | 別の worktree に移動する(その worktree の magit-status を開く) |
| `Z k` | worktree を消す |
| `Z m` | worktree のディレクトリを移動する |

- worktree のディレクトリでファイルを開いて `magit-status` を実行すると、その worktree の status 画面が開く。別のリポジトリのように扱える
- 別の worktree が使っているブランチを `b b` で選ぶと、上の `already used by worktree` のエラーになる
- 既定では status 画面に worktree の一覧は出ない。出す場合は設定に次を足す

  ```elisp
  (magit-add-section-hook 'magit-status-sections-hook
                          'magit-insert-worktrees nil t)
  ```

## このリポジトリでの使い方

1. 本体(`kyou-board/`)でフェーズの作業をする(`pXX/...` のブランチ)
2. ハーネスの改善に気づいたら、`../kyou-board-harness` で `harness-change/<slug>` を切って直し、harness への PR にする
3. harness への PR がマージされたら、harness → main の PR(マージコミット)
4. main に入ったら、本体の作業ブランチを main に rebase する(`git fetch origin && git rebase origin/main`)

harness の worktree は、作業が終わったら `origin/harness` の最新に戻しておく(`git switch --detach origin/harness` など)。
`harness` ブランチ自体を worktree で checkout したままにすると、本体で `harness` に切り替えられない。
