#include <cstdio>

#include "display_qemu.hpp"
#include "esp_app_desc.h"
#include "kyou/hello.hpp"
#include "kyou/ui/ui.hpp"

extern "C" void app_main(void) {
    // QEMU と実機で同じファームウェア。ターゲット名はチップ名(esp32)で、QEMU かどうかは実行側が区別する。
    const esp_app_desc_t* app = esp_app_get_description();
    std::printf("%s\n", kyou::hello_message("esp32", app->version).c_str());

    // 表示: QEMU の仮想パネルがあればそれを使う。実機の OLED は phase03 Step 5
    static kyou::fw::QemuDisplay qemu;
    if (!qemu.open()) {
        std::printf("kyou-board display: none\n");
        return;
    }
    static kyou::ui::Ui ui(qemu);
    ui.show_placeholder(app->version);
    ui.refresh();
    std::printf("kyou-board display: qemu-rgb %dx%d (x%d)\n", kyou::ui::kWidth * kyou::fw::QemuDisplay::kScale,
                kyou::ui::kHeight * kyou::fw::QemuDisplay::kScale, kyou::fw::QemuDisplay::kScale);
}
