#pragma once

#include "driver/i2c_master.h"
#include "esp_lcd_types.h"
#include "kyou/ui/display.hpp"

namespace kyou::fw {

// 実機の OLED(0.96" 128x64、SSD1315、I2C)。ESP-IDF の SSD1306 ドライバで動かす(ADR-0003、ADR-0013)。
// 配線は docs/hw/wiring.md: SCL = GPIO22、SDA = GPIO23
class OledDisplay : public ui::DisplaySink {
public:
    static constexpr int kSclGpio = 22;
    static constexpr int kSdaGpio = 23;

    // I2C をスキャンして応答したアドレスをログに出し、0x3C か 0x3D があれば初期化する。見つからなければ false
    bool open();
    void present(const ui::Frame& frame) override;
    void set_on(bool on) override;  // 表示を消す・点ける命令を送る。消えている間も中身は書ける
    int address() const { return addr_; }

private:
    i2c_master_bus_handle_t bus_ = nullptr;
    esp_lcd_panel_io_handle_t io_ = nullptr;
    esp_lcd_panel_handle_t panel_ = nullptr;
    int addr_ = -1;
    uint8_t pages_[ui::kWidth * ui::kHeight / 8] = {};
};

}  // namespace kyou::fw
