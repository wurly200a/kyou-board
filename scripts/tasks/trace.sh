#!/usr/bin/env bash
# desc: 要求一覧とトレーサビリティの章を build/doc/ に生成し、REQ・設計書・テスト・results のずれを警告で出す(失敗にはしない)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/doc.sh"
source "$REPO_ROOT/scripts/lib/trace.sh"
cd "$REPO_ROOT"
trace_generate build/doc
