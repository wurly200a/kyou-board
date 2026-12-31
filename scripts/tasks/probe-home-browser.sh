#!/usr/bin/env bash
# desc: 開発機の Chrome(headless)で、QEMU の中の製品の設定画面と、ゴミの日のページを操作して確かめる(phase12b Step 4、phase13 Step 4。先に build)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"
cd "$REPO_ROOT"
out=captures/probe-home-browser; img=build/probe/home-browser.bin; name=kyou-probe-home-$$; port=8183
mkdir -p "$out" build/probe
in_builder "cd build/firmware && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o ../probe/home-browser.bin @flash_args >/dev/null"
run=${QEMU_RUN//$QEMU_FLASH_IMG/$img}
trap 'docker kill "$name" >/dev/null 2>&1 || true' EXIT
BUILDER_DOCKER_OPTS="$QEMU_DOCKER_OPTS --name $name -p 127.0.0.1:$port:$port" in_builder "$SNTP_SERVER_RUN
${run//model=open_eth/model=open_eth,hostfwd=tcp::$port-:80}" </dev/null >"$out/qemu.log" 2>&1 &
for _ in $(seq 40); do curl -fs -m 2 -o /dev/null "http://127.0.0.1:$port/" && break; sleep 0.5; done
python3 -I scripts/probe/settings/home_browser.py "$port" "$out" ${PROBE_PAGE:-}  # PROBE_PAGE=garbage でゴミの日のページ
sleep 2; grep -a "kyou-board web:\|kyou-board features" "$out/qemu.log"
