#!/usr/bin/env bash
# hpane.sh — herdr の名前付きペインのヘルパー(kybotos の scripts/hpane.sh を移植・汎用化)
#
# ペインは、このスクリプトを呼んだペイン(エージェントや人のプロンプトがあるペイン)と同じタブに分割で作り、
# ペインのラベル(`herdr pane rename`)で探す。「なければ作る / あればそのまま使う」「番兵の文字列で完了を待つ」。
#
# 使い方:
#   scripts/backends/hpane.sh ensure    <name>                       ペインを解決(なければ作成)し pane_id を表示
#   scripts/backends/hpane.sh ensure-all                             レイアウトの全ラベルを作る
#   scripts/backends/hpane.sh run       <name> "<cmd>" [timeout_ms]   実行して完了を待ち、終了コードを返す
#   scripts/backends/hpane.sh send      <name> "<cmd>"                実行するだけ(待たない。常駐タスク用)
#   scripts/backends/hpane.sh waitfor   <name> "<match>" [timeout_ms] 指定の文字列が出るまで待つ
#   scripts/backends/hpane.sh interrupt <name>                       Ctrl-C を送る
#   scripts/backends/hpane.sh read      <name> [lines]               ペインの最近の出力を表示
#   scripts/backends/hpane.sh close     <name>                       ペインを閉じる(無ければ何もしない)
#   scripts/backends/hpane.sh close-all                              レイアウトの全ラベルを閉じる(プロンプトのペインは残す)
#
# 前提: herdr の中で実行されていること(HERDR_ENV=1)。
# 注意: herdr の pane ID は永続ではない(閉じると詰められる)。ID は保存せず、毎回ラベルから解決し直す。
#
# レイアウト(既定。プロジェクトに合わせて ANCHOR_OF / DIRECTION_OF / ALL_LABELS を変える):
#   プロンプト(呼び出し元のペイン。全幅、既定で高さ 35%)
#   ------------------------------------------
#   run   | sim
#         | monitor
#   run = 通常のタスク(ビルド・テスト)を順に流すペイン。プロンプトのペインから down で作る「ルート」。
#   sim / monitor = 常駐タスク。sim は run から right、monitor は sim から down。
#   表にないラベルは run から right に作る。
#   `<ラベル>-<N>`(run-2, run-3 …。herdr.sh が run の使用中に使う)は、<ラベル>-<N-1>(N=2 なら <ラベル>)の down に作る。
#   ensure_pane は未作成のアンカーを先に作るので、どのラベルから呼んでも同じ配置になる。

set -euo pipefail

# ラベルを探すワークスペース。既定は herdr が入れる自分のワークスペースの ID(`wF` など)。
# タブでは絞らない(ペインを別のタブへ動かしても見つかるように)。
WORKSPACE="${HPANE_WORKSPACE:-${HERDR_WORKSPACE_ID:-1}}"
DEFAULT_TIMEOUT_MS="${HPANE_TIMEOUT_MS:-1800000}"   # 既定 30 分
PROMPT_ROW_RATIO="${HPANE_PROMPT_ROW_RATIO:-0.35}"  # ルート作成時、プロンプト側が確保する高さの比率
PANE_CWD="${HPANE_CWD:-${REPO_ROOT:-$PWD}}"

# ラベル → (アンカーのラベル, 分割の方向)。アンカーが空 = プロンプトのペインから作るルート。
declare -A ANCHOR_OF=(
    [run]=""
    [sim]="run"
    [monitor]="sim"
)
declare -A DIRECTION_OF=(
    [sim]="right"
    [monitor]="down"
)
DEFAULT_ANCHOR="run"
DEFAULT_DIRECTION="right"

# ensure-all / close-all で回すラベル(表示上の順)
ALL_LABELS=(run sim monitor)

usage() { grep '^#   scripts' "$0" | sed 's/^#   //'; exit 2; }

[ $# -ge 1 ] || usage
CMD="$1"; shift

if [ "${HERDR_ENV:-}" != "1" ]; then
    echo "hpane: not running inside herdr (HERDR_ENV != 1)" >&2
    exit 3
fi

# --- JSON パーサ ---------------------------------------------------------------
# `herdr pane list` の各要素は pane_id と label(pane rename で付けたラベル。未設定なら null)を持つ。
# `herdr pane split` / `herdr pane current` の応答は result.pane.pane_id。
# 注意: パイプ入力を読むので `python3 -c` で渡す(ヒアドキュメントだと stdin がスクリプト本体に使われる)。

_py_pane_id_for_label() {
python3 -c '
import sys, json
label = sys.argv[1]
data = json.load(sys.stdin)
panes = data.get("result", {}).get("panes", [])
matches = [p["pane_id"] for p in panes if p.get("label") == label and "pane_id" in p]
if not matches:
    sys.exit(1)
print(matches[0])
' "$1"
}

# 引数のラベルに `-<N>` が付いたラベル(run-2 など)を、番号の大きい順に表示する
_py_numbered_labels() {
python3 -c '
import sys, json, re
bases = set(sys.argv[1:])
data = json.load(sys.stdin)
found = []
for p in data.get("result", {}).get("panes", []):
    m = re.fullmatch(r"(.+)-([0-9]+)", p.get("label") or "")
    if m and m.group(1) in bases:
        found.append((int(m.group(2)), p["label"]))
for _, label in sorted(found, reverse=True):
    print(label)
' "$@"
}

_py_pane_id() {
python3 -c '
import sys, json
print(json.load(sys.stdin)["result"]["pane"]["pane_id"])
'
}

# --- ペインの解決・作成 ----------------------------------------------------------

resolve_pane_by_label() {
    herdr pane list --workspace "$WORKSPACE" 2>/dev/null | _py_pane_id_for_label "$1"
}

ensure_pane() {
    local label="$1" pane anchor_label direction anchor_pane split_out
    if pane=$(resolve_pane_by_label "$label"); then
        echo "$pane"; return 0
    fi

    if [[ -v "ANCHOR_OF[$label]" ]]; then
        anchor_label="${ANCHOR_OF[$label]}"
        direction="${DIRECTION_OF[$label]:-}"
    elif [[ "$label" =~ ^(.+)-([0-9]+)$ ]] && (( BASH_REMATCH[2] >= 2 )); then
        # 同じ役割の追加のペイン: 1 つ前の番号の下に積む
        local base="${BASH_REMATCH[1]}" n="${BASH_REMATCH[2]}"
        if (( n == 2 )); then anchor_label="$base"; else anchor_label="$base-$((n - 1))"; fi
        direction="down"
    else
        anchor_label="$DEFAULT_ANCHOR"
        direction="$DEFAULT_DIRECTION"
    fi

    if [ -z "$anchor_label" ]; then
        # ルート: 呼び出し元(プロンプト)のペインの下に作る
        local prompt_pane
        prompt_pane=$(herdr pane current --current 2>/dev/null | _py_pane_id)
        [ -n "$prompt_pane" ] || { echo "hpane: failed to resolve the current (prompt) pane" >&2; exit 1; }
        split_out=$(herdr pane split "$prompt_pane" --direction down --ratio "$PROMPT_ROW_RATIO" --cwd "$PANE_CWD" --no-focus)
    else
        anchor_pane=$(ensure_pane "$anchor_label")
        split_out=$(herdr pane split "$anchor_pane" --direction "$direction" --cwd "$PANE_CWD" --no-focus)
    fi
    pane=$(echo "$split_out" | _py_pane_id)

    [ -n "$pane" ] || { echo "hpane: failed to create pane '$label'" >&2; exit 1; }
    herdr pane rename "$pane" "$label" >/dev/null
    echo "$pane"
}

close_pane() {
    local label="$1" pane
    if pane=$(resolve_pane_by_label "$label"); then
        herdr pane close "$pane" >/dev/null
        echo "hpane: closed '$label' ($pane)"
    else
        echo "hpane: '$label' not open, skip" >&2
    fi
}

case "$CMD" in
  ensure-all)
    for label in "${ALL_LABELS[@]}"; do ensure_pane "$label"; done
    exit 0 ;;
  close-all)
    # 追加のペイン(run-2 など)を先に閉じ、レイアウトの全ラベルを閉じる
    for label in $(herdr pane list --workspace "$WORKSPACE" 2>/dev/null | _py_numbered_labels "${ALL_LABELS[@]}"); do
        close_pane "$label"
    done
    for label in "${ALL_LABELS[@]}"; do close_pane "$label"; done
    exit 0 ;;
esac

[ $# -ge 1 ] || usage
NAME="$1"; shift

case "$CMD" in
  ensure) ensure_pane "$NAME" ;;
  close)  close_pane "$NAME" ;;

  run)
    [ $# -ge 1 ] || usage
    USER_CMD="$1"; TIMEOUT_MS="${2:-$DEFAULT_TIMEOUT_MS}"
    PANE=$(ensure_pane "$NAME")
    TOKEN="HPANE_$(date +%s)_$$"        # 毎回一意 → 過去の出力への誤マッチを防ぐ
    # 送る文字列は '' で分断し、コマンドのエコー行に完全な形が現れないようにする
    herdr pane run "$PANE" "$USER_CMD; echo ${TOKEN}''_EXIT=\$?"
    if ! herdr pane wait-output "$PANE" --match "${TOKEN}_EXIT=" --timeout "$TIMEOUT_MS" >/dev/null; then
        echo "hpane: TIMEOUT (${TIMEOUT_MS}ms) waiting for '$NAME'. Last output:" >&2
        herdr pane read "$PANE" --source recent-unwrapped --lines 40 >&2
        exit 124
    fi
    OUT=$(herdr pane read "$PANE" --source recent-unwrapped --lines 200)
    CODE=$(printf '%s\n' "$OUT" | grep -o "${TOKEN}_EXIT=[0-9]*" | tail -1 | cut -d= -f2)
    if [ -z "${CODE:-}" ]; then
        echo "hpane: sentinel matched but exit code not found in scrollback" >&2
        exit 1
    fi
    exit "$CODE"
    ;;

  send)
    [ $# -ge 1 ] || usage
    PANE=$(ensure_pane "$NAME")
    herdr pane run "$PANE" "$1"
    ;;

  waitfor)
    [ $# -ge 1 ] || usage
    MATCH="$1"; TIMEOUT_MS="${2:-60000}"
    PANE=$(ensure_pane "$NAME")
    herdr pane wait-output "$PANE" --match "$MATCH" --timeout "$TIMEOUT_MS"
    ;;

  interrupt)
    if PANE=$(resolve_pane_by_label "$NAME"); then
        herdr pane send-keys "$PANE" C-c >/dev/null
    else
        echo "hpane: '$NAME' not open, skip" >&2
    fi
    ;;

  read)
    LINES="${1:-50}"
    PANE=$(ensure_pane "$NAME")
    herdr pane read "$PANE" --source recent-unwrapped --lines "$LINES"
    ;;

  *) usage ;;
esac
