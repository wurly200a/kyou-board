#!/usr/bin/env bash
# desc: アーキテクチャ設計書を book.yaml の順で 1 つの PDF にする(build/doc/kyou-board-architecture.pdf。文書用コンテナ)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/doc.sh"
source "$REPO_ROOT/scripts/lib/trace.sh"
cd "$REPO_ROOT"

out=build/doc; src="$out/src"
pdf="$out/kyou-board-architecture.pdf"
rm -rf "$src"; mkdir -p "$src"

# 表紙: 生成日時、git ハッシュ、REQ の状態集計
generated_at="$(TZ=Asia/Tokyo date '+%Y-%m-%d %H:%M JST')"
git_rev="$(git describe --always --dirty 2>/dev/null || echo unknown)"
declare -A count
for f in docs/requirements/REQ-*.md; do
  st="$(doc_fm "$f" state)"; count[$st]=$(( ${count[$st]:-0} + 1 ))
done
{
  echo "title: \"$(sed -n 's/^title: *"\{0,1\}\([^"]*\)"\{0,1\}$/\1/p' docs/architecture/book.yaml)\""
  echo "subtitle: \"生成 $generated_at / git $git_rev\""
  echo "lang: ja"
  echo "abstract-title: \"要求(REQ)の状態集計\""
  echo "abstract: |"
  echo "  | 状態 | 件数 |"
  echo "  |---|---|"
  for s in proposed accepted planned implemented verified changed superseded rejected; do
    echo "  | $s | ${count[$s]:-0} |"
  done
} > "$src/meta.yaml"

# 章: front matter を外し、draft の章は見出しの直後に「未確定」の注記を入れる。
# generated: true の章は trace_generate が build/doc/<file> に書いたものを使う
trace_generate "$out"
# 画像は章のファイルからの相対パスで書く(例: ../images/screens/placeholder.png)。前処理した章は build/doc/src にあるので、
# pandoc の --resource-path に docs/architecture を足して、元の章の場所から探させる
inputs=()
while IFS=$'\t' read -r file generated; do
  from="docs/architecture/$file"
  [[ "$generated" == true && -f "$out/$file" ]] && from="$out/$file"
  [[ -f "$from" ]] || { echo "ERROR: book.yaml の章がない: $from"; exit 1; }
  state="$(doc_fm "docs/architecture/$file" state)"
  awk -v draft="$([[ "$state" == draft ]] && echo 1 || echo 0)" '
    NR==1 && $0=="---" { infm=1; next }
    infm { if ($0=="---") infm=0; next }
    { print }
    draft && !done && /^# / { print ""; print "> **未確定(draft)**: この章は合意前の内容を含む。"; done=1 }
  ' "$from" > "$src/$file"
  inputs+=("$src/$file")
  echo "chapter: $file ($from, state=${state:-?})"
done < <(doc_chapters)

doc_image
# --columns を大きくして、表の列の幅を中身に合わせる(既定では、長い行のある表は区切り線の - の数で等分になる)
in_doc "${inputs[@]}" --metadata-file="$src/meta.yaml" --toc --resource-path=.:docs/architecture \
  --columns=1000 --pdf-engine=typst -V "mainfont=Noto Sans CJK JP" -V papersize=a4 -H docker/doc/header.typ \
  -o "$pdf"
echo "pdf: $pdf ($(stat -c %s "$pdf" | numfmt --to=iec), git $git_rev)"
