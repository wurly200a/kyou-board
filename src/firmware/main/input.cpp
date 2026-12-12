#include "input.hpp"

#include <cstdio>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kyou/input.hpp"

namespace kyou::fw {

namespace {

constexpr gpio_num_t kBootGpio = GPIO_NUM_0;
constexpr uart_port_t kUart = UART_NUM_0;

struct InputState {
    bool read_boot = false;
    LineBuffer line;
    Debouncer boot;
    LogLed led;
    LedToggle toggle{led};
};

void dispatch(InputState& s, const ButtonEvent& event) {
    std::puts(input_message(event).c_str());
    s.toggle.on_event(event);
}

void input_task(void* arg) {
    auto& s = *static_cast<InputState*>(arg);
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(Debouncer::kSamplePeriodMs));
        uint8_t buf[32];
        int n;
        while ((n = uart_read_bytes(kUart, buf, sizeof buf, 0)) > 0) {
            for (int i = 0; i < n; i++) {
                const auto line = s.line.push(static_cast<char>(buf[i]));
                if (!line) continue;
                if (const auto action = parse_button_command(*line))
                    dispatch(s, {*action, InputSource::Uart});
                else
                    std::puts(unknown_command_message(*line).c_str());
            }
        }
        if (s.read_boot)
            if (const auto action = s.boot.sample(gpio_get_level(kBootGpio) == 0))
                dispatch(s, {*action, InputSource::Boot});
    }
}

}  // namespace

void LogLed::set(bool on) { std::puts(led_message(on).c_str()); }

void start_input(bool read_boot) {
    static InputState state;
    state.read_boot = read_boot;
    // UART0 はログと同じポート。ドライバを入れても printf の出力はそのまま出る(phase05 Step 0 の調査 1)
    ESP_ERROR_CHECK(uart_driver_install(kUart, 256, 0, 0, nullptr, 0));
    if (read_boot) {
        const gpio_config_t io{
            .pin_bit_mask = 1ULL << kBootGpio,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&io));
        state.boot = Debouncer(gpio_get_level(kBootGpio) == 0);
    }
    xTaskCreate(input_task, "input", 3072, &state, 5, nullptr);
    std::printf("kyou-board input: ready (uart%s)\n", read_boot ? ", boot" : "");
}

}  // namespace kyou::fw
