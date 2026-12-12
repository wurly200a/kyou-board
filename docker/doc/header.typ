// pandoc の Typst 出力の見た目の調整(scripts/tasks/doc.sh が -H で渡す)。
// エンジン固有の書き方はここだけに置く(ADR-0012)。
// 本文の両端揃えはテンプレートが後から有効にするので、狭い表のセルだけ明示的に切る
#show table.cell: set par(justify: false)
#show table.cell: set align(left)
#show table.cell: set text(size: 9pt)
#show raw: set text(font: ("DejaVu Sans Mono", "Noto Sans CJK JP"))
// 表は格子の罫線で囲む(和文の文書の見慣れた形)。見出しの行は薄い灰色
#set table(stroke: 0.5pt + black, fill: (_, y) => if y == 0 { luma(235) })
// pandoc は表を figure で包む。figure は既定でページをまたげないので、長い表がページからはみ出す
#show figure.where(kind: table): set block(breakable: true)
