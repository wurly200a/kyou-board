// 初期設定の間の画面(REQ-012。案は docs/images/mockups/phase12a/screens.png)
#include "draw.hpp"

namespace kyou::ui {

namespace {

void title(lv_obj_t* parent, const char* text) {
    label(parent, text, 0, 0);
    bar(parent, 0, 14, kWidth, 1);
}

// 左に 64x64 の白地で QR コードを描く。今の長さ(37 字)なら 29 マス x 2 画素で、余白は 3 画素
void qr(lv_obj_t* parent, const std::string& text) {
    lv_obj_t* code = lv_qrcode_create(parent);
    lv_qrcode_set_size(code, kHeight);
    lv_qrcode_set_dark_color(code, lv_color_black());
    lv_qrcode_set_light_color(code, lv_color_white());
    lv_qrcode_update(code, text.data(), text.size());
    lv_obj_set_pos(code, 0, 0);
}

}  // namespace

void draw_setup(lv_obj_t* parent, const wifi::SetupView& view) {
    using Kind = wifi::SetupView::Kind;
    switch (view.kind) {
        case Kind::Join: {
            constexpr int kTextX = 68;
            const auto half = view.password.size() / 2;  // 読みやすいように 2 行に分ける
            qr(parent, wifi::qr_text(view.name, view.password));
            label(parent, "スマホで", kTextX, 0);
            label(parent, view.name.c_str(), kTextX, 17);
            label(parent, view.password.substr(0, half).c_str(), kTextX, 34);
            label(parent, view.password.substr(half).c_str(), kTextX, 48);
            break;
        }
        case Kind::Open:
            title(parent, "つながりました");
            label(parent, "ブラウザで開く", 0, 17);
            label(parent, "http://192.168.4.1", 0, 32);
            break;
        case Kind::Connecting:
            title(parent, "Wi-Fi の確認");
            label(parent, "つないでいます", 0, 17);
            label(parent, view.name.c_str(), 0, 32);
            label(parent, "1分ほどかかります", 0, 47);
            break;
        case Kind::Failed:
            title(parent, "つながりません");
            label(parent,
                  view.failure == wifi::Failure::Password   ? "パスワードを確かめて"
                  : view.failure == wifi::Failure::NotFound ? "Wi-Fiが見つかりません"
                                                            : "もう一度設定します",
                  0, 17);
            label(parent, "ボタンを押すと", 0, 32);
            label(parent, "QRコードが出ます", 0, 47);
            break;
    }
}

}  // namespace kyou::ui
