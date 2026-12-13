#pragma once

#include "lvgl.h"

// 画面のフォント(12 px、1bit。PixelMplus12 から使う字だけ。生成物は src/ui/fonts/kyou_font_12.c。ADR-0025)
extern "C" {
extern const lv_font_t kyou_font_12;
}
