#!/usr/bin/env bash
# desc: 筐体の形(部品と、中の部品の簡単な形)を OCP CAD Viewer に送る。先に VS Code の OCP CAD Viewer(またはスタンドアロンのビューア)をポート 3939 で開いておく(VS Code の拡張には、初回に scripts/run.sh viewer-venv で作る .venv が要る)。ポートは OCP_PORT で変えられる(ADR-0030)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/enclosure.sh"
cd "$REPO_ROOT"
port="${OCP_PORT:-3939}"
ENCLOSURE_DOCKER_OPTS="--network host" in_enclosure python -m enclosure show --port "$port"
