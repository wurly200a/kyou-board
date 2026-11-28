#include <cstdio>

#include "esp_app_desc.h"
#include "kyou/hello.hpp"

extern "C" void app_main(void) {
    // QEMU と実機で同じファームウェア。ターゲット名はチップ名(esp32)で、QEMU かどうかは実行側が区別する。
    const esp_app_desc_t* app = esp_app_get_description();
    std::printf("%s\n", kyou::hello_message("esp32", app->version).c_str());
}
