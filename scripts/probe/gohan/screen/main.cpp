// go-han の画面の案(phase11 Step 0)。名前と予定は架空。 gohan-screen <出力先>
#include <cstdio>
#include <string>
#include <vector>

#include "display_memory.hpp"
#include "kyou/ui/ui.hpp"
#include "lvgl.h"
#include "png.hpp"

extern "C" {
extern const lv_font_t font_l1;
}

namespace {
void box(lv_obj_t* p, int x, int y, int w, int h) {
    lv_obj_t* r = lv_obj_create(p);
    lv_obj_remove_style_all(r);
    lv_obj_set_style_bg_color(r, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, x, y);
    lv_obj_set_size(r, w, h);
}
void text(lv_obj_t* p, const std::string& s, int x, int y, bool inv = false) {
    lv_obj_t* l = lv_label_create(p);
    lv_obj_set_style_text_font(l, &font_l1, 0);
    lv_obj_set_style_text_color(l, inv ? lv_color_black() : lv_color_white(), 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_CLIP);
    lv_label_set_text(l, s.c_str());
    lv_obj_set_pos(l, x, y);
}
const char* kDay[3] = {"今日", "明日", "明後"};
// 人 × 日 × (昼、夕)。1 = なし、2 = 家、3 = 弁当
std::vector<std::string> kName = {"父", "母", "太郎", "花子"};
const int kPlan[4][3][2] = {{{3, 2}, {3, 1}, {2, 2}}, {{2, 2}, {2, 2}, {2, 2}}, {{3, 2}, {3, 2}, {1, 1}}, {{3, 1}, {3, 2}, {2, 2}}};
const char* mark(int v) { return v == 1 ? "×" : v == 2 ? "家" : "弁"; }

lv_obj_t* screen() {
    lv_obj_t* s = lv_obj_create(nullptr);
    lv_obj_remove_style_all(s);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_screen_load(s);
    return s;
}
constexpr int kX = 26, kCol = 26;
// 案 A: 3 日 × 4 人の表。1 人につき「昼・夕」の 2 字
void table(bool notice) {
    lv_obj_t* s = screen();
    for (int n = 0; n < 4; n++) text(s, kName[n], kX + n * kCol + (kName[n].size() > 3 ? 0 : 6), 0);
    box(s, 0, 14, 128, 1);
    for (int d = 0; d < 3; d++) {
        const int y = 16 + d * 16;
        if (notice && d == 2) break;
        text(s, kDay[d], 0, y);
        for (int n = 0; n < 4; n++)
            for (int m = 0; m < 2; m++) text(s, mark(kPlan[n][d][m]), kX + n * kCol + m * 12, y);
    }
    if (notice) {
        box(s, 0, 49, 128, 15);
        text(s, "明日夕 父 家→なし +1", 1, 49, true);
    }
}
// 案 B: 1 日ずつ。人ごとに名前と昼・夕
void day() {
    lv_obj_t* s = screen();
    text(s, "今日 12/27(日)", 0, 0);
    text(s, "1/3", 109, 0);
    box(s, 0, 14, 128, 1);
    for (int n = 0; n < 4; n++) {
        const int x = (n % 2) * 65, y = 18 + (n / 2) * 22;
        text(s, kName[n], x, y);
        text(s, std::string(mark(kPlan[n][0][0])) + mark(kPlan[n][0][1]), x + 32, y);
    }
}
// 案 C: 家で食べる人数だけ
void count() {
    lv_obj_t* s = screen();
    text(s, "12/27(日) 18:00", 0, 0);
    box(s, 0, 14, 128, 1);
    for (int d = 0; d < 3; d++) {
        int c[2] = {}, b = 0;
        for (int n = 0; n < 4; n++) {
            for (int m = 0; m < 2; m++) c[m] += kPlan[n][d][m] == 2;
            b += kPlan[n][d][0] == 3;
        }
        text(s, std::string(kDay[d]) + " 昼" + std::to_string(c[0]) + " 弁" + std::to_string(b) + " 夕" + std::to_string(c[1]), 0, 16 + d * 16);
    }
}
// 案 A の記号をアイコンにした案(11×11。# = 点灯)。組ごとに {なし, 家, 弁当}
using Art = std::vector<const char*>;
const Art kDot = {"", "", "", "", "", "....##", "....##"};
const Art kCross = {"", "", "..#.....#", "...#...#", "....#.#", ".....#", "....#.#", "...#...#", "..#.....#"};
const Art kDash = {"", "", "", "", "", "..#######"};
const Art kHouse = {".....#", "....#.#", "...#...#", "..#.....#", ".#.......#", "###########", ".#.......#", ".#..###..#", ".#..#.#..#", ".#..#.#..#", ".#########"};
const Art kHouseFill = {".....#", "....###", "...#####", "..#######", ".#########", "###########", "..#######", "..###.###", "..##...##", "..##...##", "..##...##"};
const Art kBowl = {"", "...#...#", "....#...#", "...#...#", "", "###########", "#.........#", ".#.......#", "..#.....#", "...#####", "...#####"};
const Art kBento = {"", "###########", "#....#....#", "#.##.#.##.#", "#.##.#.##.#", "#....######", "#.##.#....#", "#.##.#.##.#", "#....#....#", "###########"};
const Art kBentoFill = {"", "###########", "#.........#", "#....#....#", "#.........#", "###########", "##.##.##.##", "###########", "#.##.##.#.#", "###########"};
const Art kWrap = {"...#...#", "....#.#", "..##.#.##", "....###", "###########", "#...#.#...#", "#..#...#..#", "#.#.....#.#", "##.......##", "###########"};
// 弁当を包みの形にした案(wurly200a の希望。家と × は案 2 のまま)
const Art kWrapA = {".##.....##", "..##...##", "...##.##", "....###", "..#######", ".###.#.###", "####.#.####", "###.###.###", "###########", ".#########"};
const Art kWrapB = {"##.......##", "###.....###", "..###.###", "....###", "..##...##", ".#.......#", "#.........#", "#.........#", ".#.......#", "..#######"};
const Art kWrapC = {"..##...##", ".####.####", "....###", "###########", "####...####", "###.###.###", "##.#####.##", "#.#######.#", "###########", "###########"};
const Art kWrapD = {"...#####", "...#...#", ".#########", "###########", "###########", "#####.#####", "#.........#", "#####.#####", "###########", ".#########"};
// A の丸い包みに、繰り返しの模様を付けた案(水玉、市松、斜めの縞、横の縞)
const Art kWrapDots = {".##.....##", "..##...##", "...##.##", "....###", "..#######", ".##.#.#.##", "###########", "##.#.#.#.##", "###########", ".##.#.#.##"};
const Art kWrapCheck = {".##.....##", "..##...##", "...##.##", "....###", "..#######", ".##..##..#", "###..##..##", "#..##..##.#", "#..##..##.#", ".#########"};
const Art kWrapDiag = {".##.....##", "..##...##", "...##.##", "....###", "..#######", "..##.##.##", "###.##.##.#", "##.##.##.##", "#.##.##.###", ".#########"};
const Art kWrapStripe = {".##.....##", "..##...##", "...##.##", "....###", "..#######", ".#.......#", "###########", "##.......##", "###########", ".#########"};
const Art kSets[11][3] = {{kDot, kHouse, kBento}, {kCross, kHouseFill, kBentoFill}, {kDash, kBowl, kWrap},
                         {kCross, kHouseFill, kWrapA}, {kCross, kHouseFill, kWrapB}, {kCross, kHouseFill, kWrapC}, {kCross, kHouseFill, kWrapD},
                         {kCross, kHouseFill, kWrapDots}, {kCross, kHouseFill, kWrapCheck}, {kCross, kHouseFill, kWrapDiag}, {kCross, kHouseFill, kWrapStripe}};
void art(lv_obj_t* s, const Art& a, int x, int y, bool inv = false) {
    for (std::size_t r = 0; r < a.size(); r++) {
        const std::string row = a[r];
        for (std::size_t c = 0; c < row.size();) {
            std::size_t e = c;
            while (e < row.size() && row[e] == '#') e++;
            if (e > c) {
                box(s, x + int(c), y + int(r), int(e - c), 1);
                if (inv) lv_obj_set_style_bg_color(lv_obj_get_child(s, -1), lv_color_black(), 0);
            }
            c = e + 1;
        }
    }
}
void icon_table(int set) {
    lv_obj_t* s = screen();
    for (int n = 0; n < 4; n++) text(s, kName[n], kX + n * kCol + (kName[n].size() > 3 ? 0 : 6), 0);
    box(s, 0, 14, 128, 1);
    for (int d = 0; d < 3; d++) {
        text(s, kDay[d], 0, 16 + d * 16);
        for (int n = 0; n < 4; n++)
            for (int m = 0; m < 2; m++) art(s, kSets[set][kPlan[n][d][m] - 1], kX + n * kCol + m * 12, 17 + d * 16);
    }
}
// ---- phase11b Step 0: 細部の案
const Art* const kMark[4] = {nullptr, &kCross, &kHouseFill, &kWrapDiag};
struct Look {
    const char* day[3] = {"今日", "明日", "火曜"};
    bool tight = false;  // 行を 12 px に詰め、帯が出ても 3 日とも見せる(横線はなし)
    int changed = 0;     // 確認していない変更のます目の数(反転する)
};
// 変更のあった {人, 日, 昼 0・夕 1, 変更後}
const int kChange[4][4] = {{2, 1, 1, 1}, {3, 0, 1, 2}, {0, 1, 1, 2}, {0, 1, 0, 1}};
void final_table(const Look& k) {
    lv_obj_t* s = screen();
    for (int n = 0; n < 4; n++) text(s, kName[n], kX + n * kCol + (kName[n].size() > 3 ? 0 : 6), k.tight ? -1 : 0);
    if (!k.tight) box(s, 0, 14, 128, 1);
    for (int d = 0; d < 3; d++) {
        const int y = k.tight ? 12 + d * 12 : 16 + d * 16;
        text(s, k.day[d], 0, k.tight ? y - 1 : y);
        for (int n = 0; n < 4; n++)
            for (int m = 0; m < 2; m++) {
                const int x = kX + n * kCol + m * 12;
                int v = kPlan[n][d][m];
                bool inv = false;
                for (int c = 0; c < k.changed; c++)
                    if (kChange[c][0] == n && kChange[c][1] == d && kChange[c][2] == m) { v = kChange[c][3]; inv = true; }
                if (inv) box(s, x - 1, y, 13, k.tight ? 12 : 13);
                art(s, *kMark[v], x, k.tight ? y : y + 1, inv);
            }
    }
}
void band(const char* t, const char* more = "") {
    lv_obj_t* s = lv_screen_active();
    box(s, 0, 48, 128, 16);
    text(s, t, 1, 49, true);
    text(s, more, 128 - 6 * int(std::string(more).size()), 49, true);
}
// 帯の中に表と同じ記号を出す: "明日夕 太郎 [家]→[×]"
void band_icons(const char* t, int x, int from, int to, const char* more = "") {
    band(t, more);
    lv_obj_t* s = lv_screen_active();
    art(s, *kMark[from], x, 50, true);
    text(s, "→", x + 12, 49, true);
    art(s, *kMark[to], x + 24, 50, true);
}
void message(const char* a, const char* b) {
    lv_obj_t* s = screen();
    text(s, "ごはんの予定", 0, 0);
    box(s, 0, 14, 128, 1);
    text(s, a, 0, 20);
    text(s, b, 0, 36);
}
void details(auto save) {
    final_table({}); save("d1-table");
    final_table({.day = {"27日", "28月", "29火"}}); save("d2-dates");
    final_table({.changed = 2}); band("明日夕 太郎 家→×", "+1"); save("d3-band-text");
    final_table({.changed = 2}); band_icons("明日夕 太郎", 70, 2, 1, "+1"); save("d4-band-icons");
    final_table({.tight = true, .changed = 2}); band_icons("明日夕 太郎", 70, 2, 1, "+1"); save("d5-tight-band");
    final_table({.tight = true, .changed = 4}); band("食事の変更 4件"); save("d6-tight-many");
    // 名前を先頭の 1 文字にした形(wurly200a の希望。日は日にち + 曜日)
    kName = {"ち", "は", "た", "ゆ"};
    final_table({.day = {"27日", "28月", "29火"}}); save("e1-initial");
    final_table({.day = {"27日", "28月", "29火"}, .tight = true, .changed = 2}); band_icons("明日夕 た", 58, 2, 1, "+1"); save("e2-initial-band");
    message("取得しています", ""); save("d7-fetching");
    message("取得できません", "最後の取得 15:00"); save("d8-failed");
}
}  // namespace

int main(int, char** argv) {
    kyou::host::MemoryDisplay mem;
    kyou::ui::Ui ui(mem);
    auto save = [&](const char* n) {
        ui.refresh();
        kyou::host::write_file(std::string(argv[1]) + "/" + n + ".png", kyou::host::encode_png(mem.last, 4));
    };
    table(false); save("a-table");
    table(true); save("a-notice");
    icon_table(0); save("i1");
    icon_table(1); save("i2");
    icon_table(2); save("i3");
    icon_table(3); save("wa");
    icon_table(4); save("wb");
    icon_table(5); save("wc");
    icon_table(6); save("wd");
    icon_table(7); save("p1");
    icon_table(8); save("p2");
    icon_table(9); save("p3");
    icon_table(10); save("p4");
    day(); save("b-day");
    count(); save("c-count");
    details(save);
}
