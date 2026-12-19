#!/usr/bin/env bash
# desc: VS Code の OCP CAD Viewer 拡張が使う .venv を作り直す(ocp_vscode と nanocct だけ。build123d は入れない)。code-cad でビューアを開く前に 1 回(ADR-0030)
set -euo pipefail
cd "$REPO_ROOT"
command -v uv >/dev/null || { echo "uv がありません: https://docs.astral.sh/uv/ の手順で入れてください" >&2; exit 1; }
rm -rf .venv
uv venv --python 3.12 .venv
VIRTUAL_ENV="$REPO_ROOT/.venv" uv pip install --require-hashes --no-deps -r docker/enclosure/viewer-requirements.txt
.venv/bin/python -c "import ocp_vscode; print('ocp_vscode', ocp_vscode.__version__, 'in', '$REPO_ROOT/.venv')"
