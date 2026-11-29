// 画面の中身。phase03 は確認用の仮の画面だけ(本番の画面は phase08)
#include <string>

#include "kyou/ui/ui.hpp"
#include "lvgl.h"

namespace kyou::ui {

void Ui::show_placeholder(std::string_view version) {
    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(scr, lv_color_white(), 0);
    lv_obj_set_style_border_width(scr, 1, 0);

    const std::string ver = "v" + std::string(version);
    const char* lines[] = {"kyou-board", ver.c_str(), "128x64 LVGL"};
    for (int i = 0; i < 3; i++) {
        lv_obj_t* label = lv_label_create(scr);
        lv_label_set_text(label, lines[i]);  // LVGL が文字列を複製する
        lv_obj_set_style_text_color(label, lv_color_white(), 0);
        lv_obj_set_pos(label, 4, 4 + i * 12);
    }
    lv_obj_t* old = lv_screen_active();
    lv_screen_load(scr);
    if (old) lv_obj_delete(old);
}

}  // namespace kyou::ui
