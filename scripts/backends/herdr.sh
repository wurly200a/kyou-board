#!/usr/bin/env bash
# herdr バックエンド: タスクを herdr のペインで実行する。ペインの操作は scripts/backends/hpane.sh。
#
#   引数: <task> <task_file> <log_file> [args...]   (run.sh から呼ばれる)
#
# ペインの中では `RUN_BACKEND=direct RUN_FOREGROUND=1 scripts/run.sh <task>` を実行する。
# そのため、ログ(logs/<task>.log)、末尾の "# exit: <rc>"、.env.local の読み込み、
# 常駐タスクの PID(logs/<task>.pid)と `run.sh stop` は direct と同じになる。
#
#   通常のタスク: ペイン `run`(HPANE_RUN_PANE)で実行し、完了を待って終了コードを返す。
#                 `run` が使用中(別の run.sh が実行中)なら、空いている `run-2`、`run-3` …を使う(上限 HPANE_RUN_MAX)。
#                 使用中かどうかはペインごとのロックファイル(flock)で判断する。すべて使用中なら `run` が空くまで待つ
#   常駐タスク:   タスク名のペイン(sim, monitor など)で起動し、すぐに戻る
#
# 環境変数:
#   HPANE_RUN_PANE   通常のタスクを流すペインのラベル(既定 run)
#   HPANE_RUN_MAX    通常のタスクに使うペインの数の上限(既定 4: run, run-2, run-3, run-4)
#   HPANE_TIMEOUT_MS 通常のタスクの完了待ちの上限(既定 30 分)
#   RUN_PASS_ENV     ペインへ引き継ぐ環境変数の名前(空白区切り)。ペインは新しいシェルなので、
#                    呼び出し側で一時的に設定した変数は、ここに書いたものだけが渡る。
#                    .env.local に書いた変数はペインの run.sh が読み直すので不要。
#   HERDR_LAUNCHER   自前のランチャーに委譲する場合(引数: <task> <ペインで実行するコマンド文字列>)
set -uo pipefail

TASK="$1"; TASK_FILE="$2"; LOG="$3"; shift 3
HPANE="$REPO_ROOT/scripts/backends/hpane.sh"
: "${RUN_PASS_ENV:=BUILDER_IMAGE BUILDER_DOCKER_OPTS CAPTURE_DIR}"

# ペインで実行するコマンド(シェルに打ち込まれる文字列なので、すべて %q で引用する)
inner="cd $(printf '%q' "$REPO_ROOT") && env"
for v in $RUN_PASS_ENV; do
  [[ -n "${!v+x}" ]] && inner+=" $(printf '%q' "$v=${!v}")"
done
inner+=" RUN_BACKEND=direct RUN_FOREGROUND=1 scripts/run.sh $(printf '%q' "$TASK")"
for a in "$@"; do inner+=" $(printf '%q' "$a")"; done

if [[ -n "${HERDR_LAUNCHER:-}" ]]; then
  exec "$HERDR_LAUNCHER" "$TASK" "$inner"
fi

if [[ "${HERDR_ENV:-}" != "1" ]]; then
  echo "herdr backend: not inside herdr (HERDR_ENV != 1)." >&2
  echo "fallback: RUN_BACKEND=direct scripts/run.sh $TASK" >&2
  exit 3
fi

if [[ "${RUN_IS_DAEMON:-0}" == "1" ]]; then
  "$HPANE" send "$TASK" "$inner" >/dev/null
  echo "started: $TASK in herdr pane '$TASK', log: logs/$TASK.log (stop: scripts/run.sh stop $TASK)"
  exit 0
fi

# 空いているペインを選ぶ。ロックはこのスクリプトが終わるまで持つ(fd を開いたまま)。
# ロックはワークスペースごと(同じワークスペースの別の worktree・別のエージェントとも共有する)
base="${HPANE_RUN_PANE:-run}"
lockdir="${XDG_RUNTIME_DIR:-/tmp}/hpane-$(id -u)-${HERDR_WORKSPACE_ID:-1}"
mkdir -p "$lockdir"
pane=""
for ((i = 1; i <= ${HPANE_RUN_MAX:-4}; i++)); do
  label="$base"; (( i > 1 )) && label="$base-$i"
  exec {lockfd}>"$lockdir/$label.lock"
  if flock -n "$lockfd"; then pane="$label"; break; fi
  exec {lockfd}>&-
done
if [[ -z "$pane" ]]; then
  echo "all run panes are busy; waiting for '$base'"
  exec {lockfd}>"$lockdir/$base.lock"
  flock "$lockfd"
  pane="$base"
fi

echo "running: $TASK in herdr pane '$pane', log: logs/$TASK.log"
"$HPANE" run "$pane" "$inner" "${HPANE_TIMEOUT_MS:-1800000}"
rc=$?
if [[ $rc -eq 124 ]]; then
  # 時間切れ: ペインのタスクを止めてからロックを放す(放したあとに次のコマンドが打ち込まれても混ざらないように)
  "$HPANE" interrupt "$pane" || true
fi
# 結果を呼び出し側(エージェント)にも見せる
[[ -f "$LOG" ]] && tail -n 40 "$LOG"
exit "$rc"
