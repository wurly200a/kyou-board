#include "setup_mode.hpp"

#include <array>
#include <cstdio>

#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "input.hpp"
#include "kyou/setup_screens.hpp"
#include "net.hpp"
#include "setup_web.hpp"
#include "storage_nvs.hpp"
#include "watchdog.hpp"

namespace kyou::fw {

namespace {

constexpr int kTickMs = 1000 / wifi::SetupScreens::kTicksPerSecond;

[[noreturn]] void restart(const char* why, int wait_ms = 0) {
    std::printf("kyou-board wifi: %s, restarting (main stack free %u)\n", why, uxTaskGetStackHighWaterMark(nullptr));
    std::fflush(stdout);
    vTaskDelay(pdMS_TO_TICKS(wait_ms));
    esp_restart();
}

// QEMU のスナップショットと照合できるように、いつも同じ「乱数」にする。架空のパスワード k7m2x9pf3w になる
std::uint32_t fixed_random() {
    static constexpr std::array<std::uint32_t, wifi::kDevicePasswordLength> kValues = {9, 28, 10, 23, 20, 30, 12, 5, 24, 19};
    static std::size_t i = 0;
    return kValues[i++ % kValues.size()] << 27;
}

}  // namespace

void run_setup_on_qemu(ui::Ui* ui, ui::DisplaySink* sink, bool offline) {
    static NvsStorage storage(kWifiPartition);
    static wifi::SetupFlow flow(init_wifi_nvs() ? &storage : nullptr);
    using State = wifi::Settings::State;
    const State state = flow.settings().state;
    std::printf("kyou-board wifi: state %s\n", wifi::state_name(state));
    if (state == State::Confirmed) return;

    wifi::SetupScreens screens(flow.settings(), wifi::ap_name(0x7f, 0x3a), flow.device_password(fixed_random));
    const bool trying = state == State::Trying;
    if (offline) flow.note_failure(wifi::Failure::Password);
    // 始めたあと、flow に触るのは Web サーバのタスクだけ。確認中は Web サーバを出さないので、このタスクが触る。一覧は架空
    if (!trying) start_setup_web(flow, {{"guest", -80, false}, {"example-home", -50, true}, {"例のWi-Fi", -70, true}});

    const TickType_t period = pdMS_TO_TICKS(kTickMs);
    TickType_t next = xTaskGetTickCount();
    for (int ticks = 0;;) {
        feed_watchdog();
        const TickType_t now = xTaskGetTickCount();
        ButtonEvent event;
        const bool pressed = next_event(event, static_cast<int32_t>(next - now) > 0 ? next - now : 0);
        if (pressed) {
            screens.on_event(event);
        } else {
            next += period;
            ticks++;
            if (take_setup_command() == SetupCommand::Joined) screens.set_joined(true);
        }
        const auto u = screens.update(!pressed);
        if (u.redraw && ui) {
            ui->show_setup(*u.redraw);
            ui->refresh();
        }
        if (u.screen_on && sink) sink->set_on(*u.screen_on);
        if (!u.log.empty()) std::printf("%s\n", u.log.c_str());
        if (pressed) continue;

        if (!trying) {
            if (setup_saved()) restart("saved", 1000);  // 応答がページに届くのを待つ
            continue;
        }
        if (!offline && has_ip()) {
            flow.connected();
            std::printf("kyou-board wifi: confirmed\n");
            break;
        }
        const bool second = offline || ticks % wifi::SetupScreens::kTicksPerSecond == 0;
        if (second && flow.tick_second()) restart("not connected");
    }
    if (sink) sink->set_on(true);
}

}  // namespace kyou::fw
