# 個人用の追加指示(herdr を使う人向け)の例

> このファイルはリポジトリの外(例: `~/.config/agent-instructions/herdr/AGENTS.md`)にコピーして使う。
> Copilot CLI なら `COPILOT_CUSTOM_INSTRUCTIONS_DIRS` にそのディレクトリを追加すると読み込まれる。
> リポジトリの作法(run.sh 経由・logs を読む)は変わらない。実行先が herdr のペインになるだけ。

- この環境では `RUN_BACKEND=herdr` が設定されている。`scripts/run.sh <task>` はペインで実行される。
- 実行後は `logs/<task>.log` の末尾に `# exit: <rc>` が出るまで待ってから結果を判断する。
  ポーリング間隔は数秒、ビルドのタイムアウトは <各自の値> とする。
- 常駐タスク(シミュレータ、シリアルモニタ)はペインに残す。停止は人に依頼するか、ペインを指定して停止する。
- ペイン構成: <各自の構成を書く(例: 0 = エージェント, 1 = build, 2 = sim, 3 = monitor)>
