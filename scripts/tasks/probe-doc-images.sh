#!/usr/bin/env bash
# desc: 文書用イメージの候補を取得し、版・サイズ・同梱ツールを調べる(phase02 Step 0)
set -euo pipefail
images=(${PROBE_DOC_IMAGES:-pandoc/latex:latest pandoc/extra:latest pandoc/typst:latest})
for img in "${images[@]}"; do
  echo "=== $img"
  start=$(date +%s); docker pull -q "$img" >/dev/null; echo "pull: $(( $(date +%s) - start ))s"
  echo "digest: $(docker image inspect -f '{{index .RepoDigests 0}}' "$img")"
  echo "created: $(docker image inspect -f '{{.Created}}' "$img")"
  printf 'size (uncompressed): %s\n' "$(docker image inspect -f '{{.Size}}' "$img" | numfmt --to=iec)"
  docker run --rm --entrypoint sh "$img" -c '
    head -2 /etc/os-release
    pandoc --version | head -1
    for t in lualatex xelatex typst weasyprint tlmgr pdftoppm fc-list; do
      printf "  %-10s %s\n" "$t" "$(command -v $t || echo -)"; done
    command -v tlmgr >/dev/null && for p in luatexja xecjk; do
      printf "  tex pkg %-8s %s\n" "$p" "$(kpsewhich $p.sty 2>/dev/null || echo -)"; done
    command -v typst >/dev/null && typst --version
    echo "  CJK fonts: $(fc-list :lang=ja 2>/dev/null | wc -l)"
  ' || echo "(inspect failed)"
done
