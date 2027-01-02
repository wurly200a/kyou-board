#pragma once

#include "kyou/meals_board.hpp"
#include "kyou/setup_screens.hpp"
#include "kyou/weather_board.hpp"
#include "lvgl.h"

#include "kyou/ui/font.hpp"
#include "kyou/ui/ui.hpp"

// 画面を描く部品(reminder_screen.cpp)と、画面ごとの描き方
namespace kyou::ui {

// 1 行の文。inverted = 反転の帯の中(点灯の地に消灯の字)
void label(lv_obj_t* parent, const char* text, int x, int y, bool inverted = false);
void image(lv_obj_t* parent, const lv_image_dsc_t* img, int x, int y);
// 点灯の四角(横線と、反転の地)
void bar(lv_obj_t* parent, int x, int y, int w, int h);

// 左に 64x64 の白地で QR コードを描く。今の長さ(34〜37 字)なら 29 マス x 2 画素で、余白は 3 画素
void qr(lv_obj_t* parent, const std::string& text);
inline constexpr int kBesideQrX = 68;  // QR コードの右に出す文の左端

// go-han の画面。band = 下に知らせの帯が重なる
void draw_meals(lv_obj_t* parent, const meals::View& view, bool band);

// 天気の画面(REQ-017)。band = 下に知らせの帯が重なる
void draw_weather(lv_obj_t* parent, const weather::View& view, bool band);

// 情報の画面(REQ-014)
void draw_info(lv_obj_t* parent, const info::View& view);

// 初期設定に戻す長押しの途中(REQ-013)。seconds = 残りの秒(0 = 消している)
void draw_reset(lv_obj_t* parent, int seconds);

// 初期設定の間の画面(REQ-012)
void draw_setup(lv_obj_t* parent, const wifi::SetupView& view);

}  // namespace kyou::ui
