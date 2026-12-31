// 初期設定・情報・リセットの画面の案(phase12 Step 0)。名前・パスワード・アドレスは架空。 settings-screen <出力先>
#include <cstdio>
#include <string>

#include "display_memory.hpp"
#include "kyou/ui/ui.hpp"
#include "lvgl.h"
#include "png.hpp"
extern "C" {
#include "qrcodegen.h"
extern const lv_font_t kyou_font_12;
}

namespace {
void box(lv_obj_t* p, int x, int y, int w, int h, bool black = false) {
    lv_obj_t* r = lv_obj_create(p);
    lv_obj_remove_style_all(r);
    lv_obj_set_style_bg_color(r, black ? lv_color_black() : lv_color_white(), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, x, y);
    lv_obj_set_size(r, w, h);
}
void text(lv_obj_t* p, const std::string& s, int x, int y, bool inv = false) {
    lv_obj_t* l = lv_label_create(p);
    lv_obj_set_style_text_font(l, &kyou_font_12, 0);
    lv_obj_set_style_text_color(l, inv ? lv_color_black() : lv_color_white(), 0);
    lv_label_set_text(l, s.c_str());
    lv_obj_set_pos(l, x, y);
}
lv_obj_t* screen() {
    lv_obj_t* s = lv_obj_create(nullptr);
    lv_obj_remove_style_all(s);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_screen_load(s);
    return s;
}
void title(lv_obj_t* s, const std::string& t) { text(s, t, 0, 0); box(s, 0, 14, 128, 1); }
// 左に 64x64 の白地を置き、その中に 2 倍の QR コードを描く
void qr(lv_obj_t* s, const std::string& t) {
    static uint8_t code[qrcodegen_BUFFER_LEN_MAX], tmp[qrcodegen_BUFFER_LEN_MAX];
    if (!qrcodegen_encodeText(t.c_str(), tmp, code, qrcodegen_Ecc_LOW, 1, 10, qrcodegen_Mask_AUTO, true)) return;
    const int n = qrcodegen_getSize(code), k = 64 / n, o = (64 - n * k) / 2;
    std::printf("qr: %zu bytes -> %d modules x%d, margin %d px\n", t.size(), n, k, o);
    box(s, 0, 0, 64, 64);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++)
            if (qrcodegen_getModule(code, x, y)) box(s, o + x * k, o + y * k, k, k, true);
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    kyou::host::MemoryDisplay d;
    kyou::ui::Ui ui(d);
    auto save = [&](const char* name) {
        ui.refresh();
        kyou::host::write_file(std::string(argv[1]) + "/" + name + ".png", kyou::host::encode_png(d.last, 4));
    };
    const std::string ssid = "kyou-7f3a", pass = "k7m2x9pf3w";
    lv_obj_t* s = screen();
    title(s, "Wi-Fi の設定");
    text(s, "スマホをつなぐ先", 0, 17); text(s, ssid, 0, 32); text(s, "鍵 k7m2x 9pf3w", 0, 47);
    save("setup-text");
    s = screen();
    qr(s, "WIFI:T:WPA;S:" + ssid + ";P:" + pass + ";;");
    text(s, "スマホで", 68, 0); text(s, ssid, 68, 17); text(s, "k7m2x", 68, 34); text(s, "9pf3w", 68, 48);
    save("setup-qr");
    s = screen();
    title(s, "つながりました");
    text(s, "ブラウザで開く", 0, 17); text(s, "http://192.168.4.1", 0, 32);
    save("setup-open");
    s = screen();
    title(s, "Wi-Fi の確認");
    text(s, "つないでいます", 0, 17); text(s, "example-home", 0, 32); text(s, "1分ほどかかります", 0, 47);
    save("setup-connecting");
    s = screen();
    title(s, "つながりません");
    text(s, "パスワードを確かめて", 0, 17); text(s, "もう一度", 0, 32); text(s, "設定してください", 0, 47);
    save("setup-failed");
    s = screen();
    title(s, "設定・情報");
    text(s, "kyou-7f3a.local", 0, 17); text(s, "192.168.1.23", 0, 32); text(s, "鍵 k7m2x 9pf3w", 0, 47);
    save("info");
    // 知らせの帯が重なると、鍵の行が隠れる(phase12b Step 0)
    box(s, 0, 47, 128, 17); text(s, "あす もえるごみ", 1, 50, true);
    save("info-band");
    s = screen();
    title(s, "ブラウザで設定");
    text(s, "kyou-7f3a.local", 0, 17); text(s, "192.168.1.23", 0, 32); text(s, "鍵 k7m2x 9pf3w", 0, 47);
    save("info-12b");
    s = screen();
    title(s, "ブラウザで設定");
    text(s, "Wi-Fi が切れています", 0, 17); text(s, "つなぎ直しています", 0, 32); text(s, "鍵 k7m2x 9pf3w", 0, 47);
    save("info-offline");
    s = screen();
    title(s, "Wi-Fi を消します");
    text(s, "あと 3 秒", 0, 20); box(s, 0, 36, 128, 8); box(s, 52, 37, 75, 6, true); text(s, "はなすとやめます", 0, 48);
    save("reset");
}
