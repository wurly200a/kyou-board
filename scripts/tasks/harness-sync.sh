#!/usr/bin/env bash
# desc: harness ブランチにまだ移していないハーネスの変更を一覧にする(このプロジェクト固有。docs/harness-publishing.md。読むだけ)
# 1. roadmap の「フェーズ外作業」の表で、種類が ハーネス、公開が 未 の task
# 2. main の harness: コミットのうち、起点より後で、origin/harness の祖先でなく、harness 側に (cherry picked from commit <hash>) もないもの
# 終了コードは 0(一覧を出すだけ)。origin を読めないときだけ 1。
set -uo pipefail
cd "$REPO_ROOT"

# 起点: harness → main の最後の取り込み(#61 のマージコミット)。これより前の harness: コミットは harness に入っている
# (#29 のように取り込みを squash したものは、harness の祖先にならないので起点で除く)
base=334b852

git fetch -q origin main harness || { echo "ERROR: origin の main / harness を取得できない"; exit 1; }

# 1. task
echo "--- tasks (種類=ハーネス, 公開=未):"
n_task=0
while IFS= read -r line; do
  echo "  $line"; n_task=$((n_task+1))
done < <(awk -F'|' '
  /^## フェーズ外作業/ { intable = 1; next }
  /^## / { intable = 0 }
  intable && /^\| *task-/ {
    for (i = 2; i <= NF; i++) { gsub(/^ +| +$/, "", $i) }
    # | ID | 種類 | 目的 | 出所 | 公開 | 状態 |
    id = $2; sub(/ .*/, "", id)
    if ($3 == "ハーネス" && $6 == "未") print id " (状態: " $7 ")"
  }' docs/roadmap.md)
[[ $n_task -eq 0 ]] && echo "  (なし)"

# 2. commits
echo "--- main の harness: コミットで、harness に移していないもの(古い順):"
ported="$(git log --format=%B origin/harness | sed -nE 's/.*cherry picked from commit ([0-9a-f]{7,40}).*/\1/p')"
n_commit=0
while read -r hash subject; do
  [[ -z "$hash" ]] && continue
  hit=0
  for p in $ported; do [[ "$hash" == "$p"* ]] && { hit=1; break; }; done
  [[ $hit -eq 1 ]] && continue
  echo "  ${hash:0:7} $subject"; n_commit=$((n_commit+1))
done < <(git log --reverse --format='%H %s' "$base"..origin/main ^origin/harness | grep -E '^[0-9a-f]+ harness:')
[[ $n_commit -eq 0 ]] && echo "  (なし)"

echo "--- harness-sync: $n_task task(s), $n_commit commit(s) not ported"
