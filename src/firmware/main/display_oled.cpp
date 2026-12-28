#include "display_oled.hpp"

#include <cstdio>

#include "esp_lcd_io_i2c.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_ssd1306.h"

namespace kyou::fw {

bool OledDisplay::open() {
    i2c_master_bus_config_t bus_cfg = {};
    bus_cfg.i2c_port = I2C_NUM_0;
    bus_cfg.sda_io_num = static_cast<gpio_num_t>(kSdaGpio);
    bus_cfg.scl_io_num = static_cast<gpio_num_t>(kSclGpio);
    bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_cfg.glitch_ignore_cnt = 7;
    // モジュール上のプルアップ抵抗の有無は不明(wiring.md)。内部プルアップも有効にしておく(弱いので 400kHz では足りない場合がある)
    bus_cfg.flags.enable_internal_pullup = 1;
    if (i2c_new_master_bus(&bus_cfg, &bus_) != ESP_OK) {
        std::printf("kyou-board oled: i2c bus init failed\n");
        return false;
    }

    // 起動ログに I2C のスキャン結果を出す(アドレスの確認。phase03 Step 0 の決定 5)
    std::printf("kyou-board i2c scan:");
    for (int a = 0x08; a < 0x78; a++) {
        if (i2c_master_probe(bus_, a, 20) == ESP_OK) {
            std::printf(" 0x%02x", a);
            if (addr_ < 0 && (a == 0x3C || a == 0x3D)) addr_ = a;
        }
    }
    std::printf("\n");
    if (addr_ < 0) return false;

    esp_lcd_panel_io_i2c_config_t io_cfg = {};
    io_cfg.dev_addr = static_cast<uint32_t>(addr_);
    io_cfg.scl_speed_hz = 400 * 1000;
    io_cfg.control_phase_bytes = 1;
    io_cfg.dc_bit_offset = 6;
    io_cfg.lcd_cmd_bits = 8;
    io_cfg.lcd_param_bits = 8;
    if (esp_lcd_new_panel_io_i2c_v2(bus_, &io_cfg, &io_) != ESP_OK) return false;

    esp_lcd_panel_ssd1306_config_t ssd_cfg = {.height = ui::kHeight};
    esp_lcd_panel_dev_config_t panel_cfg = {};
    panel_cfg.bits_per_pixel = 1;
    panel_cfg.reset_gpio_num = -1;
    panel_cfg.vendor_config = &ssd_cfg;
    if (esp_lcd_new_panel_ssd1306(io_, &panel_cfg, &panel_) != ESP_OK) return false;
    if (esp_lcd_panel_reset(panel_) != ESP_OK || esp_lcd_panel_init(panel_) != ESP_OK) return false;
    // 向き: 0.96" のモジュールの多くは、左右・上下とも反転(SEG・COM の向き)で正しく見える(推定。実機で人が確認する)
    esp_lcd_panel_mirror(panel_, true, true);
    return esp_lcd_panel_disp_on_off(panel_, true) == ESP_OK;
}

void OledDisplay::present(const ui::Frame& frame) {
    ui::to_ssd1306_pages(frame, pages_);
    esp_lcd_panel_draw_bitmap(panel_, 0, 0, ui::kWidth, ui::kHeight, pages_);
}

void OledDisplay::set_on(bool on) { esp_lcd_panel_disp_on_off(panel_, on); }

}  // namespace kyou::fw
