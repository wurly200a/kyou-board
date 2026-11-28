#!/usr/bin/env bash
# desc: CI と同じ一連のチェック(GitHub Actions はこれを呼ぶだけ)
# フェーズが進んだら、build / test / sim-test / doc などをここに追加する。
set -euo pipefail
RUN="$REPO_ROOT/scripts/run.sh"

steps=(check test build sim-test)
# 今後の例: steps+=(doc)

for s in "${steps[@]}"; do
  echo "=== ci: $s"
  RUN_BACKEND=direct "$RUN" "$s"
done
echo "=== ci: all passed"
