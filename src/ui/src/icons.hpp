#pragma once

#include "kyou/meals.hpp"
#include "kyou/reminder.hpp"
#include "kyou/weather.hpp"
#include "lvgl.h"

namespace kyou::ui {

// 品目のアイコン(12×12、I1)。None には nullptr を返す
const lv_image_dsc_t* icon_image(reminder::Icon icon);

// 食事の絵(12×12、I1。右の 1 列は空き)。inverted = 点灯の地に消灯の絵
const lv_image_dsc_t* meal_image(meals::Meal meal, bool inverted);

// 天気の絵(12×12、I1)。Unknown には nullptr を返す
const lv_image_dsc_t* weather_image(weather::Sky sky);

inline constexpr int kIconSize = 12;

}  // namespace kyou::ui
