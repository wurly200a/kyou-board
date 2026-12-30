#pragma once

#include <string_view>

#include "kyou/app.hpp"
#include "kyou/setup_screens.hpp"
#include "kyou/ui/display.hpp"

namespace kyou::ui {

// LVGL の表示(I1、128x64)を 1 つ作り、描き終わった画面を DisplaySink に渡す。
// LVGL は全体で 1 つの状態を持つので、同時に作れる Ui は 1 つだけ。
class Ui {
public:
    explicit Ui(DisplaySink& sink);
    ~Ui();
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    // 仮の画面(phase03)。3 ターゲットで同じ内容にする(ターゲット名は出さない)
    void show_placeholder(std::string_view version);

    // リマインダーの画面(phase08a。12 px の 4 行: 日付・時刻 / 今日 / 明日 / 知らせ)。中身は core の make_view が作る
    // go-han の画面が選ばれていれば、その表(phase11b)。知らせがあれば、4 行目に反転の帯を重ねる(phase11a)
    void show(const Screen& screen);

    // 初期設定の間の画面(REQ-012。phase12a)
    void show_setup(const wifi::SetupView& view);

    // 変更があれば今すぐ描いて sink に渡す
    void refresh();

private:
    struct Impl;
    Impl* impl_;
};

}  // namespace kyou::ui
