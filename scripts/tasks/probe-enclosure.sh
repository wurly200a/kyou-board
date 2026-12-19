#!/usr/bin/env bash
# desc: build123d をコンテナで動かし、イメージの大きさ・作る時間・仮の筐体の STEP/STL/SVG が毎回同じかを測る(phase10 Step 0)
set -euo pipefail
cd "$REPO_ROOT"
img=kyou-board/probe-enclosure:local
s=$(date +%s)
docker build -q --no-cache -t "$img" scripts/probe/enclosure >/dev/null
echo "image: build $(( $(date +%s) - s ))s (no cache), size $(docker image inspect -f '{{.Size}}' "$img" | awk '{printf "%.0f MB", $1/1e6}')"
docker run --rm "$img" pip list 2>/dev/null | grep -iE "^(build123d|cadquery|ocp|vtk|numpy)"
run() { docker run --rm -v "$REPO_ROOT":/work -w /work -u "$(id -u):$(id -g)" -e HOME=/tmp "$img" python -I scripts/probe/enclosure/model.py "$1"; }
for i in 1 2; do s=$(date +%s.%N); run "build/probe/enclosure/run$i"; echo "run$i: container $(echo "$(date +%s.%N)-$s" | bc | cut -c1-4)s"; done
for f in case.step case.stl case-iso.svg; do
  if cmp -s "build/probe/enclosure/run1/$f" "build/probe/enclosure/run2/$f"; then echo "same: $f"; else echo "DIFF: $f"; diff <(cat "build/probe/enclosure/run1/$f") <(cat "build/probe/enclosure/run2/$f") | head -6 || true; fi
done
mkdir -p captures/probe-enclosure && cp build/probe/enclosure/run1/* captures/probe-enclosure/
