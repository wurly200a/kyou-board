#!/usr/bin/env bash
# desc: 画面スナップショット(PNG)を描き直して docs/images/screens/ に書く(REQ-111、ADR-0015。画面を変えたら実行してコミットする)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
"$REPO_ROOT/scripts/tasks/build-host.sh"
in_host_builder 'mkdir -p docs/images/screens && build/host/kyou-snapshot docs/images/screens'
git -C "$REPO_ROOT" status --short docs/images/screens
