#include "input.hpp"

#include <cstdio>

#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kyou/input.hpp"

namespace kyou::fw {

namespace {

constexpr uart_port_t kUart = UART_NUM_0;

// 押すと Low になるボタン 1 つ(GPIO と、チャタリングの除去と、出どころ)
struct GpioButton {
    gpio_num_t gpio;
    InputSource source;
    Debouncer debouncer;

    void open() {
        const gpio_config_t io{
            .pin_bit_mask = 1ULL << gpio,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&io));
        debouncer = Debouncer(pressed());
    }
    bool pressed() const { return gpio_get_level(gpio) == 0; }
};

struct InputState {
    bool on_board = false;
    LineBuffer line;
    GpioButton buttons[3] = {{kBootGpio, InputSource::Boot, Debouncer()},
                             {kButtonGpio, InputSource::Button, Debouncer()},
                             {kButton2Gpio, InputSource::Button2, Debouncer()}};
    LedToggle* toggle = nullptr;
};

void dispatch(InputState& s, const ButtonEvent& event) {
    std::puts(input_message(event).c_str());
    s.toggle->on_event(event);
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
        if (!s.on_board) continue;
        for (auto& b : s.buttons)
            if (const auto action = b.debouncer.sample(b.pressed())) dispatch(s, {*action, b.source});
    }
}

}  // namespace

void LogLed::set(bool on) { std::puts(led_message(on).c_str()); }

void GpioLed::open() {
    const gpio_config_t io{
        .pin_bit_mask = 1ULL << kLedGpio,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));
    ESP_ERROR_CHECK(gpio_set_level(kLedGpio, 0));
}

void GpioLed::set(bool on) {
    gpio_set_level(kLedGpio, on ? 1 : 0);
    LogLed::set(on);
}

void start_input(bool on_board) {
    static InputState state;
    static LogLed log_led;
    static GpioLed gpio_led;
    state.on_board = on_board;
    // UART0 はログと同じポート。ドライバを入れても printf の出力はそのまま出る(phase05 Step 0 の調査 1)
    ESP_ERROR_CHECK(uart_driver_install(kUart, 256, 0, 0, nullptr, 0));
    Led* led = &log_led;
    if (on_board) {
        for (auto& b : state.buttons) b.open();
        gpio_led.open();
        led = &gpio_led;
    }
    static LedToggle toggle(*led);
    state.toggle = &toggle;
    xTaskCreate(input_task, "input", 3072, &state, 5, nullptr);
    if (on_board)
        std::printf("kyou-board input: ready (uart, boot, button gpio%d, button2 gpio%d; led gpio%d)\n", kButtonGpio,
                    kButton2Gpio, kLedGpio);
    else
        std::printf("kyou-board input: ready (uart)\n");
}

}  // namespace kyou::fw
