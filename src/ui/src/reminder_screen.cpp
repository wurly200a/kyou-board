// リマインダーの画面(phase08a。案は docs/images/mockups/phase08/)。中身(文字列)は core の make_view が作り、ここは配置と絵だけ
#include "icons.hpp"
#include "kyou/ui/font.hpp"
#include "kyou/ui/ui.hpp"
#include "lvgl.h"

namespace kyou::ui {

namespace {

// 12 px(行の高さ 14 px)の 4 行の上端と横線(phase08 Step 0 の調査 1)
constexpr int kRowHeader = 0;
constexpr int kLine = 14;
constexpr int kRowToday = 16;
constexpr int kRowTomorrow = 31;
constexpr int kRowNote = 49;
constexpr int kItemsX = 30;     // 「今日」「明日」の右から品目
constexpr int kNameStride = 42; // アイコン 12 + 間 2 + 漢字 2 文字 24 + 間 4
constexpr int kIconStride = 16; // 3 品目以上はアイコンだけ

void label(lv_obj_t* parent, const char* text, int x, int y) {
    lv_obj_t* l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, &kyou_font_12, 0);
    lv_obj_set_style_text_color(l, lv_color_white(), 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_CLIP);  // 1 行に収め、はみ出した分は切る(折り返さない)
    lv_obj_set_width(l, kWidth - x);
    lv_label_set_text(l, text);
    lv_obj_set_pos(l, x, y);
}

void icon(lv_obj_t* parent, reminder::Icon which, int x, int y) {
    const lv_image_dsc_t* img = icon_image(which);
    if (!img) return;
    lv_obj_t* im = lv_image_create(parent);
    lv_image_set_src(im, img);
    lv_obj_set_pos(im, x, y);
}

void hline(lv_obj_t* parent, int y) {
    lv_obj_t* r = lv_obj_create(parent);
    lv_obj_remove_style_all(r);
    lv_obj_set_style_bg_color(r, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, 0, y);
    lv_obj_set_size(r, kWidth, 1);
}

void day_row(lv_obj_t* parent, const char* day, const reminder::DayView& d, int y) {
    label(parent, day, 0, y);
    if (d.items.empty()) {
        label(parent, "なし", kItemsX, y);
        return;
    }
    const int icon_y = y + (lv_font_get_line_height(&kyou_font_12) - kIconSize) / 2;
    const bool names = d.items.size() <= 2;
    int x = kItemsX;
    for (const auto& item : d.items) {
        icon(parent, item.icon, x, icon_y);
        if (names) {
            // アイコンがなければ名前だけ(アイコンの場所は空ける)
            label(parent, item.name.c_str(), x + kIconSize + 2, y);
            x += kNameStride;
        } else {
            x += kIconStride;
        }
    }
}

}  // namespace

void Ui::show(const reminder::View& view) {
    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

    label(scr, view.header.c_str(), 0, kRowHeader);
    hline(scr, kLine);
    if (view.show_days) {
        day_row(scr, "今日", view.today, kRowToday);
        day_row(scr, "明日", view.tomorrow, kRowTomorrow);
    } else {
        label(scr, view.message.c_str(), 0, kRowToday + 4);
    }
    if (!view.note.empty()) label(scr, view.note.c_str(), 0, kRowNote);

    lv_obj_t* old = lv_screen_active();
    lv_screen_load(scr);
    if (old) lv_obj_delete(old);
}

}  // namespace kyou::ui
