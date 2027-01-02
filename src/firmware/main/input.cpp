#include "input.hpp"

#include <atomic>
#include <cstdio>

#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "fetch.hpp"
#include "kyou/input.hpp"
#include "watchdog.hpp"

namespace kyou::fw {

namespace {

constexpr uart_port_t kUart = UART_NUM_0;
constexpr int kQueueLength = 8;
QueueHandle_t g_queue = nullptr;
TaskHandle_t g_task = nullptr;
std::atomic<bool> g_screen_off{false};
std::atomic<bool> g_hang{false};
std::atomic<SetupCommand> g_setup{SetupCommand::None};

// 押すと Low になるボタン 1 つ(GPIO と、チャタリングの除去)
struct GpioButton {
    gpio_num_t gpio;
    ButtonId id;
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
    GpioButton buttons[3] = {{kMinusGpio, ButtonId::Minus, Debouncer()},
                             {kPlusGpio, ButtonId::Plus, Debouncer()},
                             {kEnterGpio, ButtonId::Enter, Debouncer()}};
};

// ログに出してからキューに入れる。キューがいっぱいなら捨てる(ログに出す)
void dispatch(const ButtonEvent& event) {
    std::puts(input_message(event).c_str());
    if (xQueueSend(g_queue, &event, 0) != pdTRUE) std::puts("kyou-board input: queue full, event dropped");
}

void input_task(void* arg) {
    auto& s = *static_cast<InputState*>(arg);
    TickType_t last = xTaskGetTickCount();
    watch_this_task();
    for (;;) {
        feed_watchdog();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(Debouncer::kSamplePeriodMs));
        uint8_t buf[32];
        int n;
        while ((n = uart_read_bytes(kUart, buf, sizeof buf, 0)) > 0) {
            for (int i = 0; i < n; i++) {
                const auto line = s.line.push(static_cast<char>(buf[i]));
                if (!line) continue;
                if (const auto event = parse_uart_command(*line))
                    dispatch(*event);
                else if (!s.on_board && *line == "gohan fetch")  // sim-test 用。実機では受けない
                    fetch_gohan_now();
                else if (!s.on_board && *line == "weather fetch")  // 同じく sim-test 用
                    fetch_weather_now();
                else if (!s.on_board && *line == "screen off")  // 同じく sim-test 用
                    g_screen_off = true;
                else if (!s.on_board && *line == "setup start")  // 同じく sim-test 用
                    g_setup = SetupCommand::Start;
                else if (!s.on_board && *line == "setup offline")
                    g_setup = SetupCommand::Offline;
                else if (!s.on_board && *line == "setup joined")
                    g_setup = SetupCommand::Joined;
                else if (!s.on_board && *line == "hang") {  // 同じく sim-test 用
                    std::puts("kyou-board uart: hang");
                    g_hang = true;
                }
                else
                    std::puts(unknown_command_message(*line).c_str());
            }
        }
        if (!s.on_board) continue;
        for (auto& b : s.buttons)
            if (const auto action = b.debouncer.sample(b.pressed())) dispatch({*action, InputSource::Gpio, b.id});
    }
}

}  // namespace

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

void GpioLed::set(bool on) { gpio_set_level(kLedGpio, on ? 1 : 0); }

Led& start_input(bool on_board) {
    static InputState state;
    static NoLed no_led;
    static GpioLed gpio_led;
    g_queue = xQueueCreate(kQueueLength, sizeof(ButtonEvent));
    state.on_board = on_board;
    // UART0 はログと同じポート。ドライバを入れても printf の出力はそのまま出る(phase05 Step 0 の調査 1)
    ESP_ERROR_CHECK(uart_driver_install(kUart, 256, 0, 0, nullptr, 0));
    Led* led = &no_led;
    if (on_board) {
        for (auto& b : state.buttons) b.open();
        gpio_led.open();
        led = &gpio_led;
    }
    xTaskCreate(input_task, "input", 3072, &state, 5, &g_task);
    if (on_board)
        std::printf("kyou-board input: ready (uart, minus gpio%d, plus gpio%d, enter gpio%d; led gpio%d)\n", kMinusGpio,
                    kPlusGpio, kEnterGpio, kLedGpio);
    else
        std::printf("kyou-board input: ready (uart)\n");
    return *led;
}

unsigned input_stack_free() { return uxTaskGetStackHighWaterMark(g_task); }

bool take_screen_off_request() { return g_screen_off.exchange(false); }

bool hang_requested() { return g_hang; }

SetupCommand take_setup_command() { return g_setup.exchange(SetupCommand::None); }

bool next_event(ButtonEvent& event, TickType_t wait) { return xQueueReceive(g_queue, &event, wait) == pdTRUE; }

}  // namespace kyou::fw
