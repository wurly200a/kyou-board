#include "display_qemu.hpp"

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_qemu_rgb.h"

namespace kyou::fw {

bool QemuDisplay::open() {
    const esp_lcd_rgb_qemu_config_t cfg = {
        .width = ui::kWidth * kScale,
        .height = ui::kHeight * kScale,
        .bpp = RGB_QEMU_BPP_16,
    };
    if (esp_lcd_new_rgb_qemu(&cfg, &panel_) != ESP_OK) return false;
    esp_lcd_rgb_qemu_get_frame_buffer(panel_, reinterpret_cast<void**>(&fb_));
    return fb_ != nullptr;
}

void QemuDisplay::present(const ui::Frame& frame) {
    frame_ = frame;
    draw();
}

void QemuDisplay::set_on(bool on) {
    on_ = on;
    draw();
}

void QemuDisplay::draw() {
    constexpr int w = ui::kWidth * kScale;
    for (int y = 0; y < ui::kHeight; y++)
        for (int x = 0; x < ui::kWidth; x++) {
            const uint16_t c = on_ && frame_.lit(x, y) ? 0xFFFF : 0x0000;
            for (int j = 0; j < kScale; j++)
                for (int k = 0; k < kScale; k++) fb_[(y * kScale + j) * w + x * kScale + k] = c;
        }
    // QEMU が画面を更新し終わるまで戻らない。表示のバックエンドがない(-display none)と戻らないので、
    // QEMU は -display sdl(画面がなければ SDL_VIDEODRIVER=offscreen)で動かす(phase03 Step 0 の調査 4)
    esp_lcd_rgb_qemu_refresh(panel_);
}

}  // namespace kyou::fw
