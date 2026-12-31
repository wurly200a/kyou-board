#!/usr/bin/env bash
# desc: ゴミ出しのルールを 2 年分保存できるかを QEMU で測る(phase13 Step 0。先に probe-settings-fw を 1 度)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
b=build/probe/settings
cp -r scripts/probe/settings/fw/. "$b/src1/"
in_builder "set -e
ninja -C $b/l1 -j6 >$b/l1.log 2>&1 || { grep -m8 -i error $b/l1.log; exit 1; }
(cd $b/l1 && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o flash.bin @flash_args >/dev/null)
python3 -I scripts/probe/area-rules/capacity.py $b"
