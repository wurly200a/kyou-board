#!/usr/bin/env bash
# desc: CI と同じ一連のチェックを手元で順に実行する
# GitHub Actions(.github/workflows/ci.yml)は、下の steps と同じ並びで `scripts/run.sh <task>` を 1 ステップずつ実行する。
# ステップを足すときは、ここと ci.yml の両方に足す(並びが違うと `scripts/run.sh check` がエラーにする)。
set -euo pipefail
RUN="$REPO_ROOT/scripts/run.sh"

# 1 行に 1 つ(並行する PR が同じ行を変えないため。docs/workflow.md §7「並行する PR の衝突を減らす」)
steps=()
steps+=(check)
steps+=(secret-scan)
steps+=(test)
steps+=(snapshot-check)
steps+=(build)
steps+=(notices)
steps+=(sim-test)
steps+=(trace)
steps+=(doc)
steps+=(site)
steps+=(erc)
steps+=(schematic-check)
steps+=(enclosure-check)
steps+=(enclosure)

for s in "${steps[@]}"; do
  echo "=== ci: $s"
  RUN_BACKEND=direct "$RUN" "$s"
done
echo "=== ci: all passed"
