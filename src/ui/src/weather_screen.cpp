// 天気の画面(REQ-017。案は docs/images/mockups/phase14/screens.png)。中身は core の kyou::weather::Board が作り、ここは配置と絵だけ
#include <algorithm>

#include "draw.hpp"
#include "icons.hpp"

namespace kyou::ui {

namespace {

constexpr int kFirstX = 28, kLinkX = 41, kSecondX = 53, kTempsX = 70;

void draw_row(lv_obj_t* parent, const weather::View::Row& row, int y) {
    label(parent, row.day.c_str(), 0, y);
    const auto& o = row.outlook;
    if (const auto* img = weather_image(o.first)) image(parent, img, kFirstX, y + 1);
    if (const auto* img = weather_image(o.second)) {
        const bool then = o.link == weather::Link::Then;
        label(parent, then ? "→" : "/", then ? kLinkX : kLinkX + 3, y);
        image(parent, img, kSecondX, y + 1);
    }
    // 「-10/-15」のように長いときは、降水確率と重ならないように左へ寄せる
    const int chance_x = kWidth - text_width(row.chance);
    label(parent, row.temps.c_str(), std::min(kTempsX, chance_x - 2 - text_width(row.temps)), y);
    label(parent, row.chance.c_str(), chance_x, y);
}

}  // namespace

void draw_weather(lv_obj_t* parent, const weather::View& view, bool band) {
    bar(parent, 0, 14, kWidth, 1);
    if (!view.lines[0].empty()) {
        label(parent, "天気", 0, 0);
        for (int i = 0; i < (band ? 2 : 3); i++) label(parent, view.lines[i].c_str(), 0, 17 + 15 * i);
        return;
    }
    label(parent, view.area.c_str(), 0, 0);
    label(parent, view.reported.c_str(), kWidth - text_width(view.reported), 0);
    draw_row(parent, view.rows[0], 17);
    draw_row(parent, view.rows[1], 32);
    if (!band) label(parent, view.slots.c_str(), 0, 47);
}

}  // namespace kyou::ui
