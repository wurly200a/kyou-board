#!/usr/bin/env bash
# desc: go-han の実サーバに読み取りだけでつなぎ、応答の形・大きさ・時間を確かめる(phase11 Step 0。接続先・トークン・中身は表示しない)
set -euo pipefail
cd "$REPO_ROOT"
: "${GOHAN_URL:?.env.local に GOHAN_URL を書く}" "${DEVICE_TOKEN:?.env.local に DEVICE_TOKEN を書く}"
out=captures/probe-gohan; mkdir -p "$out"
python3 -I scripts/probe/gohan/live_check.py "$out"
