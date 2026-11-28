# 個人用の追加指示(herdr を使う人向け)の例

> ペインの利用自体は設定なしで有効(`RUN_BACKEND=auto`)。このファイルは、エージェントに追加で伝えたいことがある人向けの例。
> リポジトリの外(例: `~/.config/agent-instructions/herdr/AGENTS.md`)にコピーして使う。
> Copilot CLI なら `COPILOT_CUSTOM_INSTRUCTIONS_DIRS` にそのディレクトリを追加すると読み込まれる。
> リポジトリの作法(run.sh 経由・logs を読む)は変わらない。実行先が herdr のペインになるだけ。

- herdr の中では、`scripts/run.sh <task>` は herdr のペインで実行される(`RUN_BACKEND` の既定 `auto`。設定は不要)
  (仕組みは `docs/workflow.md` §5「herdr バックエンド」)。
- 通常のタスクは、run.sh が完了を待って終了コードを返す。結果は終了コードと `logs/<task>.log` で判断する。
  長いビルドは <各自の値> を `HPANE_TIMEOUT_MS` に設定する。
- 常駐タスク(シミュレータ、シリアルモニタ)はタスク名のペインに残す。停止は `scripts/run.sh stop <task>`。
- ペインの出力を直接見たいときは `scripts/backends/hpane.sh read <ペイン名> [行数]`。片付けは `scripts/backends/hpane.sh close-all`。
- ペイン構成: 既定はプロンプトの下に `run`、その右に `sim`、その下に `monitor`。<各自で変えた場合はここに書く>
