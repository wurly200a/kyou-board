// ゴミ出しを設定する前、期限が近いとき、期限が切れたときの画面の案(phase13 Step 0)。日付と品目は架空。 area-screen <出力先>
#include <string>

#include "display_memory.hpp"
#include "kyou/ui/ui.hpp"
#include "lvgl.h"
#include "png.hpp"
extern "C" {
extern const lv_font_t kyou_font_12;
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
void text(lv_obj_t* p, const std::string& s, int x, int y) {
    lv_obj_t* l = lv_label_create(p);
    lv_obj_set_style_text_font(l, &kyou_font_12, 0);
    lv_obj_set_style_text_color(l, lv_color_white(), 0);
    lv_label_set_text(l, s.c_str());
    lv_obj_set_pos(l, x, y);
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    kyou::host::MemoryDisplay d;
    kyou::ui::Ui ui(d);
    const struct { const char* name; std::string line[4]; } screens[] = {
        {"unset", {"4/1(木) 7:30", "ゴミの日が未設定", "－か＋で「ブラウザ", "で設定」を開く"}},
        {"soon", {"3/18(木) 7:30", "今日 可燃", "明日 なし", "4月からの分を設定"}},
        {"expired", {"4/1(木) 7:30", "ゴミの日の表が", "3/31 で終わりました", "ブラウザで設定"}},
    };
    for (const auto& c : screens) {
        lv_obj_t* s = lv_obj_create(nullptr);
        lv_obj_remove_style_all(s);
        lv_obj_set_style_bg_color(s, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
        lv_screen_load(s);
        box(s, 0, 14, 128, 1);
        for (int i = 0; i < 4; i++) text(s, c.line[i], 0, i == 0 ? 0 : 2 + 15 * i);
        ui.refresh();
        kyou::host::write_file(std::string(argv[1]) + "/" + c.name + ".png", kyou::host::encode_png(d.last, 4));
    }
}
