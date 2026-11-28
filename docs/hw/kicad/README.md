# KiCad

電気的な接続の正(ADR-0009)。回路図・基板はここに置く。

- 回路図は phase04(OLED まで)、phase05(ボタン・LED)で作成・更新する
- ERC と PDF/SVG 出力は `scripts/run.sh` のタスクとして CI で行う(phase04 で作成)
- M2 の JLCPCB 基板はこの回路図から起こす
