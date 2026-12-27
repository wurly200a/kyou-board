#!/usr/bin/env bash
# desc: 秘密情報(Wi-Fi の認証情報、go-han の接続先とトークン)がリポジトリに入っていないかを確かめる(REQ-110、REQ-010、ADR-0024)。値は表示しない
#   1. .env.local が git に無視されている(コミットされない)
#   2. .env.local の KYOU_WIFI_SSID / KYOU_WIFI_PASSWORD / GOHAN_URL / DEVICE_TOKEN の値そのもの(GOHAN_URL はホスト名も)が、
#      追跡中のファイル・これから足すファイル(git が無視しないもの)・git の履歴にない
#   3. CI(GITHUB_ACTIONS)では、これらの値を持たない(CI のファームウェアの成果物に入らない。build も同じことを確かめる)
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
  if [[ -n "${KYOU_WIFI_SSID:-}${KYOU_WIFI_PASSWORD:-}${GOHAN_URL:-}${DEVICE_TOKEN:-}" ]]; then
    err "KYOU_WIFI_*, GOHAN_URL or DEVICE_TOKEN is set in CI (the firmware artifact must not contain credentials)"
  else
    echo "ok: no credentials in CI"
  fi
fi

scanned=0
found=$(mktemp); trap 'rm -f "$found"' EXIT
# git grep は「見つからない」が 1、失敗が 2 以上。失敗を「問題なし」と読まない
# (個人の git の設定 submodule.recurse があると --untracked が失敗するので、設定を打ち消す)
grep_files() {
  git -c submodule.recurse=false grep -l -F "$@" -- .
  [[ $? -le 1 ]] || err "git grep failed (see above)"
}
scan() { # scan <名前> <値>: 値は表示しない
  local name=$1 value=$2 files commits
  [[ -z "$value" ]] && return
  scanned=$((scanned + 1))
  # 作業ツリー(まだ git add していないファイルも)とインデックス
  grep_files --untracked -e "$value" >"$found"
  grep_files --cached -e "$value" >>"$found"
  files=$(sort -u "$found")
  if [[ -n "$files" ]]; then
    err "the value of $name is in tracked or new files:"; sed 's/^/  /' <<<"$files"
  fi
  # 履歴(すべてのブランチ)
  commits=$(git log --all --format=%h -S"$value") || err "git log failed"
  if [[ -n "$commits" ]]; then
    err "the value of $name is in git history (commits: $(tr '\n' ' ' <<<"$commits"))"
  fi
}
for name in KYOU_WIFI_SSID KYOU_WIFI_PASSWORD GOHAN_URL DEVICE_TOKEN; do scan "$name" "${!name:-}"; done
host=${GOHAN_URL:-}; host=${host#*://}; host=${host%%[/:?#]*}
scan "GOHAN_URL (host name)" "$host"
if [[ $scanned -eq 0 ]]; then
  echo "ok: no values to scan (not set in .env.local)"
else
  echo "scanned $scanned value(s) from .env.local in tracked and new files, and history"
fi

echo "--- secret-scan: $errors error(s)"
[[ $errors -eq 0 ]]
