#include <cstdio>

#include "display_oled.hpp"
#include "display_qemu.hpp"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "input.hpp"
#include "net.hpp"
#include "kyou/hello.hpp"
#include "kyou/ui/ui.hpp"

extern "C" void app_main(void) {
    // QEMU と実機で同じファームウェア。ターゲット名はチップ名(esp32)で、QEMU かどうかは実行側が区別する。
    const esp_app_desc_t* app = esp_app_get_description();
    std::printf("%s\n", kyou::hello_message("esp32", app->version).c_str());

    // 表示: QEMU の仮想パネルがあればそれ、なければ実機の OLED(phase03 Step 0 の決定 5)
    static kyou::fw::QemuDisplay qemu;
    static kyou::fw::OledDisplay oled;
    kyou::ui::DisplaySink* sink = nullptr;
    // 実機では QEMU のパネルのドライバが「qemu panel is not available」のエラーログを出す。想定どおりなので、試す間は止める
    esp_log_level_set("lcd_qemu.rgb", ESP_LOG_NONE);
    const bool on_qemu = qemu.open();
    esp_log_level_set("lcd_qemu.rgb", ESP_LOG_INFO);
    // 入力: UART のコマンドは両方、BOOT と外付けのボタン・LED は実機だけ(QEMU では GPIO に触らない。phase05a、05b)
    kyou::fw::start_input(!on_qemu);
    // ネットワークと時刻: QEMU は open_eth と手元の SNTP サーバ、実機は Wi-Fi(phase07 Step 4)まではネットワークなし
    kyou::fw::start_network_and_time(on_qemu);
    if (on_qemu) {
        sink = &qemu;
        std::printf("kyou-board display: qemu-rgb %dx%d (x%d)\n", kyou::ui::kWidth * kyou::fw::QemuDisplay::kScale,
                    kyou::ui::kHeight * kyou::fw::QemuDisplay::kScale, kyou::fw::QemuDisplay::kScale);
    } else if (oled.open()) {
        sink = &oled;
        std::printf("kyou-board display: oled ssd1306 i2c 0x%02x (scl=%d sda=%d)\n", oled.address(),
                    kyou::fw::OledDisplay::kSclGpio, kyou::fw::OledDisplay::kSdaGpio);
    } else {
        std::printf("kyou-board display: none\n");
        return;
    }
    static kyou::ui::Ui ui(*sink);
    ui.show_placeholder(app->version);
    ui.refresh();
}
