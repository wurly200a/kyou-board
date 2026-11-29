#!/usr/bin/env bash
# desc: ホストの単体テスト(GoogleTest)をビルドして実行する
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
"$REPO_ROOT/scripts/tasks/build-host.sh"
in_host_builder 'ctest --test-dir build/host --output-on-failure'
