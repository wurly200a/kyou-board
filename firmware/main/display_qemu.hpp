#pragma once

#include "esp_lcd_types.h"
#include "kyou/ui/display.hpp"

namespace kyou::fw {

// QEMU の仮想 RGB パネル(esp_lcd_qemu_rgb)に、1bit のフレームを RGB565 の 4 倍で出す(ADR-0003、ADR-0013)。
// 実機では open() が false を返す(ドライバが QEMU でないことを検出する)
class QemuDisplay : public ui::DisplaySink {
public:
    static constexpr int kScale = 4;
    bool open();
    void present(const ui::Frame& frame) override;

private:
    esp_lcd_panel_handle_t panel_ = nullptr;
    uint16_t* fb_ = nullptr;
};

}  // namespace kyou::fw
