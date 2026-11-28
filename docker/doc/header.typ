// pandoc の Typst 出力の見た目の調整(scripts/tasks/doc.sh が -H で渡す)。
// エンジン固有の書き方はここだけに置く(ADR-0012)。
// 本文の両端揃えはテンプレートが後から有効にするので、狭い表のセルだけ明示的に切る
#show table.cell: set par(justify: false)
#show table.cell: set align(left)
#show table.cell: set text(size: 9pt)
#show raw: set text(font: ("DejaVu Sans Mono", "Noto Sans CJK JP"))
