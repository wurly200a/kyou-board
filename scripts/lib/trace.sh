#!/usr/bin/env bash
# 要求一覧とトレーサビリティの章を生成する(phase02 Step 2、docs/workflow.md §3・§4)。
#
#   source "$REPO_ROOT/scripts/lib/doc.sh"; source "$REPO_ROOT/scripts/lib/trace.sh"
#   trace_generate build/doc     # build/doc/01-requirements.md と 10-traceability.md を書き、ずれを WARN: で出す
#
# 材料: REQ の front matter(id・title・state・phase)、設計書の reqs:、テスト名の REQ ID(ReqNNN_…)、results の REQ リンク。
# ずれは警告だけ(終了コードは 0)。

TRACE_TEST_DIRS=(src/host src/firmware)   # テスト名を探す場所(git 管理下のソース)

trace_generate() {
  local out="$1"; mkdir -p "$out"
  local req_md="$out/01-requirements.md" trace_md="$out/10-traceability.md"
  local -a ids=() warns=()
  local -A title state phase chapters tests results exists
  local f id ch name r t

  # REQ
  for f in docs/requirements/REQ-*.md; do
    [[ -e "$f" ]] || continue
    id="$(doc_fm "$f" id)"; ids+=("$id"); exists[$id]=1
    title[$id]="$(doc_fm "$f" title)"; state[$id]="$(doc_fm "$f" state)"; phase[$id]="$(doc_fm "$f" phase)"
  done

  # 設計書の章(reqs: の REQ → 章の見出し)
  for f in docs/architecture/*.md; do
    [[ -e "$f" ]] || continue
    # 見出しの番号は外す(表のセルが「9. …」で始まると、Typst が番号付きリストとして読むため)
    name="$(grep -m1 '^# ' "$f" | sed -E 's/^# +//; s/^[0-9]+\. *//')"; [[ -n "$name" ]] || name="$(basename "$f")"
    for r in $(doc_fm "$f" reqs | tr -d '[],'); do
      if [[ -n "${exists[$r]:-}" ]]; then chapters[$r]+="${chapters[$r]:+、}$name"
      else warns+=("$f: reqs に存在しない $r"); fi
    done
  done

  # テスト(ReqNNN_xxx → REQ-NNN)
  while IFS= read -r t; do
    [[ -n "$t" ]] || continue
    r="REQ-${t:3:3}"
    if [[ -n "${exists[$r]:-}" ]]; then [[ ",${tests[$r]:-}," == *",\`$t\`,"* ]] || tests[$r]+="${tests[$r]:+, }\`$t\`"
    else warns+=("テスト $t: 存在しない $r"); fi
  done < <(git grep -ohE '\bReq[0-9]{3}_[A-Za-z0-9]+' -- "${TRACE_TEST_DIRS[@]}" 2>/dev/null | sort -u)

  # results(REQ へのリンクがあるフェーズ)
  for f in docs/results/phase*.md; do
    [[ -e "$f" ]] || continue
    name="$(basename "$f" .md)"
    for r in $(grep -ohE 'requirements/REQ-[0-9]+\.md' "$f" | sed 's|requirements/||; s|\.md||' | sort -u); do
      [[ -n "${exists[$r]:-}" ]] && results[$r]+="${results[$r]:+, }$name"
    done
  done

  # ずれ
  for id in "${ids[@]}"; do
    case "${state[$id]}" in
      implemented|verified)
        [[ -z "${tests[$id]:-}${results[$id]:-}" ]] && warns+=("$id: ${state[$id]} なのにテストも results もない") ;;
    esac
    case "${state[$id]}" in
      planned|implemented|verified)
        [[ -z "${chapters[$id]:-}" ]] && warns+=("$id: ${state[$id]} なのに設計書の章(reqs:)がない") ;;
    esac
  done

  # 2. 要求一覧
  {
    grep -m1 '^# ' docs/architecture/01-requirements.md
    echo
    echo "\`docs/requirements/REQ-*.md\` から自動生成(\`scripts/run.sh trace\`)。手で編集しない。"
    echo
    echo "| REQ | タイトル | 状態 | フェーズ |"
    echo "|--------|------------------------------------------|--------|-----|"
    for id in "${ids[@]}"; do echo "| $id | ${title[$id]} | ${state[$id]} | ${phase[$id]:--} |"; done
  } > "$req_md"

  # 11. トレーサビリティ
  {
    grep -m1 '^# ' docs/architecture/10-traceability.md
    echo
    echo "REQ × 状態 × フェーズ × 設計書の章 × テスト × results。自動生成(\`scripts/run.sh trace\`)。手で編集しない。"
    echo
    echo "| REQ | 状態 | フェーズ | 設計書の章 | テスト | results |"
    # 区切りの - の数が列幅の比になる(pandoc の pipe table)
    echo "|--------|--------|-------|-------------------|-------------------------|-------------|"
    for id in "${ids[@]}"; do
      echo "| $id | ${state[$id]} | ${phase[$id]:--} | ${chapters[$id]:--} | ${tests[$id]:--} | ${results[$id]:--} |"
    done
    echo
    echo "## ずれ(${#warns[@]} 件)"
    echo
    if ((${#warns[@]})); then for w in "${warns[@]}"; do echo "- $w"; done; else echo "なし"; fi
  } > "$trace_md"

  echo "generated: $req_md, $trace_md"
  for w in "${warns[@]}"; do echo "WARN:  $w"; done
  echo "--- trace: ${#ids[@]} REQ, ${#warns[@]} warning(s)"
}
