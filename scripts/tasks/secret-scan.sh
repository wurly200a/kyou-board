#!/usr/bin/env bash
# desc: 秘密情報(Wi-Fi の認証情報)がリポジトリに入っていないかを確かめる(REQ-110、ADR-0024)。値は表示しない
#   1. .env.local が git に無視されている(コミットされない)
#   2. .env.local の KYOU_WIFI_SSID / KYOU_WIFI_PASSWORD の値そのものが、追跡中のファイルと git の履歴にない
#   3. CI(GITHUB_ACTIONS)では KYOU_WIFI_* を持たない(CI のファームウェアの成果物に入らない。build も同じことを確かめる)
set -uo pipefail
cd "$REPO_ROOT"
errors=0
err() { echo "ERROR: $*"; errors=$((errors + 1)); }

if git check-ignore -q .env.local; then
  echo "ok: .env.local is ignored by git"
else
  err ".env.local is not ignored by git (.gitignore)"
fi
if git ls-files --error-unmatch .env.local >/dev/null 2>&1; then
  err ".env.local is tracked by git"
fi

if [[ -n "${GITHUB_ACTIONS:-}" ]]; then
  if [[ -n "${KYOU_WIFI_SSID:-}${KYOU_WIFI_PASSWORD:-}" ]]; then
    err "KYOU_WIFI_* is set in CI (the firmware artifact must not contain Wi-Fi credentials)"
  else
    echo "ok: no Wi-Fi credentials in CI"
  fi
fi

scanned=0
for name in KYOU_WIFI_SSID KYOU_WIFI_PASSWORD; do
  value="${!name:-}"
  [[ -z "$value" ]] && continue
  scanned=$((scanned + 1))
  # 追跡中のファイル(作業ツリーとインデックス)
  files=$(git grep -l -F -e "$value" -- . 2>/dev/null; git grep -l --cached -F -e "$value" -- . 2>/dev/null)
  if [[ -n "$files" ]]; then
    err "the value of $name is in tracked files:"; sort -u <<<"$files" | sed 's/^/  /'
  fi
  # 履歴(すべてのブランチ)
  commits=$(git log --all --format=%h -S"$value" 2>/dev/null)
  if [[ -n "$commits" ]]; then
    err "the value of $name is in git history (commits: $(tr '\n' ' ' <<<"$commits"))"
  fi
done
if [[ $scanned -eq 0 ]]; then
  echo "ok: no KYOU_WIFI_* values to scan (not set in .env.local)"
else
  echo "scanned $scanned value(s) from .env.local in tracked files and history"
fi

echo "--- secret-scan: $errors error(s)"
[[ $errors -eq 0 ]]
