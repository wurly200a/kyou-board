# 画面のフォント

`kyou_font_12.c` は生成物(手で書き換えない)。`scripts/run.sh font` で作り直してコミットする(ADR-0025、ADR-0033)。

| もの | 中身 |
|---|---|
| `kyou_font_12.c` | 12 px、1bit の LVGL のフォント。大きいので、コメントは落としてある |
| `kyou_font_12.chars` | 入れた字の一覧(ASCII 以外。生成物) |

- 元のフォント: PixelMplus12-Regular(PixelMplus 20130602、<https://github.com/itouhiro/PixelMplus>)。
- 元のフォントのライセンス: M+ FONT LICENSE(下)。使用・複製・改変・再配布が自由で、表示の義務はない。
- 変換の道具: `lv_font_conv` 1.5.3(MIT)。作り直すときだけ、`node:22-alpine` のコンテナで動かす。
- 入れる字: ASCII の印字できる字(0x20〜0x7E)と、JIS X 0208 の全部(第 2 水準の漢字まで。`scripts/lib/font_chars.py`)。

```
M+ FONTS                                Copyright (C) 2002-2013 M+ FONTS PROJECT

These fonts are free software.
Unlimited permission is granted to use, copy, and distribute them, with
or without modification, either commercially or noncommercially.
THESE FONTS ARE PROVIDED "AS IS" WITHOUT WARRANTY.
```
