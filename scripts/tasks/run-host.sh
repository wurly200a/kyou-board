#!/usr/bin/env bash
# desc: ホスト用の実行ファイルをビルドして実行する
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
"$REPO_ROOT/scripts/tasks/build-host.sh"
in_builder 'build/host/kyou-host'
