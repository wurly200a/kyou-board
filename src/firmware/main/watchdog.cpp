#include "watchdog.hpp"

#include <cstdio>

#include "esp_err.h"
#include "esp_system.h"
#include "esp_task_wdt.h"

namespace kyou::fw {

static const char* reset_name(esp_reset_reason_t r) {
    switch (r) {
        case ESP_RST_POWERON: return "power on";
        case ESP_RST_SW: return "restart";
        case ESP_RST_PANIC: return "panic";
        case ESP_RST_TASK_WDT: return "watchdog";
        case ESP_RST_INT_WDT:
        case ESP_RST_WDT: return "hardware watchdog";
        case ESP_RST_BROWNOUT: return "brownout";
        default: return "other";
    }
}

void log_reset_reason() {
    const auto r = esp_reset_reason();
    std::printf("kyou-board reset: %s (%d)\n", reset_name(r), static_cast<int>(r));
}

void watch_this_task() { ESP_ERROR_CHECK(esp_task_wdt_add(nullptr)); }

void feed_watchdog() { esp_task_wdt_reset(); }

}  // namespace kyou::fw
