#!/usr/bin/env bash
# 実行の唯一の窓口。規約は docs/workflow.md の「5. 実行の窓口」。
#
#   scripts/run.sh list            タスク一覧
#   scripts/run.sh <task> [args]   実行(ログは logs/<task>.log)
#   scripts/run.sh stop <task>     常駐タスクの停止(logs/<task>.pid。direct / herdr 共通)
#
# タスクには REPO_ROOT, RUN_TASK, RUN_LOG, CAPTURE_DIR(既定 captures/<task>)を渡す。
# RUN_BACKEND=auto(既定: herdr の中なら herdr、それ以外は direct)| direct | herdr
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TASK_DIR="$ROOT/scripts/tasks"
LOG_DIR="$ROOT/logs"
mkdir -p "$LOG_DIR"

# 個人設定(git 管理外)。コマンドラインで渡した環境変数(例: RUN_BACKEND=direct scripts/run.sh ...)を優先する
if [[ -f "$ROOT/.env.local" ]]; then
  _env_saved="$(export -p)"
  set -a; # shellcheck disable=SC1091
  source "$ROOT/.env.local"; set +a
  eval "$_env_saved"; unset _env_saved
fi
BACKEND="${RUN_BACKEND:-auto}"
if [[ "$BACKEND" == "auto" ]]; then
  if [[ "${HERDR_ENV:-}" == "1" ]] && command -v herdr >/dev/null 2>&1; then BACKEND=herdr; else BACKEND=direct; fi
fi
export REPO_ROOT="$ROOT"

usage() { sed -n '2,9p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; }

list_tasks() {
  local f name desc
  for f in "$TASK_DIR"/*.sh; do
    [[ -e "$f" ]] || continue
    name="$(basename "$f" .sh)"
    desc="$(sed -n 's/^# desc: //p' "$f" | head -1)"
    if [[ "$name" == *.daemon ]]; then
      printf '  %-16s %s (常駐)\n' "${name%.daemon}" "$desc"
    else
      printf '  %-16s %s\n' "$name" "$desc"
    fi
  done
}

find_task() {
  local t="$1"
  if   [[ -f "$TASK_DIR/$t.sh" ]];        then echo "$TASK_DIR/$t.sh"
  elif [[ -f "$TASK_DIR/$t.daemon.sh" ]]; then echo "$TASK_DIR/$t.daemon.sh"
  else return 1; fi
}

stop_task() {
  local pidf="$LOG_DIR/$1.pid"
  if [[ -f "$pidf" ]]; then
    kill "$(cat "$pidf")" 2>/dev/null && echo "stopped: $1"
    rm -f "$pidf"
  else
    echo "not running (no $pidf)"; return 1
  fi
}

cmd="${1:-}"
case "$cmd" in
  ""|-h|--help) usage; echo; echo "tasks:"; list_tasks; exit 0 ;;
  list)         list_tasks; exit 0 ;;
  stop)         shift; stop_task "${1:?task name}"; exit $? ;;
esac

shift
TASK_FILE="$(find_task "$cmd")" || {
  echo "unknown task: $cmd" >&2
  echo "define it as scripts/tasks/$cmd.sh (see docs/workflow.md)" >&2
  exit 2
}
LOG="$LOG_DIR/$cmd.log"
IS_DAEMON=0; [[ "$TASK_FILE" == *.daemon.sh ]] && IS_DAEMON=1
# 証拠の置き場(git 管理外)。作るのはタスク側(mkdir -p "$CAPTURE_DIR")
CAPTURE_DIR="${CAPTURE_DIR:-$ROOT/captures/$cmd}"
[[ "$CAPTURE_DIR" = /* ]] || CAPTURE_DIR="$ROOT/$CAPTURE_DIR"
export RUN_TASK="$cmd" RUN_LOG="$LOG" RUN_IS_DAEMON="$IS_DAEMON" CAPTURE_DIR

case "$BACKEND" in
  direct)
    {
      echo "# task: $cmd  backend: direct  start: $(date '+%Y-%m-%d %H:%M:%S')"
    } > "$LOG"
    if [[ $IS_DAEMON -eq 1 && "${RUN_FOREGROUND:-0}" == "1" ]]; then
      # 前面で動かす(herdr のペインの中など)。出力は画面とログの両方。PID は stop 用
      bash "$TASK_FILE" "$@" > >(tee -a "$LOG") 2>&1 &
      pid=$!; echo "$pid" > "$LOG_DIR/$cmd.pid"
      echo "started: $cmd (pid $pid, foreground), log: logs/$cmd.log"
      wait "$pid"; rc=$?
      rm -f "$LOG_DIR/$cmd.pid"
      echo "# exit: $rc  end: $(date '+%Y-%m-%d %H:%M:%S')" >> "$LOG"
      exit "$rc"
    fi
    if [[ $IS_DAEMON -eq 1 ]]; then
      nohup bash "$TASK_FILE" "$@" >> "$LOG" 2>&1 &
      echo $! > "$LOG_DIR/$cmd.pid"
      echo "started: $cmd (pid $(cat "$LOG_DIR/$cmd.pid")), log: logs/$cmd.log"
      exit 0
    fi
    bash "$TASK_FILE" "$@" 2>&1 | tee -a "$LOG"
    rc=${PIPESTATUS[0]}
    echo "# exit: $rc  end: $(date '+%Y-%m-%d %H:%M:%S')" >> "$LOG"
    exit "$rc"
    ;;
  herdr)
    exec bash "$ROOT/scripts/backends/herdr.sh" "$cmd" "$TASK_FILE" "$LOG" "$@"
    ;;
  *)
    echo "unknown RUN_BACKEND: $BACKEND (auto | direct | herdr)" >&2; exit 2 ;;
esac
