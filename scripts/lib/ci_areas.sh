#!/usr/bin/env bash
# CI の領域(.github/ci-areas)ごとに、変更があったかを <領域>=true|false の行で出す(GitHub Actions の $GITHUB_OUTPUT 用)。
#
#   scripts/lib/ci_areas.sh <イベント名> >> "$GITHUB_OUTPUT"
#
# イベントが pull_request のときだけ、PR の変更(マージコミット HEAD とその第 1 親 = base の差)で判定する
# (checkout の fetch-depth は 2 以上)。それ以外(push・workflow_call・workflow_dispatch)はすべて true。
# 判定の内訳は標準エラーに出す。docs/workflow.md §5「CI の領域」
set -euo pipefail
event="${1:-}"
conf="${CI_AREAS_CONF:-.github/ci-areas}"

areas="$(awk '!/^[[:space:]]*#/ && NF && $1 != "all" {print $1}' "$conf" | sort -u)"
paths_of() { awk -v a="$1" '!/^[[:space:]]*#/ && $1 == a { for (i = 2; i <= NF; i++) print $i }' "$conf"; }

if [[ "$event" != pull_request ]]; then
  echo "ci-areas: event '$event' -> run all" >&2
  for a in $areas; do echo "$a=true"; done
  exit 0
fi

changed="$(git diff --name-only HEAD^1 HEAD)"
hit() { # hit <領域>: その領域のパスに当たる変更があれば 0
  local p f
  for p in $(paths_of "$1"); do
    while IFS= read -r f; do
      [[ -n "$f" ]] || continue
      if [[ "$p" == */ ]]; then [[ "$f" == "$p"* ]] && return 0; else [[ "$f" == "$p" ]] && return 0; fi
    done <<< "$changed"
  done
  return 1
}

all=false; hit all && all=true
echo "ci-areas: $(wc -l <<< "$changed" | tr -d ' ') changed file(s); all=$all" >&2
for a in $areas; do
  v=false; { [[ $all == true ]] || hit "$a"; } && v=true
  echo "ci-areas: $a=$v" >&2
  echo "$a=$v"
done
