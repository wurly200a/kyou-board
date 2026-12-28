#!/usr/bin/env bash
# desc: 固まったときの再起動と、通信が止まって戻る動きを QEMU で測る(phase11c Step 0。引数: build / run。製品のソースは変えない)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"
b=build/probe/hang; out=captures/probe-hang
if [[ "${1:-build}" == build ]]; then
  mkdir -p "$REPO_ROOT/$b"
  rsync -a --delete "$REPO_ROOT/src/" "$REPO_ROOT/$b/src/"
  cp "$REPO_ROOT/VERSION" "$REPO_ROOT/$b/VERSION"  # src/ から見た ../VERSION
  # 認証情報は入れない(QEMU では使わない)
  mkdir -p "$REPO_ROOT/$b/secrets"
  env -i PATH="$PATH" python3 -I "$REPO_ROOT/scripts/lib/wifi_credentials.py" "$REPO_ROOT/$b/secrets/wifi_credentials.h"
  env -i PATH="$PATH" python3 -I "$REPO_ROOT/scripts/lib/gohan_credentials.py" "$REPO_ROOT/$b/secrets/gohan_credentials.h"
  python3 -I "$REPO_ROOT/scripts/probe/hang/instrument.py" "$REPO_ROOT/$b/src"
  in_builder "idf.py -C $b/src/firmware -B \$PWD/$b/fw -D SDKCONFIG=\$PWD/$b/fw/sdkconfig -D KYOU_SECRETS_DIR=\$PWD/$b/secrets build && cd $b/fw && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o qemu_flash.bin @flash_args >/dev/null"
  exit
fi
mkdir -p "$REPO_ROOT/$out"
names=(${2:-normal hang spin input gohan recover link restart noreboot})
scenario() { # <名前>: scripts/probe/hang/run.py の場面を、別々のコンテナ(= 別々のネットワーク)で動かす
  BUILDER_DOCKER_OPTS="$QEMU_DOCKER_OPTS" in_builder "python3 scripts/probe/hang/run.py $1 $b/fw/qemu_flash.bin" >"$REPO_ROOT/$out/$1.log" 2>&1 </dev/null || echo "$1: rc=$?"
}
for s in "${names[@]}"; do scenario "$s" & done
wait
for s in "${names[@]}"; do echo "=== $s"; grep -a -E "^\[|rc=" "$REPO_ROOT/$out/$s.log" | grep -a -E "probe|scenario|gohan:|net:|time:|storage:|reminder:|rst:|task_wdt|Reboot|led:" || true; done
