#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace kyou::ui {

// 論理解像度(ADR-0003)。実機の OLED と同じ 128x64 の白黒
constexpr int kWidth = 128;
constexpr int kHeight = 64;
constexpr int kStride = kWidth / 8;  // 1 行のバイト数

// 1bit のフレームバッファ。行ごとに kStride バイト、各バイトの MSB が左。1 = 点灯(白)
struct Frame {
    std::array<uint8_t, kStride * kHeight> bits{};

    bool lit(int x, int y) const { return (bits[y * kStride + x / 8] >> (7 - x % 8)) & 1; }
    int lit_count() const;
};

// SSD1306 / SSD1315 の GDDRAM の形(ページ形式)に変える。8 行で 1 ページ、各ページは kWidth バイトで、
// 1 バイトが縦 8 画素(LSB が上)。out は kWidth * kHeight / 8 バイト
void to_ssd1306_pages(const Frame& frame, uint8_t* out);

// 表示の HAL(ADR-0002、ADR-0013)。ターゲットごとに実装する:
//   ホストのメモリ(テスト・スナップショット)、ホストの SDL、QEMU の仮想パネル、実機の SSD1315
class DisplaySink {
public:
    virtual ~DisplaySink() = default;
    // 画面全体が描き終わるたびに呼ばれる
    virtual void present(const Frame& frame) = 0;
    // 表示を消す(false)・点ける(true)。最初は点いている。消えている間も present は呼ばれ、
    // 点けると最後に渡された画面が出る(REQ-020)
    virtual void set_on(bool on) = 0;
};

}  // namespace kyou::ui
