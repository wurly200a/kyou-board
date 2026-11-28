# 設計書の PDF 化に使う文書用イメージ(ADR-0008、ADR-0012)。scripts/lib/doc.sh が毎回 docker build する(キャッシュが効く)
# pandoc 3.14 + typst 0.15.1(Alpine)に日本語フォント(Noto CJK)を足す
FROM pandoc/typst:3.14
RUN apk add --no-cache font-noto-cjk
