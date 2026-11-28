#!/usr/bin/env bash
# desc: 文書用イメージ(pandoc/typst + Noto CJK)をキャッシュなしで作る時間と、版を固定できるタグを調べる(phase02 Step 0)
set -euo pipefail
base="${PROBE_DOC_BASE:-pandoc/typst:3.14}"
start=$(date +%s); docker pull -q "$base" >/dev/null; echo "pull $base: $(( $(date +%s) - start ))s"
echo "digest: $(docker image inspect -f '{{index .RepoDigests 0}}' "$base")"
echo "same as latest: $( [[ "$(docker image inspect -f '{{.Id}}' "$base")" == "$(docker image inspect -f '{{.Id}}' pandoc/typst:latest 2>/dev/null)" ]] && echo yes || echo no)"
tag=kyou-board/probe-doc-image-build:local
trap 'docker rmi -f "$tag" >/dev/null 2>&1 || true' EXIT
start=$(date +%s)
docker build -q --no-cache -t "$tag" - <<DOCKERFILE >/dev/null
FROM $base
RUN apk add --no-cache font-noto-cjk
DOCKERFILE
echo "build (no cache, base already pulled): $(( $(date +%s) - start ))s"
docker run --rm --entrypoint sh "$tag" -c 'cat /etc/alpine-release; apk info -v font-noto-cjk 2>/dev/null; typst --version; pandoc --version | head -1'
