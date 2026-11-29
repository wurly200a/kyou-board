#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "kyou/ui/display.hpp"

namespace kyou::host {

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

    // ウィンドウのイベントを処理する。閉じられたら false
    bool pump();

    // 描いた画面の画素(テスト用)。0xRRGGBB
    uint32_t pixel(int x, int y) const;

    static constexpr uint32_t kLit = 0xFFFFFF;
    static constexpr uint32_t kDark = 0x000000;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::string error_;
};

}  // namespace kyou::host
