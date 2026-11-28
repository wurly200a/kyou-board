#!/usr/bin/env bash
# desc: CI と同じ一連のチェックを手元で順に実行する
# GitHub Actions(.github/workflows/ci.yml)は、下の steps と同じ並びで `scripts/run.sh <task>` を 1 ステップずつ実行する。
# ステップを足すときは、ここと ci.yml の両方に足す(並びが違うと `scripts/run.sh check` がエラーにする)。
set -euo pipefail
RUN="$REPO_ROOT/scripts/run.sh"

steps=(check test build sim-test)
# 今後の例: steps=(check test build sim-test doc)

for s in "${steps[@]}"; do
  echo "=== ci: $s"
  RUN_BACKEND=direct "$RUN" "$s"
done
echo "=== ci: all passed"
