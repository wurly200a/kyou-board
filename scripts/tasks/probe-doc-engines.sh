#!/usr/bin/env bash
# desc: PDF エンジンの候補(LaTeX / WeasyPrint / Typst)で設計書を変換し、時間・サイズ・ページ画像を残す(phase02 Step 0)
set -euo pipefail
out="${CAPTURE_DIR:-captures/probe-doc-engines}"; out="${out#"$REPO_ROOT"/}"; mkdir -p "$out"  # コンテナ内では /work からの相対パス
font="Noto Sans CJK JP"; serif="Noto Serif CJK JP"
# 候補ごとの派生イメージ(フォントを足すだけ)。1 RUN = 1 増分にしてサイズを分けて見る
declare -A base=( [latex]=pandoc/extra:latest [weasy]=pandoc/core:latest [typst]=pandoc/typst:latest )
# LaTeX: luatex-ja は既定の和文フォント(原ノ味)を必ず読むので、Noto ではなく TeX Live の haranoaji を足す
declare -A fonts=( [latex]="tlmgr install haranoaji && mktexlsr" [weasy]="apk add --no-cache font-noto-cjk" [typst]="apk add --no-cache font-noto-cjk" )
declare -A extra=( [latex]=true [weasy]="apk add --no-cache weasyprint" [typst]=true )
docker pull -q pandoc/core:latest >/dev/null
for c in latex weasy typst; do
  tag="kyou-board/probe-doc-$c:local"
  docker build -q -t "$tag" - <<DOCKERFILE >/dev/null
FROM ${base[$c]}
RUN ${fonts[$c]}
RUN ${extra[$c]}
DOCKERFILE
  echo "=== $c (${base[$c]})"
  printf 'base: %s  probe: %s\n' "$(docker image inspect -f '{{.Size}}' "${base[$c]}" | numfmt --to=iec)" \
    "$(docker image inspect -f '{{.Size}}' "$tag" | numfmt --to=iec)"
  docker history --format '{{.Size}}\t{{.CreatedBy}}' "$tag" | head -2 | cut -c1-70
done

# 入力: book.yaml の順(front matter は pandoc がメタデータとして読む)+ 境界のサンプル
mapfile -t chapters < <(sed -n 's/^ *- file: *//p' docs/architecture/book.yaml | sed 's|^|docs/architecture/|')
inputs=("${chapters[@]}" scripts/probe/doc-edge-cases.md)
common=(--toc -M title="kyou-board アーキテクチャ設計書" -M lang=ja)
css="$out/weasy.css"
cat > "$css" <<CSS
@page { size: A4; margin: 20mm; }
body { font-family: "$font"; font-size: 10pt; line-height: 1.6; }
pre, code { font-family: monospace, "$font"; } pre { white-space: pre-wrap; }
table { border-collapse: collapse; } th, td { border: 1px solid #999; padding: 2px 4px; }
CSS
engine_args() { # engine_args <候補>: 候補ごとの pandoc の引数(フォント名に空白があるので配列で)
  case "$1" in
    latex) args=(--pdf-engine=lualatex -V documentclass=ltjsarticle -V geometry=margin=20mm) ;;
    weasy) args=(--pdf-engine=weasyprint --css="$css") ;;
    typst) args=(--pdf-engine=typst -V "mainfont=$font" -V papersize=a4 -H scripts/probe/doc-typst-header.typ) ;;
  esac
}
for c in latex weasy typst; do
  tag="kyou-board/probe-doc-$c:local"; engine_args "$c"
  echo "=== convert: $c"
  start=$(date +%s.%N)
  if docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -v "$REPO_ROOT:/work" -w /work "$tag" \
       "${inputs[@]}" "${common[@]}" "${args[@]}" -o "$out/$c.pdf" 2>&1 | tail -20; then :; fi
  printf 'time: %.1fs\n' "$(echo "$(date +%s.%N) - $start" | bc)"
  [[ -f "$out/$c.pdf" ]] && echo "pdf: $(stat -c %s "$out/$c.pdf" | numfmt --to=iec)" || echo "pdf: (none)"
done

# ページ画像(確認用。poppler は候補のイメージに入れず、別に使う)
docker build -q -t kyou-board/probe-doc-render:local - <<'DOCKERFILE' >/dev/null
FROM alpine:3
RUN apk add --no-cache poppler-utils
DOCKERFILE
for c in latex weasy typst; do
  [[ -f "$out/$c.pdf" ]] || continue
  docker run --rm -u "$(id -u):$(id -g)" -v "$REPO_ROOT:/work" -w /work kyou-board/probe-doc-render:local \
    sh -c "echo \"$c pages: \$(pdfinfo $out/$c.pdf | sed -n 's/^Pages: *//p')\"; pdffonts $out/$c.pdf | tail -n +3 | awk '{print \"  font:\", \$1}' | sort -u; pdftoppm -r 80 -png $out/$c.pdf $out/$c"
done
ls "$out"
