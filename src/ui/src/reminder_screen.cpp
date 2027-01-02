// リマインダーの画面(phase08a、「済」は 08b。案は docs/images/mockups/phase08/)と、知らせの帯(phase11a)。中身(文字列)は core の make_view・make_band が作り、ここは配置と絵だけ
#include "draw.hpp"
#include "icons.hpp"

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

}  // namespace

void label(lv_obj_t* parent, const char* text, int x, int y, bool inverted) {
    lv_obj_t* l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, &kyou_font_12, 0);
    lv_obj_set_style_text_color(l, inverted ? lv_color_black() : lv_color_white(), 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_CLIP);  // 1 行に収め、はみ出した分は切る(折り返さない)
    lv_obj_set_width(l, kWidth - x);
    lv_label_set_text(l, displayable(text).c_str());
    lv_obj_set_pos(l, x, y);
}

void image(lv_obj_t* parent, const lv_image_dsc_t* img, int x, int y) {
    if (!img) return;
    lv_obj_t* im = lv_image_create(parent);
    lv_image_set_src(im, img);
    lv_obj_set_pos(im, x, y);
}

void bar(lv_obj_t* parent, int x, int y, int w, int h) {
    lv_obj_t* r = lv_obj_create(parent);
    lv_obj_remove_style_all(r);
    lv_obj_set_style_bg_color(r, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, x, y);
    lv_obj_set_size(r, w, h);
}

namespace {

void hline(lv_obj_t* parent, int y) { bar(parent, 0, y, kWidth, 1); }

void day_row(lv_obj_t* parent, const char* day, const reminder::DayView& d, int y) {
    label(parent, day, 0, y);
    if (d.done) label(parent, "済", kDoneX, y);
    if (d.items.empty()) {
        label(parent, "なし", kItemsX, y);
        return;
    }
    const int icon_y = y + (lv_font_get_line_height(&kyou_font_12) - kIconSize) / 2;
    const bool names = d.items.size() <= 2;
    int x = kItemsX;
    for (const auto& item : d.items) {
        image(parent, icon_image(item.icon), x, icon_y);
        if (names) {
            // アイコンがなければ名前だけ(アイコンの場所は空ける)
            label(parent, item.name.c_str(), x + kIconSize + 2, y);
            x += kNameStride;
        } else {
            x += kIconStride;
        }
    }
}

// s の i バイト目が食事の絵の字なら、その値
std::optional<meals::Meal> meal_mark_at(const std::string& s, std::size_t i) {
    for (const auto m : {meals::Meal::Unknown, meals::Meal::None, meals::Meal::Home, meals::Meal::Bento})
        if (s.compare(i, 3, meals::meal_mark(m)) == 0) return m;
    return std::nullopt;
}

// 知らせの帯(REQ-009): 4 行目を下端まで反転する。どの画面でも同じ場所
void notice_band(lv_obj_t* parent, const Band& band) {
    bar(parent, 0, kRowNote - 1, kWidth, kHeight - kRowNote + 1);
    // 食事の絵の字(kyou::meals::meal_mark)のところで文を切り、絵を置く
    int x = kBandTextX;
    std::string text;
    auto flush = [&] {
        if (!text.empty()) label(parent, text.c_str(), x, kRowNote, true);
        x += text_width(text);
        text.clear();
    };
    for (std::size_t i = 0; i < band.text.size();) {
        const auto meal = meal_mark_at(band.text, i);
        if (!meal) {
            text += band.text[i++];
            continue;
        }
        flush();
        image(parent, meal_image(*meal, true), x, kRowNote + 1);
        x += kIconSize;
        i += 3;
    }
    flush();
    if (!band.more.empty()) label(parent, band.more.c_str(), kWidth - text_width(band.more), kRowNote, true);
}

void draw_reminder(lv_obj_t* scr, const reminder::View& view, bool band) {
    label(scr, view.header.c_str(), 0, kRowHeader);
    hline(scr, kLine);
    if (view.show_days) {
        day_row(scr, "今日", view.today, kRowToday);
        day_row(scr, "明日", view.tomorrow, kRowTomorrow);
    } else {
        // 1 行だけなら少し下げる。続きがあれば、今日・明日の行の位置に 2 行
        label(scr, view.message.c_str(), 0, view.message_more.empty() ? kRowToday + 4 : kRowToday);
        label(scr, view.message_more.c_str(), 0, kRowTomorrow);
    }
    if (!band && !view.note.empty()) label(scr, view.note.c_str(), 0, kRowNote);
}

}  // namespace

namespace {

// 黒い画面を新しく作り、draw で描いてから入れ替える
template <class Draw>
void replace_screen(Draw draw) {
    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    draw(scr);
    lv_obj_t* old = lv_screen_active();
    lv_screen_load(scr);
    if (old) lv_obj_delete(old);
}

}  // namespace

void Ui::show(const Screen& screen) {
    replace_screen([&](lv_obj_t* scr) {
        if (screen.reset_seconds) draw_reset(scr, *screen.reset_seconds);
        else if (screen.info) draw_info(scr, *screen.info);
        else if (screen.meals) draw_meals(scr, *screen.meals, screen.band.has_value());
        else if (screen.weather) draw_weather(scr, *screen.weather, screen.band.has_value());
        else draw_reminder(scr, screen.garbage, screen.band.has_value());
        if (screen.band && !screen.reset_seconds) notice_band(scr, *screen.band);
    });
}

void Ui::show_setup(const wifi::SetupView& view) {
    replace_screen([&](lv_obj_t* scr) { draw_setup(scr, view); });
}

}  // namespace kyou::ui
