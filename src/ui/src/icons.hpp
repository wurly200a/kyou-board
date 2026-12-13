#pragma once

#include "kyou/reminder.hpp"
#include "lvgl.h"

namespace kyou::ui {

// 品目のアイコン(12×12、I1)。None には nullptr を返す。inverted = 反転の帯の中で使う絵(08b)
const lv_image_dsc_t* icon_image(reminder::Icon icon, bool inverted = false);

inline constexpr int kIconSize = 12;

}  // namespace kyou::ui
