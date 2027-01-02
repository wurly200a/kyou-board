#include "setup_mode.hpp"

#include <array>
#include <cstdio>

#include "esp_random.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "input.hpp"
#include "kyou/setup_screens.hpp"
#include "net.hpp"
#include "setup_dns.hpp"
#include "setup_web.hpp"
#include "storage_nvs.hpp"
#include "watchdog.hpp"

namespace kyou::fw {

namespace {

constexpr int kTickMs = 1000 / wifi::SetupScreens::kTicksPerSecond;

[[noreturn]] void restart(const char* why, int wait_ms = 0) {
    std::printf("kyou-board wifi: %s, restarting (main stack free %u, heap min %u)\n", why,
                uxTaskGetStackHighWaterMark(nullptr), static_cast<unsigned>(esp_get_minimum_free_heap_size()));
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

Storage* wifi_storage() {
    static NvsStorage storage(kWifiPartition);
    static const bool ready = init_wifi_nvs();
    return ready ? &storage : nullptr;
}

wifi::SetupFlow& setup_flow() {
    static wifi::SetupFlow flow(wifi_storage());
    return flow;
}

}  // namespace

HomeAccess home_access(bool on_board) {
    auto& flow = setup_flow();
    if (!on_board) return {flow.device_password(fixed_random), wifi_storage(), "example-home"};
    return {flow.device_password(esp_random), wifi_storage(), flow.settings().ssid};
}

void run_setup(ui::Ui* ui, ui::DisplaySink* sink, SetupTarget target) {
    auto& flow = setup_flow();
    using State = wifi::Settings::State;
    const bool on_board = target == SetupTarget::Board, offline = target == SetupTarget::QemuOffline;
    const State state = flow.settings().state;
    std::printf("kyou-board wifi: state %s\n", wifi::state_name(state));
    const bool setup = flow.needs_setup(), trying = state == State::Trying;

    std::string name, password;
    if (!setup) {
        if (on_board) connect_wifi(flow.settings().ssid, flow.settings().password);
        if (!trying) return;
    } else {
        // アクセスポイントになってから探すと、つないだ端末との通信が途切れるおそれがあるので、先に 1 回だけ探す(phase12a Step 0 の決めること 4)
        auto seen = on_board ? scan_wifi()
                             : std::vector<wifi::Seen>{{"guest", -80, false}, {"example-home", -50, true}, {"例のWi-Fi", -70, true}};
        name = device_name(on_board);
        // ハードウェアの乱数は、Wi-Fi が動いている間だけ十分なので、探したあとで作る
        password = on_board ? flow.device_password(esp_random) : flow.device_password(fixed_random);
        if (on_board) start_access_point(name, password);
        // 始めたあと、flow に触るのは Web サーバのタスクだけ。確認中は Web サーバを出さないので、このタスクが触る
        start_setup_web(flow, std::move(seen));
        start_setup_dns({192, 168, 4, 1});
    }
    wifi::SetupScreens screens(flow.settings(), name, password);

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
            if (on_board) screens.set_joined(phone_joined());
            else if (take_setup_command() == SetupCommand::Joined) screens.set_joined(true);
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
        flow.note_failure(offline ? wifi::Failure::Password : wifi_failure());
        const bool second = offline || ticks % wifi::SetupScreens::kTicksPerSecond == 0;
        if (second && flow.tick_second()) restart("not connected");
    }
    if (sink) sink->set_on(true);
}

}  // namespace kyou::fw
