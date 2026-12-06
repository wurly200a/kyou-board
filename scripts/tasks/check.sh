#!/usr/bin/env bash
# desc: ハーネスの整合チェック(必須ファイル、REQ/ADR の属性、フェーズ・フェーズ外作業の文書の対応、CI のステップ)
# エラー: 作法が壊れている(CI 失敗)。警告: ずれ(見える化のみ)。
set -uo pipefail
cd "$REPO_ROOT"

err=0; warn=0
E() { echo "ERROR: $*"; err=$((err+1)); }
W() { echo "WARN:  $*"; warn=$((warn+1)); }

# 1. 必須ファイル
#    ハーネスのファイルはここに書く(どのプロジェクトでも同じ)。
#    プロジェクトで必須にしたいファイルは .harness/required-files に 1 行に 1 つ書く(# はコメント)。
harness_files=(
  AGENTS.md
  docs/workflow.md
  docs/README.md
  docs/brief.md
  docs/deliverables.md
  docs/roadmap.md
  docs/status.md
  docs/requirements/_template.md
  docs/prompts/_template.md
  docs/results/_template.md
  docs/prompts/_template-task.md
  docs/results/_template-task.md
  docs/adr/_template.md
  docs/procedures/start-phase.md
  docs/procedures/close-phase.md
  docs/procedures/open-pr.md
  docs/procedures/intake-requirement.md
  docs/procedures/task.md
)
project_files=()
if [[ -f .harness/required-files ]]; then
  while IFS= read -r line; do
    line="${line%%#*}"; line="$(echo "$line" | xargs)"
    [[ -n "$line" ]] && project_files+=("$line")
  done < .harness/required-files
fi
for f in "${harness_files[@]}" "${project_files[@]}"; do
  [[ -e "$f" ]] || E "missing $f"
done
# 成果物定義の未記入の印が残っていれば警告(骨組みのまま main に入れられるよう、エラーにはしない。docs/workflow.md §2「deliverables.md」)
if [[ -f docs/deliverables.md ]] && grep -qF '<!-- 未記入 -->' docs/deliverables.md; then
  W "docs/deliverables.md: unfilled sections remain (<!-- 未記入 -->)"
fi

fm() { # front matter の値を取得: fm <file> <key>
  awk -v k="$2" 'NR==1&&$0!="---"{exit} NR>1&&$0=="---"{exit}
    NR>1{ split($0,a,":"); if(a[1]==k){ sub("^[^:]*:[ ]*",""); sub("[ ]*#.*$",""); print; exit } }' "$1"
}

# 2. 要件
valid_states=" proposed accepted planned implemented verified changed superseded rejected "
declare -A seen
declare -A count
for f in docs/requirements/REQ-*.md; do
  [[ -e "$f" ]] || continue
  base="$(basename "$f" .md)"
  id="$(fm "$f" id)"; st="$(fm "$f" state)"; ph="$(fm "$f" phase)"
  [[ "$id" == "$base" ]] || E "$f: id '$id' does not match filename"
  [[ -n "${seen[$id]:-}" ]] && E "$f: duplicate id $id"; seen[$id]=1
  [[ "$valid_states" == *" $st "* ]] || E "$f: invalid state '$st'"
  count[$st]=$(( ${count[$st]:-0} + 1 ))
  case "$st" in
    planned|implemented|verified) [[ -n "$ph" ]] || W "$f: state=$st but phase is empty" ;;
  esac
  [[ "$st" == superseded && -z "$(fm "$f" superseded_by)" ]] && W "$f: superseded without superseded_by"
done

# 3. ADR
for f in docs/adr/[0-9]*.md; do
  [[ -e "$f" ]] || continue
  [[ -n "$(fm "$f" id)" ]] || E "$f: missing id"
done

# 4. 設計書の属性
for f in docs/architecture/*.md; do
  [[ -e "$f" ]] || continue
  [[ -n "$(fm "$f" state)" ]] || W "$f: missing state in front matter"
done

# 5. フェーズ文書の対応(results があるのに prompt がない = 契約なしの作業)
for r in docs/results/phase*.md; do
  [[ -e "$r" ]] || continue
  p="docs/prompts/$(basename "$r")"
  [[ -f "$p" ]] || E "$r exists but $p does not"
done
# roadmap の Phase 列: `| 01 [prompt](prompts/phase01.md) [results](results/phase01.md) | ...`
#   ファイルがあるのにリンクがない / リンク先が無い → エラー。done なのに results がない → 警告。
roadmap_row() { # roadmap_row <phase id>: その行(なければ空)
  grep -E "^\| *$1( |\|)" docs/roadmap.md 2>/dev/null | head -1
}
for p in docs/prompts/phase*.md; do
  [[ -e "$p" ]] || continue
  n="$(basename "$p" .md)"; n="${n#phase}"
  row="$(roadmap_row "$n")"
  if [[ -z "$row" ]]; then W "$p exists but roadmap has no row for $n"; continue; fi
  cell="$(echo "$row" | cut -d'|' -f2)"
  [[ "$cell" == *"(prompts/phase$n.md)"* ]] || E "roadmap row $n: missing link [prompt](prompts/phase$n.md)"
  if [[ -f "docs/results/phase$n.md" ]]; then
    [[ "$cell" == *"(results/phase$n.md)"* ]] || E "roadmap row $n: missing link [results](results/phase$n.md)"
  elif [[ "$row" =~ \|\ *done\ *\|\ *$ ]]; then
    W "roadmap says phase$n done but results/phase$n.md missing"
  fi
done
# フェーズ外作業(docs/workflow.md §1): ファイル名は task-YYYYMMDD-<slug>.md、results には prompt があること、
#   roadmap の「フェーズ外作業」の行(先頭の列が ID)に prompt・results へのリンクがあること。
task_re='^task-[0-9]{8}-[a-z0-9]+(-[a-z0-9]+)*\.md$'
for f in docs/prompts/task-*.md docs/results/task-*.md; do
  [[ -e "$f" ]] || continue
  [[ "$(basename "$f")" =~ $task_re ]] || E "$f: name must be task-YYYYMMDD-<slug>.md (slug: a-z, 0-9, -)"
done
for r in docs/results/task-*.md; do
  [[ -e "$r" ]] || continue
  p="docs/prompts/$(basename "$r")"
  [[ -f "$p" ]] || E "$r exists but $p does not"
done
for p in docs/prompts/task-*.md; do
  [[ -e "$p" ]] || continue
  n="$(basename "$p" .md)"
  row="$(roadmap_row "$n")"
  if [[ -z "$row" ]]; then E "$p exists but roadmap has no row for $n (table フェーズ外作業)"; continue; fi
  cell="$(echo "$row" | cut -d'|' -f2)"
  [[ "$cell" == *"(prompts/$n.md)"* ]] || E "roadmap row $n: missing link [prompt](prompts/$n.md)"
  if [[ -f "docs/results/$n.md" ]]; then
    [[ "$cell" == *"(results/$n.md)"* ]] || E "roadmap row $n: missing link [results](results/$n.md)"
  elif [[ "$row" =~ \|\ *done\ *\|\ *$ ]]; then
    W "roadmap says $n done but results/$n.md missing"
  fi
done
while IFS= read -r target; do
  [[ -f "docs/$target" ]] || E "docs/roadmap.md: broken phase link -> $target"
done < <(sed -E 's/`[^`]*`//g' docs/roadmap.md | grep -oE '\]\((prompts|results)/[^)]*\)' | sed -E 's/^\]\(([^)#]*).*$/\1/')

# 6. REQ-ID のリンク(roadmap / prompts / results。フェーズとフェーズ外作業)
#    [REQ-xxx](<相対パス>) の形であること、リンク先が存在すること。テンプレートは対象外。
for f in docs/roadmap.md docs/prompts/phase*.md docs/results/phase*.md docs/prompts/task-*.md docs/results/task-*.md; do
  [[ -e "$f" ]] || continue
  dir="$(dirname "$f")"
  while IFS= read -r target; do
    [[ -f "$dir/$target" ]] || E "$f: broken REQ link -> $target"
  done < <(grep -oE '\[REQ-[0-9]{3}\]\([^)]*\)' "$f" | sed -E 's/^\[REQ-[0-9]{3}\]\(([^)#]*).*$/\1/')
  while IFS= read -r hit; do
    E "$f:${hit%%:*}: REQ-ID without link (write [REQ-xxx](.../requirements/REQ-xxx.md))"
  done < <(sed -E 's/\[REQ-[0-9]{3}\]\([^)]*\)//g' "$f" | grep -nE 'REQ-[0-9]{3}')
done

# 7. CI のステップ(.github/workflows/ci.yml)と scripts/tasks/ci.sh の steps が同じ並びか
#    ci.yml の `run: scripts/run.sh <task>` の並び == ci.sh の steps=(...) / steps+=(...) の並び
if [[ -f .github/workflows/ci.yml && -f scripts/tasks/ci.sh ]]; then
  yml_steps="$(sed -nE 's/^[[:space:]]*(- )?run:[[:space:]]*scripts\/run\.sh[[:space:]]+([A-Za-z0-9_.-]+).*$/\2/p' .github/workflows/ci.yml | xargs)"
  sh_steps="$(sed -nE 's/^[[:space:]]*steps\+?=\(([^)]*)\).*$/\1/p' scripts/tasks/ci.sh | xargs)"
  if [[ "$yml_steps" != "$sh_steps" ]]; then
    E "CI steps differ: ci.yml runs '$yml_steps', scripts/tasks/ci.sh has '$sh_steps' (keep them in the same order)"
  fi
  for t in $sh_steps; do
    [[ -f "scripts/tasks/$t.sh" ]] || E "scripts/tasks/ci.sh: unknown task '$t'"
  done
fi

#    ci.yml の if: が参照する領域(needs.areas.outputs.<領域> / steps.areas.outputs.<領域>)は .github/ci-areas に定義されているか(docs/workflow.md §5「CI の領域」)
if [[ -f .github/workflows/ci.yml ]]; then
  for a in $(grep -oE '(needs|steps)\.areas\.outputs\.[A-Za-z0-9_-]+' .github/workflows/ci.yml | sed 's/.*\.//' | sort -u); do
    awk -v a="$a" '!/^[[:space:]]*#/ && $1 == a {f=1} END {exit !f}' .github/ci-areas 2>/dev/null \
      || E "ci.yml uses area '$a', which is not defined in .github/ci-areas"
  done
fi

#    checkpoint のジョブ(マージ条件)が、ほかの全ジョブを needs と判定(needs.<ジョブ>.result)に入れているか(docs/workflow.md §5)
if [[ -f .github/workflows/ci.yml ]]; then
  cp_report="$(awk '
    /^[[:space:]]*#/ { next }
    /^jobs:/ { injobs = 1; next }
    injobs && /^[^ ]/ { injobs = 0 }
    injobs && match($0, /^  [A-Za-z0-9_-]+:[[:space:]]*$/) { cur = substr($0, 3); sub(/:.*/, "", cur); jobs[cur] = 1; next }
    injobs && /^    [A-Za-z_-]+:/ { inneeds = 0 }
    injobs && cur == "checkpoint" && inneeds && match($0, /^      -[[:space:]]*[A-Za-z0-9_-]+/) { v = $0; sub(/^      -[[:space:]]*/, "", v); sub(/[[:space:]#].*$/, "", v); needs[v] = 1; next }
    injobs && cur == "checkpoint" && /^    needs:/ { line = $0; sub(/^    needs:[[:space:]]*/, "", line)
      if (line == "" || line ~ /^#/) { inneeds = 1; next }
      sub(/^\[/, "", line); sub(/\].*$/, "", line)
      n = split(line, a, /[ ,]+/); for (i = 1; i <= n; i++) if (a[i] != "") needs[a[i]] = 1 }
    injobs && cur == "checkpoint" { while (match($0, /needs\.[A-Za-z0-9_-]+\.result/)) { r = substr($0, RSTART + 6, RLENGTH - 13); res[r] = 1; $0 = substr($0, RSTART + RLENGTH) } }
    END {
      if (!("checkpoint" in jobs)) { print "ci.yml has no checkpoint job (the merge condition)"; exit }
      for (j in jobs) if (j != "checkpoint") {
        if (!(j in needs)) print "checkpoint does not need job \x27" j "\x27"
        if (!(j in res)) print "checkpoint does not check needs." j ".result"
      }
    }' .github/workflows/ci.yml)"
  while IFS= read -r line; do [[ -n "$line" ]] && E "ci.yml: $line"; done <<< "$cp_report"
fi

# 8. REQ 集計
echo "--- requirements:"
for s in proposed accepted planned implemented verified changed superseded rejected; do
  printf '  %-12s %s\n' "$s" "${count[$s]:-0}"
done
echo "--- check: $err error(s), $warn warning(s)"
[[ $err -eq 0 ]]
