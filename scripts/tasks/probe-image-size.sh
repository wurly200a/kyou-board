#!/usr/bin/env bash
# desc: ビルダーイメージに QEMU・GoogleTest を足したときのサイズ増を測る(phase01 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
tag=kyou-board/probe-image-size:local
trap 'docker rmi -f "$tag" >/dev/null 2>&1 || true' EXIT

# 1 RUN = 1 増分にして、docker history で増分ごとのサイズを見る
docker build -q -t "$tag" - <<DOCKERFILE >/dev/null
FROM $BUILDER_IMAGE
USER root
RUN apt-get update && apt-get install -y --no-install-recommends libsdl2-2.0-0 libslirp0 && rm -rf /var/lib/apt/lists/*
RUN apt-get update && apt-get install -y --no-install-recommends libgtest-dev && rm -rf /var/lib/apt/lists/*
USER ubuntu
RUN python3 /opt/esp-idf/tools/idf_tools.py install qemu-xtensa && rm -rf /opt/espressif/dist/qemu-*
USER root
DOCKERFILE

echo "== layers added (uncompressed)"
docker history --format '{{.Size}}\t{{.CreatedBy}}' "$tag" | head -6 | sed -E 's/\t.*(libsdl2|libgtest|qemu-xtensa).*/\t\1/'
echo "== total (uncompressed)"
printf 'base:  %s\n' "$(docker image inspect -f '{{.Size}}' "$BUILDER_IMAGE" | numfmt --to=iec)"
printf 'probe: %s\n' "$(docker image inspect -f '{{.Size}}' "$tag" | numfmt --to=iec)"
echo "== compressed size of the added files (gzip, streamed; nothing is written to disk)"
gz() { docker run --rm --entrypoint bash "$tag" -c "$1" | gzip -6 | wc -c | numfmt --to=iec; }
printf '  qemu-xtensa:          %s\n' "$(gz 'tar -cf - /opt/espressif/tools/qemu-xtensa 2>/dev/null')"
echo "  (libsdl2 + libslirp: apt layer above; dependencies already in the base are not counted)"
printf '  libgtest-dev:         %s\n' "$(gz 'dpkg -L libgtest-dev googletest 2>/dev/null | while read f; do [ -f "$f" ] && echo "$f"; done | tar -cf - -T - 2>/dev/null')"
echo "== qemu on PATH after export.sh"
docker run --rm --entrypoint bash "$tag" -c '. /opt/esp-idf/export.sh >/dev/null 2>&1; command -v qemu-system-xtensa || echo "not on PATH"'
