#!/usr/bin/env bash
# herdr バックエンド: タスクを herdr のペインで実行し、ログを logs/<task>.log に残す。
#
#   引数: <task> <task_file> <log_file> [args...]
#
# 約束(どのバックエンドでも同じ):
#   - ログは $LOG に書かれること(エージェントはこれを読む)
#   - 終了時にログ末尾へ "# exit: <rc>" を書くこと(完了判定に使う)
#
# TODO(各自): 下の launch_in_pane を自分の herdr 運用に合わせて実装する。
#   kybotos の scripts/hpane.sh 相当をここに移植するか、
#   HERDR_LAUNCHER に既存スクリプトのパスを設定して委譲する。
set -uo pipefail

TASK="$1"; TASK_FILE="$2"; LOG="$3"; shift 3

# ペイン内で実行されるコマンド本体(ログ出力と終了コード記録を含む)
# ペインには環境変数が引き継がれないことがあるので、タスクが使う変数は明示して渡す
INNER="export REPO_ROOT='$REPO_ROOT' RUN_TASK='$RUN_TASK' RUN_LOG='$RUN_LOG' CAPTURE_DIR='$CAPTURE_DIR'; { echo '# task: $TASK  backend: herdr  start: '\$(date '+%F %T'); \
bash '$TASK_FILE' $*; rc=\$?; echo \"# exit: \$rc  end: \$(date '+%F %T')\"; } 2>&1 | tee '$LOG'"

if [[ -n "${HERDR_LAUNCHER:-}" ]]; then
  # 例: HERDR_LAUNCHER=~/bin/hpane.sh  → hpane.sh <pane名> <コマンド文字列>
  exec "$HERDR_LAUNCHER" "$TASK" "$INNER"
fi

echo "herdr backend is not configured." >&2
echo "  - set HERDR_LAUNCHER to your pane launcher script, or" >&2
echo "  - implement launch in scripts/backends/herdr.sh" >&2
echo "fallback: RUN_BACKEND=direct scripts/run.sh $TASK" >&2
exit 3
