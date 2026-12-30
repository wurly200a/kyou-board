#!/usr/bin/env bash
# desc: 開発機の Chrome(headless)から QEMU の中の設定画面を開き、ログイン・保存・読み直しを確かめる(phase12 Step 0。先に probe-settings-fw)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
b=build/probe/settings; name=kyou-probe-browser-$$; prof=$(mktemp -d)
cp "$b/l1/flash.bin" "$b/browser.bin"
trap 'docker kill "$name" >/dev/null 2>&1 || true; rm -rf "$prof"' EXIT
BUILDER_DOCKER_OPTS="--name $name -p 127.0.0.1:8180:8180" in_builder "qemu-system-xtensa -machine esp32 -display none -serial mon:stdio -nic user,model=open_eth,hostfwd=tcp::8180-:80 -drive file=$b/browser.bin,if=mtd,format=raw" </dev/null >"$b/browser.log" 2>&1 &
for _ in $(seq 40); do curl -fs -m 2 -o /dev/null http://127.0.0.1:8180/ && break; sleep 0.5; done
timeout 40 google-chrome --headless=new --user-data-dir="$prof" --no-first-run --virtual-time-budget=15000 --dump-dom 'http://127.0.0.1:8180/#selftest' 2>/dev/null | grep -o 'selftest: [^<]*'
