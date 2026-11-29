#!/usr/bin/env bash
# desc: GitHub のリポジトリ設定が docs/workflow.md §7「リポジトリの設定」と同じかを確かめる(gh が要る。変更はしない)
# 違いは WARN: で出す(終了コードは 0。設定を読めないときだけ 1)。設定を変えるのは人。CI には入れない(手元で人が実行する)。
set -uo pipefail
cd "$REPO_ROOT"

warn=0
W() { echo "WARN:  $*"; warn=$((warn+1)); }
ok() { echo "ok:    $*"; }

command -v gh >/dev/null 2>&1 || { echo "ERROR: gh が見つからない"; exit 1; }
repo="${GH_REPO:-$(git remote get-url origin | sed -E 's#(git@github.com:|https://github.com/)##; s#\.git$##')}"
echo "repo: $repo"

# 1. マージ方式とブランチの自動削除
want=(
  "allow_squash_merge true"
  "allow_merge_commit true"
  "allow_rebase_merge false"
  "delete_branch_on_merge true"
)
settings="$(gh api "repos/$repo" --jq '"allow_squash_merge \(.allow_squash_merge)\nallow_merge_commit \(.allow_merge_commit)\nallow_rebase_merge \(.allow_rebase_merge)\ndelete_branch_on_merge \(.delete_branch_on_merge)"')" \
  || { echo "ERROR: repos/$repo を読めない"; exit 1; }
for w in "${want[@]}"; do
  key="${w% *}"; val="${w#* }"
  got="$(awk -v k="$key" '$1 == k {print $2}' <<< "$settings")"
  if [[ "$got" == "$val" ]]; then ok "$key=$got"; else W "$key=$got (want $val)"; fi
done

# 2. main(harness ブランチがあれば harness も)の保護: PR 必須、必須チェックは checkpoint
#    branch protection か ruleset のどちらかで満たしていればよい
branches=(main)
gh api "repos/$repo/branches/harness" --silent >/dev/null 2>&1 && branches+=(harness)
for b in "${branches[@]}"; do
  prot="$(gh api "repos/$repo/branches/$b/protection" --jq '"pr \(.required_pull_request_reviews != null)\nchecks \(.required_status_checks.contexts // [] | join(","))"' 2>/dev/null || true)"
  rules="$(gh api "repos/$repo/rules/branches/$b" --jq '"pr \(any(.[]; .type == "pull_request"))\nchecks \([.[] | select(.type == "required_status_checks") | .parameters.required_status_checks[].context] | join(","))"' 2>/dev/null || true)"
  pr=false; checks=""
  for src in "$prot" "$rules"; do
    [[ "$(awk '$1 == "pr" {print $2}' <<< "$src")" == true ]] && pr=true
    checks+=",$(awk '$1 == "checks" {print $2}' <<< "$src")"
  done
  if [[ $pr == true ]]; then ok "$b: PR required"; else W "$b: PR is not required (branch protection / ruleset)"; fi
  if [[ ",$checks," == *",checkpoint,"* ]]; then ok "$b: required check checkpoint"; else W "$b: required check 'checkpoint' is not set"; fi
done

echo "--- repo-settings: $warn warning(s)"
