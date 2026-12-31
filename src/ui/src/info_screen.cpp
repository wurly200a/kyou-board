// 情報の画面(REQ-014。案は docs/images/mockups/phase12b/screens.png)
#include "draw.hpp"

namespace kyou::ui {

void draw_info(lv_obj_t* parent, const info::View& view) {
    label(parent, view.password.empty() ? "本体の情報" : "ブラウザで設定", 0, 0);
    bar(parent, 0, 14, kWidth, 1);
    if (!view.password.empty()) {
        const auto half = view.password.size() / 2;  // 読みやすいように 2 つに分ける
        const std::string shown = view.password.substr(0, half) + " " + view.password.substr(half);
        label(parent, "パスワード", 0, 47);
        label(parent, shown.c_str(), kWidth - static_cast<int>(shown.size()) * 6, 47);  // 半角は 6 画素。空白を入れると入りきらないので、右に寄せる
    }
    if (view.address.empty()) {
        label(parent, "Wi-Fi が切れています", 0, 17);
        label(parent, "つなぎ直しています", 0, 32);
        return;
    }
    label(parent, (view.name + ".local").c_str(), 0, 17);
    label(parent, view.address.c_str(), 0, 32);
}

}  // namespace kyou::ui
