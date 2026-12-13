// phase08 Step 0 の調査用: 画面の案(今日・明日・通知・済み・未同期)を、いくつかのフォントで描いて PNG にする
//   screen-mock <出力先>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "display_memory.hpp"
#include "kyou/ui/ui.hpp"
#include "lvgl.h"
#include "png.hpp"

extern "C" {
extern const lv_font_t font_pm12;
extern const lv_font_t font_pm10;
extern const lv_font_t font_misaki8;
}

namespace {

// 12x12 のアイコン(# = 点灯)。案
const char* kFire[] = {".....#......", ".....##.....", "....###.....", "....####....", "...#####.#..", "...##.####..",
                       "..###..###..", "..##....##..", "..#..##..#..", "..#.####.#..", "...######...", "....####...."};
const char* kBottle[] = {"....####....", "....#..#....", "....####....", "....#..#....", "...#....#...", "..#......#..",
                         "..#.####.#..", "..#.#..#.#..", "..#.####.#..", "..#......#..", "..#......#..", "..########.."};
const char* kBulb[] = {"....####....", "...#....#...", "..#......#..", "..#..##..#..", "..#.#..#.#..", "...#.##.#...",
                       "....#..#....", "....####....", "....####....", "....#..#....", "....####....", ".....##....."};
const char* kBranch[] = {".........#..", "....#...#...", ".....#.#..#.", "..#...##.#..", "...#..#.#...", "....#.##....",
                         ".....##.....", ".....#......", ".....#......", "....##......", "....#.......", "...##......."};

struct Icon {
    uint8_t buf[8 + 2 * 12];  // I1: パレット 2 色(8 バイト)+ 12 行 × 2 バイト
    lv_image_dsc_t dsc;
};

void make_icon(Icon& ic, const char* const* art, bool inv = false) {
    std::memset(ic.buf, 0, sizeof ic.buf);
    // パレット: 0 = 黒(消灯)、1 = 白(点灯)
    const uint32_t pal[2] = {0xff000000, 0xffffffff};
    std::memcpy(ic.buf, pal, 8);
    for (int y = 0; y < 12; y++)
        for (int x = 0; x < 12; x++)
            if ((art[y][x] == '#') != inv) ic.buf[8 + y * 2 + x / 8] |= 0x80 >> (x % 8);
    std::memset(&ic.dsc, 0, sizeof ic.dsc);
    ic.dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    ic.dsc.header.cf = LV_COLOR_FORMAT_I1;
    ic.dsc.header.w = 12;
    ic.dsc.header.h = 12;
    ic.dsc.header.stride = 2;
    ic.dsc.data = ic.buf;
    ic.dsc.data_size = sizeof ic.buf;
}

Icon g_icons[4];
Icon g_icons_inv[4];  // 反転の帯の中で使う(点灯と消灯を入れ替えた絵)

constexpr int kRowHead = 0, kLine = 14, kRowToday = 16, kRowTomorrow = 31, kRowNote = 49;

void bar(lv_obj_t* parent, int y, int h);

lv_obj_t* label(lv_obj_t* parent, const lv_font_t* f, const char* text, int x, int y, bool inv = false) {
    lv_obj_t* l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, f, 0);
    lv_obj_set_style_text_color(l, inv ? lv_color_black() : lv_color_white(), 0);
    lv_label_set_text(l, text);
    lv_obj_set_pos(l, x, y);
    return l;
}

void icon(lv_obj_t* parent, int which, int x, int y, bool inv = false) {
    lv_obj_t* im = lv_image_create(parent);
    lv_image_set_src(im, inv ? &g_icons_inv[which].dsc : &g_icons[which].dsc);
    lv_obj_set_pos(im, x, y);
}

void bar(lv_obj_t* parent, int y, int h) {  // 反転の帯
    lv_obj_t* r = lv_obj_create(parent);
    lv_obj_remove_style_all(r);
    lv_obj_set_style_bg_color(r, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, 0, y);
    lv_obj_set_size(r, 128, h);
}

void hline(lv_obj_t* parent, int y) { bar(parent, y, 1); }

struct Item {
    int icon;
    const char* name;
};

// 1 行: 「今日」+ 品目(アイコン + 漢字 2 文字)。品目がなければ「なし」。3 品目以上はアイコンだけ。inv = 反転の帯の中
void day_row(lv_obj_t* s, const lv_font_t* f, const char* day, int y, const std::vector<Item>& items, bool done = false,
             bool inv = false) {
    if (inv) bar(s, y - 1, lv_font_get_line_height(f) + 1);
    label(s, f, day, 0, y, inv);
    int x = 30;
    const int icon_y = y + (lv_font_get_line_height(f) - 12) / 2;
    if (items.empty()) label(s, f, "なし", x, y, inv);
    const bool names = items.size() <= 2;
    for (const auto& it : items) {
        icon(s, it.icon, x, icon_y, inv);
        if (names) {
            label(s, f, it.name, x + 14, y, inv);
            x += 14 + 24 + 4;
        } else {
            x += 16;
        }
    }
    if (done) label(s, f, "済", 116, y, inv);
}

lv_obj_t* fresh() {
    lv_obj_t* s = lv_screen_active();
    lv_obj_clean(s);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0);
    return s;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string dir = argv[1];
    kyou::host::MemoryDisplay mem;
    kyou::ui::Ui ui(mem);
    make_icon(g_icons[0], kFire);
    make_icon(g_icons[1], kBottle);
    make_icon(g_icons[2], kBulb);
    make_icon(g_icons[3], kBranch);
    const char* const* arts[4] = {kFire, kBottle, kBulb, kBranch};
    for (int i = 0; i < 4; i++) make_icon(g_icons_inv[i], arts[i], true);
    const Item K{0, "可燃"}, S{1, "資源"}, F{2, "不燃"}, E{3, "枝木"};

    auto save = [&](const std::string& name) {
        ui.refresh();
        kyou::host::write_file(dir + "/" + name + ".png", kyou::host::encode_png(mem.last, 4));
        std::printf("mock: %s.png\n", name.c_str());
    };

    // 1. フォントの比べ: 同じ画面(12/16 水 15:00、今日なし、明日 資源・枝木)
    struct FontCase {
        const char* name;
        const lv_font_t* body;
        const lv_font_t* head;
    };
    const FontCase fonts[] = {{"font-pixelmplus12", &font_pm12, &font_pm12},
                              {"font-pixelmplus10", &font_pm10, &font_pm10},
                              {"font-misaki8", &font_misaki8, &font_misaki8}};
    for (const auto& fc : fonts) {
        lv_obj_t* s = fresh();
        const int lh = lv_font_get_line_height(fc.body);
        label(s, fc.head, "12/16(水) 15:00", 0, 0);
        hline(s, lv_font_get_line_height(fc.head));
        day_row(s, fc.body, "今日", lv_font_get_line_height(fc.head) + 2, {});
        day_row(s, fc.body, "明日", lv_font_get_line_height(fc.head) + 2 + lh + 1, {S, E});
        label(s, fc.head, "次の不燃 12/24(木)", 0, 64 - lv_font_get_line_height(fc.head) - 1);
        save(fc.name);
    }

    // 2. 場面ごとの案(PixelMplus 12 / 10)
    const lv_font_t* b = &font_pm12;
    const lv_font_t* h = &font_pm12;  // 10 px は漢字が潰れるので、すべて 12 px
    {   // 通知(前の晩 20:00〜): 下に反転の帯
        lv_obj_t* s = fresh();
        label(s, h, "12/16(水) 20:00", 0, kRowHead);
        hline(s, kLine);
        day_row(s, b, "今日", kRowToday, {});
        day_row(s, b, "明日", kRowTomorrow, {S, E});
        bar(s, kRowNote - 1, 64 - kRowNote + 1);
        label(s, h, "明日 資源・枝木", 2, kRowNote, true);
        save("scene-notify-evening");
    }
    {   // 通知(当日の朝 6:00〜9:00): 今日の行を反転
        lv_obj_t* s = fresh();
        label(s, h, "12/17(木) 06:30", 0, kRowHead);
        hline(s, kLine);
        day_row(s, b, "今日", kRowToday, {S, E}, false, true);
        day_row(s, b, "明日", kRowTomorrow, {K});
        label(s, h, "ボタンで「済み」", 0, kRowNote);
        save("scene-notify-morning");
    }
    {   // 済み
        lv_obj_t* s = fresh();
        label(s, h, "12/17(木) 06:45", 0, kRowHead);
        hline(s, kLine);
        day_row(s, b, "今日", kRowToday, {S, E}, true);
        day_row(s, b, "明日", kRowTomorrow, {K});
        label(s, h, "済み 取り消しは左", 0, kRowNote);
        save("scene-done");
    }
    {   // 未同期
        lv_obj_t* s = fresh();
        label(s, h, "--/--(-) --:--", 0, kRowHead);
        hline(s, kLine);
        label(s, b, "時刻を合わせています", 0, kRowToday + 4);
        label(s, h, "Wi-Fi を確かめて", 0, kRowNote);
        save("scene-unsynced");
    }
    {   // 3 品目(仮に重なった場合): アイコンだけにして、はみ出さない
        lv_obj_t* s = fresh();
        label(s, h, "12/24(木) 12:00", 0, kRowHead);
        hline(s, kLine);
        day_row(s, b, "今日", kRowToday, {S, F, K});
        day_row(s, b, "明日", kRowTomorrow, {K});
        save("scene-three-items");
    }
    return 0;
}
