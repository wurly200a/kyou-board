#include <algorithm>
#include <climits>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "display_oled.hpp"
#include "display_qemu.hpp"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_system.h"
#include "fetch.hpp"
#include "home_web.hpp"
#include "input.hpp"
#include "kyou/app.hpp"
#include "net.hpp"
#include "setup_mode.hpp"
#include "watchdog.hpp"
#include "storage_nvs.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kyou/collection.hpp"
#include "kyou/feature_settings.hpp"
#include "kyou/hello.hpp"
#include "kyou/overdue.hpp"
#include "kyou/reminder.hpp"
#include "kyou/ui/ui.hpp"

// スタックの残りの最小(バイト)を、減ったときだけログに出す。sim-test が下限と比べる(U-25。phase09 Step 0 の決めること 6)
static void log_stack_free() {
    static unsigned shown_main = UINT_MAX, shown_input = UINT_MAX, shown_gohan = UINT_MAX;
    const unsigned app = uxTaskGetStackHighWaterMark(nullptr);
    const unsigned input = kyou::fw::input_stack_free();
    const unsigned gohan = kyou::fw::fetch_stack_free();  // 取得のタスク。なければ 0
    if (app == shown_main && input == shown_input && gohan == shown_gohan) return;
    shown_main = app;
    shown_input = input;
    shown_gohan = gohan;
    std::printf("kyou-board stack: free main %u input %u gohan %u\n", app, input, gohan);
}

extern "C" void app_main(void) {
    // QEMU と実機で同じファームウェア。ターゲット名はチップ名(esp32)で、QEMU かどうかは実行側が区別する。
    const esp_app_desc_t* app = esp_app_get_description();
    std::printf("%s\n", kyou::hello_message("esp32", app->version).c_str());
    kyou::fw::log_reset_reason();
    // 保存先(REQ-006): Wi-Fi も NVS を使うので、ネットワークより前に初期化する
    static kyou::fw::NvsStorage storage;
    const bool can_save = kyou::fw::init_nvs();
    // ゴミ出しの表と知らせる時刻(REQ-015)。表を保存していなければ「ゴミの日が未設定」になる
    auto garbage_settings = kyou::reminder::load_settings(can_save ? &storage : nullptr);
    for (const auto& line : garbage_settings.log) std::printf("%s\n", line.c_str());

    // 表示: QEMU の仮想パネルがあればそれ、なければ実機の OLED(phase03 Step 0 の決定 5)
    static kyou::fw::QemuDisplay qemu;
    static kyou::fw::OledDisplay oled;
    kyou::ui::DisplaySink* sink = nullptr;
    // 実機では QEMU のパネルのドライバが「qemu panel is not available」のエラーログを出す。想定どおりなので、試す間は止める
    esp_log_level_set("lcd_qemu.rgb", ESP_LOG_NONE);
    const bool on_qemu = qemu.open();
    esp_log_level_set("lcd_qemu.rgb", ESP_LOG_INFO);
    // 入力: UART のコマンドは両方、BOOT と外付けのボタン・LED は実機だけ(QEMU では GPIO に触らない。phase05a、05b)
    kyou::Led& led = kyou::fw::start_input(!on_qemu);
    // ネットワークと時刻: QEMU は open_eth と手元の SNTP サーバ、実機は外の NTP(Wi-Fi は下の run_setup でつなぐ)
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
        // 画面がなくても、ボタンと LED の知らせは動かす
        std::printf("kyou-board display: none\n");
    }
    static kyou::ui::Ui* ui = nullptr;
    if (sink) {
        static kyou::ui::Ui sink_ui(*sink);
        ui = &sink_ui;
    }
    kyou::fw::watch_this_task();
    // Wi-Fi の初期設定(REQ-012)。設定してつながるまで、ここから戻らない。QEMU では UART のコマンドで始める(下のループ)
    if (!on_qemu) kyou::fw::run_setup(ui, sink, kyou::fw::SetupTarget::Board);
    // 情報の画面と、家のネットワークでの名前(REQ-014)
    const std::string name = kyou::fw::device_name(!on_qemu);
    kyou::fw::start_name(name);
    static kyou::info::Board info(name);
    // 有効な機能と画面の並び(REQ-008)。何も設定していなければ、go-han があればふだんの画面にし、次がゴミ出し
    kyou::features::Items known{{"garbage", true}};
    if (kyou::fw::gohan_available(on_qemu)) known.insert(known.begin(), {"meals", true});
    // 天気(REQ-017)。地域を選ぶページ(phase14 Step 5)ができるまでは、地域が保存してあるときだけ使える。製品では保存する手段がない
    const auto read = [&](std::string_view key) { return can_save ? storage.read(key) : std::nullopt; };
    const auto area_text = read(kyou::weather::kAreaKey), rain_text = read(kyou::weather::kRainKey);
    const auto area = area_text ? kyou::weather::decode_area(*area_text) : std::nullopt;
    if (area) known.push_back({"weather", true});
    const auto chosen = kyou::features::arrange(kyou::features::load(can_save ? &storage : nullptr), known);
    std::printf("kyou-board features: %s\n", kyou::features::encode(chosen).c_str());
    // 家のネットワークから開く設定画面(REQ-014)
    {
        auto access = kyou::fw::home_access(!on_qemu);
        if (kyou::fw::start_home_web({can_save ? &storage : nullptr, access.storage, known, access.password, std::move(access.wifi_name)}))
            info.set_password(std::move(access.password));
    }
    // go-han の予定(REQ-010)と天気予報(REQ-017)の取得。無効にしてあれば、取得もしない
    const auto chosen_on = [&](const char* id) { return std::find(chosen.begin(), chosen.end(), kyou::features::Item{id, true}) != chosen.end(); };
    const auto fetching = kyou::fw::start_fetch(on_qemu, {chosen_on("meals"), chosen_on("weather") ? area : std::nullopt});
    const bool gohan = fetching.gohan;
    // アプリのループ(phase08a Step 0 の決めること 2、08b の決めること 4): 250 ms ごとに画面の中身を作り、変わったときだけ描く。
    // 待つ間にボタンのイベントが来たら、すぐ「済み」の状態を変えて描き直す。LVGL と LED はこのタスク(app_main)だけから触る
    static kyou::reminder::Garbage garbage(std::move(garbage_settings.settings), can_save ? &storage : nullptr);
    if (can_save) std::printf("%s\n", garbage.storage_log().c_str());
    static kyou::meals::Board meals(can_save && gohan ? &storage : nullptr);
    if (can_save && gohan) std::printf("%s\n", meals.storage_log().c_str());
    static kyou::weather::Board weather(area, (rain_text ? kyou::weather::decode_rain(*rain_text) : std::nullopt).value_or(kyou::weather::RainRule{}),
                                        can_save ? &storage : nullptr);
    std::vector<kyou::Feature*> features;
    for (const auto& item : chosen) {
        if (item.id == "garbage" && item.on) features.push_back(&garbage);
        if (item.id == "meals" && gohan) features.push_back(&meals);
        if (item.id == "weather" && fetching.weather) features.push_back(&weather);
    }
    static kyou::App app_loop(std::move(features), led, &info);
    // − と + の長押しで、Wi-Fi の設定と本体のパスワードを消す(REQ-013)
    app_loop.enable_reset();
    auto update = [sink](bool advance) {
        info.set_address(kyou::fw::ip_address());
        const auto u = app_loop.update(kyou::fw::clock().now(), advance);
        if (u.redraw && ui) {
            ui->show(*u.redraw);
            ui->refresh();
        }
        if (u.screen_on && sink) sink->set_on(*u.screen_on);
        if (!u.log.empty()) std::printf("%s\n", u.log.c_str());
        if (u.reset) {
            std::printf("kyou-board wifi: %s, restarting\n", kyou::fw::erase_wifi_nvs() ? "erased" : "not erased");
            std::fflush(stdout);
            esp_restart();
        }
    };
    const TickType_t period = pdMS_TO_TICKS(kyou::App::kTickMs);
    TickType_t next = xTaskGetTickCount();
    // 取得のタスクは、計算が長いので見張り(TWDT)に入れない。結果(成功も失敗も。go-han はふだん 5 分か 1 分ごと、
    // 天気は 1 時間か 10 分ごと)が、go-han は 15 分、天気は 3 時間届かなければ、固まったとみなして再起動する(phase11c Step 0 の決めること 2)
    kyou::Overdue gohan_overdue(15 * 60 * 1000 / kyou::App::kTickMs), weather_overdue(3 * 60 * 60 * 1000 / kyou::App::kTickMs);
    for (;;) {
        kyou::fw::feed_watchdog();
        if (kyou::fw::hang_requested())
            for (;;) vTaskDelay(portMAX_DELAY);
        const TickType_t now = xTaskGetTickCount();
        const TickType_t wait = static_cast<int32_t>(next - now) > 0 ? next - now : 0;
        kyou::ButtonEvent event;
        if (kyou::fw::next_event(event, wait)) {
            const auto log = app_loop.on_event(event, kyou::fw::clock().now());
            if (!log.empty()) std::printf("%s\n", log.c_str());
            update(false);
            continue;
        }
        if (auto fetched = kyou::fw::take_gohan_result()) {
            gohan_overdue.arrived();
            if (const auto t = kyou::fw::clock().now()) meals.receive(std::move(*fetched), *t);
        }
        if (auto fetched = kyou::fw::take_weather_result()) {
            weather_overdue.arrived();
            weather.receive(std::move(fetched->forecast));
        }
        if (weather_overdue.tick(fetching.weather && kyou::fw::clock().now())) {
            std::printf("kyou-board weather: no result for 3 hours, restarting\n");
            std::fflush(stdout);
            esp_restart();
        }
        if (gohan_overdue.tick(gohan && kyou::fw::clock().now())) {
            std::printf("kyou-board gohan: no result for 15 minutes, restarting\n");
            std::fflush(stdout);
            esp_restart();
        }
        if (const auto request = kyou::fw::take_web_request(); request != kyou::fw::WebRequest::None) {
            vTaskDelay(pdMS_TO_TICKS(1000));  // 応答がページに届くのを待つ
            if (request == kyou::fw::WebRequest::EraseAll) {
                const bool data = kyou::fw::erase_nvs(), wifi = kyou::fw::erase_wifi_nvs();
                std::printf("kyou-board storage: everything %s\n", data && wifi ? "erased" : "not erased");
            }
            std::printf("kyou-board web: restarting\n");
            std::fflush(stdout);
            esp_restart();
        }
        if (kyou::fw::take_screen_off_request()) app_loop.expire_screen();
        if (const auto command = kyou::fw::take_setup_command();
            command == kyou::fw::SetupCommand::Start || command == kyou::fw::SetupCommand::Offline) {
            kyou::fw::stop_home_web();
            kyou::fw::run_setup(ui, sink, command == kyou::fw::SetupCommand::Offline ? kyou::fw::SetupTarget::QemuOffline
                                                                                    : kyou::fw::SetupTarget::Qemu);
            app_loop.redraw();
            next = xTaskGetTickCount();
        }
        update(true);
        log_stack_free();
        next += period;
    }
}
