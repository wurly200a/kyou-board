// 天気の画面と、QR コードでログインする画面の案(phase14 Step 0)。値はすべて架空。 weather-screen <出力先>
#include <array>
#include <string>

#include "display_memory.hpp"
#include "kyou/ui/ui.hpp"
#include "lvgl.h"
#include "png.hpp"
extern "C" {
extern const lv_font_t kyou_font_12;
}

namespace {
void box(lv_obj_t* p, int x, int y, int w, int h, bool on = true) {
    lv_obj_t* r = lv_obj_create(p);
    lv_obj_remove_style_all(r);
    lv_obj_set_style_bg_color(r, on ? lv_color_white() : lv_color_black(), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, x, y);
    lv_obj_set_size(r, w, h);
}
void text(lv_obj_t* p, const std::string& s, int x, int y, bool inverted = false) {
    lv_obj_t* l = lv_label_create(p);
    lv_obj_set_style_text_font(l, &kyou_font_12, 0);
    lv_obj_set_style_text_color(l, inverted ? lv_color_black() : lv_color_white(), 0);
    lv_label_set_text(l, s.c_str());
    lv_obj_set_pos(l, x, y);
}
using Art = std::array<const char*, 12>;
constexpr Art kSun = {".....#......", ".#...#...#..", "..#.....#...", "....###.....", "...#####....", "##.#####.##.",
                      "...#####....", "....###.....", "..#.....#...", ".#...#...#..", ".....#......", "............"};
constexpr Art kCloud = {"............", "............", "....###.....", "...#...#....", "..#.....##..", ".##.......#.",
                        "#..........#", "#..........#", "#..........#", ".##########.", "............", "............"};
constexpr Art kRain = {".....#......", "...#####....", "..#######...", ".#########..", "###########.", ".....#......",
                       ".....#......", ".....#......", ".....#......", "...#.#......", "...###......", "............"};
constexpr Art kSnow = {".....#......", "...#.#.#....", "....###.....", ".#...#...#..", "..#.###.#...", "###########.",
                       "..#.###.#...", ".#...#...#..", "....###.....", "...#.#.#....", ".....#......", "............"};
void art(lv_obj_t* p, const Art& a, int x, int y) {
    for (int r = 0; r < 12; r++)
        for (int c = 0; c < 12; c++)
            if (a[r][c] == '#') box(p, x + c, y + r, 1, 1);
}
struct Day {
    const char* name;
    const Art *first, *second;
    const char *join, *temps, *rain;
};
void day(lv_obj_t* s, const Day& d, int y) {
    text(s, d.name, 0, y);
    art(s, *d.first, 28, y + 1);
    if (d.second) {
        text(s, d.join, d.join[0] == 47 ? 44 : 41, y);
        art(s, *d.second, 53, y + 1);
    }
    text(s, d.temps, 70, y);
    const std::string rain = d.rain;
    text(s, rain, 128 - 6 * static_cast<int>(rain.size()), y);
}
lv_obj_t* blank() {
    lv_obj_t* s = lv_obj_create(nullptr);
    lv_obj_remove_style_all(s);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_screen_load(s);
    return s;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    kyou::host::MemoryDisplay d;
    kyou::ui::Ui ui(d);
    const auto save = [&](const char* name) {
        ui.refresh();
        kyou::host::write_file(std::string(argv[1]) + "/" + name + ".png", kyou::host::encode_png(d.last, 4));
    };
    const Day today{"今日", &kCloud, &kRain, "→", "18/12", "60%"}, tomorrow{"明日", &kSun, &kCloud, "/", "21/11", "10%"};
    const Day snow{"明日", &kCloud, &kSnow, "/", " 3/-2", "70%"};
    const auto frame = [&](const char* head) {
        lv_obj_t* s = blank();
        text(s, head, 0, 0);
        text(s, "5時発表", 128 - 42, 0);
        box(s, 0, 14, 128, 1);
        return s;
    };
    lv_obj_t* s = frame("東京地方");
    day(s, today, 17), day(s, tomorrow, 32);
    text(s, "雨 -- 10 60 50%", 0, 47);
    save("weather");

    s = frame("東京地方");
    day(s, today, 17), day(s, snow, 32);
    box(s, 0, 46, 128, 18);
    text(s, "今日 雨 12-18時 60%", 1, 48, true);
    save("rain");

    const struct { const char* name; std::string line[4]; } plain[] = {
        {"stale", {"天気", "天気を取れません", "つなぎ直しています", ""}},
        {"unset", {"天気", "地域が未設定", "－か＋で「ブラウザ", "で設定」を開く"}},
    };
    for (const auto& c : plain) {
        s = blank();
        box(s, 0, 14, 128, 1);
        for (int i = 0; i < 4; i++) text(s, c.line[i], 0, i == 0 ? 0 : 2 + 15 * i);
        save(c.name);
    }

    s = blank();
    lv_obj_t* code = lv_qrcode_create(s);
    lv_qrcode_set_size(code, 64);
    lv_qrcode_set_dark_color(code, lv_color_black());
    lv_qrcode_set_light_color(code, lv_color_white());
    const std::string url = "http://kyou-7f3a.local/#k7m2x9pf3w";
    lv_qrcode_update(code, url.data(), url.size());
    lv_obj_set_pos(code, 0, 0);
    text(s, "スマホで", 68, 0);
    text(s, "設定を開く", 68, 15);
    text(s, "Enter で", 68, 34);
    text(s, "文字を表示", 68, 49);
    save("login-qr");
}
