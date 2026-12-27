#pragma once

#include "kyou/reminder.hpp"
#include "lvgl.h"

namespace kyou::ui {

// 品目のアイコン(12×12、I1)。None には nullptr を返す
const lv_image_dsc_t* icon_image(reminder::Icon icon);

inline constexpr int kIconSize = 12;

}  // namespace kyou::ui
