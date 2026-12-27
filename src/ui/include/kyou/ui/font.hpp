#pragma once

#include <string>

#include "lvgl.h"

// 画面のフォント(12 px、1bit。PixelMplus12 の JIS X 0208 の全部と ASCII。生成物は src/ui/fonts/kyou_font_12.c。ADR-0033)
extern "C" {
extern const lv_font_t kyou_font_12;
}

namespace kyou::ui {

// 画面に出せる形にする(REQ-016)。フォントにない字と壊れた UTF-8 は「〓」に替える。
// 改行などの制御文字も「〓」になる(画面の文は 1 行ずつ置くので、使わない)
std::string displayable(const std::string& text);

}  // namespace kyou::ui
