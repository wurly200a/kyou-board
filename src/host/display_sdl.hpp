#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#include "kyou/input.hpp"
#include "kyou/led.hpp"
#include "kyou/ui/display.hpp"

namespace kyou::host {

using kyou::ButtonAction;
using kyou::Led;

// SDL のウィンドウに 1bit のフレームを拡大して出す表示(REQ-101、ADR-0013)。
// LVGL の SDL ドライバは使わず、全ターゲットと同じ 1bit のフレームを受け取って描くだけにする
class SdlDisplay : public ui::DisplaySink {
public:
    // SDL を初期化してウィンドウを開く。失敗したら error() が空でない(画面のない環境など)
    explicit SdlDisplay(int scale = 4, const char* title = "kyou-board");
    ~SdlDisplay() override;
    SdlDisplay(const SdlDisplay&) = delete;
    SdlDisplay& operator=(const SdlDisplay&) = delete;

    const std::string& error() const { return error_; }
    void present(const ui::Frame& frame) override;
    void set_on(bool on) override;  // 消えている間は、ウィンドウを真っ黒にする

    // ウィンドウのイベントを処理する。閉じられたら false。
    // ← / → / Enter(本体の − / + / Enter。REQ-007)の押下・解放を、ボタンのイベント
    // (出どころ Key)として on_button に渡す(キーの自動の繰り返しは無視。phase05a)
    bool pump();
    std::function<void(const ButtonEvent&)> on_button;

    void set_title(const std::string& title);
    std::string title() const;

    // 描いた画面の画素(テスト用)。0xRRGGBB
    uint32_t pixel(int x, int y) const;

    static constexpr uint32_t kLit = 0xFFFFFF;
    static constexpr uint32_t kDark = 0x000000;

private:
    void draw();

    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::string error_;
};

// ホストの LED の代わり: ウィンドウのタイトルに状態を出す(phase05a。ログはアプリがモードの変化だけ出す。phase08b)
class TitleLed : public Led {
public:
    explicit TitleLed(SdlDisplay& display) : display_(display) {}
    void set(bool on) override;

private:
    SdlDisplay& display_;
};

}  // namespace kyou::host
