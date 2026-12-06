#!/usr/bin/env bash
# desc: 手元の esptool で書き込む道を調べる(版ごとのコマンド、CI の artifact だけで書けるか、merge-bin)。実機には書かない(phase04 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
out=captures/probe-esptool; rm -rf "$out"; mkdir -p "$out/artifact"
[[ -f build/firmware/flasher_args.json ]] || { echo "先に scripts/run.sh build" >&2; exit 1; }

# CI の artifact「firmware」と同じファイルだけを集める(.github/workflows/ci.yml の upload firmware)
( cd build/firmware && cp --parents kyou-board.bin bootloader/bootloader.bin partition_table/partition-table.bin flasher_args.json "$REPO_ROOT/$out/artifact/" )
echo "== artifact の中身"; (cd "$out/artifact" && find . -type f -printf '%s\t%p\n' | sort -k2)

echo "== ビルダーの esptool"
in_builder "python -m esptool version 2>/dev/null || python -m esptool -h | head -1"

# 手元で入れる esptool を、ホストを汚さずに試す(python の公式イメージ + pip)。v4 の最終版と最新版
for spec in "esptool<5" "esptool"; do
  echo "== pip install '$spec'"
  docker run --rm -v "$REPO_ROOT/$out":/w -w /w -u "$(id -u):$(id -g)" -e HOME=/tmp python:3.12-slim bash -c "
    set -e
    pip install -q --no-cache-dir --user '$spec' 2>&1 | grep -v -i 'warning\|notice' || true
    export PATH=/tmp/.local/bin:\$PATH
    v=\$(python -m esptool version 2>/dev/null | tail -1); echo \"version: \$v\"
    echo '-- コマンド名(実行ファイル)'; ls /tmp/.local/bin | grep -i esptool
    echo '-- write_flash(v4 の綴り)と write-flash(v5 の綴り)を受け付けるか(--help の 1 行目)'
    python -m esptool write_flash --help 2>&1 | head -1
    python -m esptool write-flash --help 2>&1 | head -1
    echo '-- artifact の flasher_args.json から 1 つのイメージに結合(merge-bin)'
    cd artifact
    tag=\$(echo '$spec' | tr -dc 'a-z0-9')
    if python -m esptool --chip esp32 merge-bin --help >/dev/null 2>&1; then cmd=merge-bin; else cmd=merge_bin; fi
    python -m esptool --chip esp32 \$cmd -o ../merged-\$tag.bin --flash_mode dio --flash_freq 40m --flash_size 4MB \
      0x1000 bootloader/bootloader.bin 0x8000 partition_table/partition-table.bin 0x10000 kyou-board.bin 2>&1 | tail -2
    ls -l ../merged-\$tag.bin | awk '{print \"merged: \" \$5 \" bytes\"}'
  "
done
echo "== 2 つの版の merge 結果が同じか"
sha256sum "$out"/merged-*.bin
