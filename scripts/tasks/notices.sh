#!/usr/bin/env bash
# desc: ファームウェアに入る第三者のライセンス表示(build/firmware/THIRD-PARTY-NOTICES.txt)を作る。表(src/firmware/third_party.toml)にないアーカイブがリンクされていれば失敗する。先に build が要る(ADR-0029)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
for m in build/firmware/kyou-board.map build/firmware/bootloader/bootloader.map; do
  [[ -f "$REPO_ROOT/$m" ]] || { echo "$m がありません。先に scripts/run.sh build を実行してください" >&2; exit 1; }
done
in_builder "python3 -I scripts/lib/third_party_notices.py src/firmware/third_party.toml build/firmware/THIRD-PARTY-NOTICES.txt build/firmware/kyou-board.map build/firmware/bootloader/bootloader.map"
