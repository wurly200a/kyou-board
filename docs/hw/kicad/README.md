# KiCad

電気的な接続の正(ADR-0009)。回路図・基板はここに置く。

- 回路図は phase03(OLED まで)、phase04(ボタン・LED)で作成・更新する
- ERC と PDF/SVG 出力は `scripts/run.sh` のタスクとして CI で行う(phase03 で作成)
- M2 の JLCPCB 基板はこの回路図から起こす
