// リマインダーの画面(phase08a、知らせの帯と「済」は 08b。案は docs/images/mockups/phase08/)。中身(文字列)は core の make_view が作り、ここは配置と絵だけ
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
constexpr int kDoneX = kWidth - 12;  // 「済」(12 px の 1 文字)は行の右端
constexpr int kBandTextX = 2;   // 4 行目の帯の中の文は少し右から

// inverted = 反転の帯の中(点灯の地に消灯の字。phase08b)
void label(lv_obj_t* parent, const char* text, int x, int y, bool inverted = false) {
    lv_obj_t* l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, &kyou_font_12, 0);
    lv_obj_set_style_text_color(l, inverted ? lv_color_black() : lv_color_white(), 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_CLIP);  // 1 行に収め、はみ出した分は切る(折り返さない)
    lv_obj_set_width(l, kWidth - x);
    lv_label_set_text(l, text);
    lv_obj_set_pos(l, x, y);
}

void icon(lv_obj_t* parent, reminder::Icon which, int x, int y, bool inverted) {
    const lv_image_dsc_t* img = icon_image(which, inverted);
    if (!img) return;
    lv_obj_t* im = lv_image_create(parent);
    lv_image_set_src(im, img);
    lv_obj_set_pos(im, x, y);
}

// 点灯の横長の四角(横線と、反転の帯)
void bar(lv_obj_t* parent, int y, int h) {
    lv_obj_t* r = lv_obj_create(parent);
    lv_obj_remove_style_all(r);
    lv_obj_set_style_bg_color(r, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, 0, y);
    lv_obj_set_size(r, kWidth, h);
}

void hline(lv_obj_t* parent, int y) { bar(parent, y, 1); }

// inverted = 行を反転の帯にする(当日の朝の知らせ。帯は字の 1 px 上から)
void day_row(lv_obj_t* parent, const char* day, const reminder::DayView& d, int y, bool inverted) {
    if (inverted) bar(parent, y - 1, lv_font_get_line_height(&kyou_font_12) + 1);
    label(parent, day, 0, y, inverted);
    if (d.done) label(parent, "済", kDoneX, y, inverted);
    if (d.items.empty()) {
        label(parent, "なし", kItemsX, y, inverted);
        return;
    }
    const int icon_y = y + (lv_font_get_line_height(&kyou_font_12) - kIconSize) / 2;
    const bool names = d.items.size() <= 2;
    int x = kItemsX;
    for (const auto& item : d.items) {
        icon(parent, item.icon, x, icon_y, inverted);
        if (names) {
            // アイコンがなければ名前だけ(アイコンの場所は空ける)
            label(parent, item.name.c_str(), x + kIconSize + 2, y, inverted);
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
        day_row(scr, "今日", view.today, kRowToday, view.notify == reminder::Notify::Morning);
        day_row(scr, "明日", view.tomorrow, kRowTomorrow, false);
    } else {
        label(scr, view.message.c_str(), 0, kRowToday + 4);
    }
    if (view.notify == reminder::Notify::Evening) {
        // 前の晩の知らせ: 4 行目を下端までの反転の帯にする
        bar(scr, kRowNote - 1, kHeight - kRowNote + 1);
        label(scr, view.note.c_str(), kBandTextX, kRowNote, true);
    } else if (!view.note.empty()) {
        label(scr, view.note.c_str(), 0, kRowNote);
    }

    lv_obj_t* old = lv_screen_active();
    lv_screen_load(scr);
    if (old) lv_obj_delete(old);
}

}  // namespace kyou::ui
