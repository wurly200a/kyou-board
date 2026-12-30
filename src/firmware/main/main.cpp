#include <climits>
#include <cstdio>
#include <utility>
#include <vector>

#include "display_oled.hpp"
#include "display_qemu.hpp"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_system.h"
#include "gohan.hpp"
#include "input.hpp"
#include "kyou/app.hpp"
#include "net.hpp"
#include "setup_web.hpp"
#include "watchdog.hpp"
#include "storage_nvs.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kyou/collection.hpp"
#include "kyou/hello.hpp"
#include "kyou/overdue.hpp"
#include "kyou/reminder.hpp"
#include "kyou/rules_data.hpp"
#include "kyou/ui/ui.hpp"

// スタックの残りの最小(バイト)を、減ったときだけログに出す。sim-test が下限と比べる(U-25。phase09 Step 0 の決めること 6)
static void log_stack_free() {
    static unsigned shown_main = UINT_MAX, shown_input = UINT_MAX, shown_gohan = UINT_MAX;
    const unsigned app = uxTaskGetStackHighWaterMark(nullptr);
    const unsigned input = kyou::fw::input_stack_free();
    const unsigned gohan = kyou::fw::gohan_stack_free();  // go-han が無効なら 0
    if (app == shown_main && input == shown_input && gohan == shown_gohan) return;
    shown_main = app;
    shown_input = input;
    shown_gohan = gohan;
    std::printf("kyou-board stack: free main %u input %u gohan %u\n", app, input, gohan);
}

// 初期設定のページ(REQ-012)。まだ QEMU の UART のコマンドでだけ動く。実機のアクセスポイントは phase12a Step 4 でつなぐ。一覧は架空
static void start_setup_web_on_qemu() {
    static bool started = false;
    if (started) return;
    started = true;
    static kyou::fw::NvsStorage storage(kyou::fw::kWifiPartition);
    static kyou::wifi::SetupFlow flow(kyou::fw::init_wifi_nvs() ? &storage : nullptr);
    std::printf("kyou-board wifi: state %s\n", kyou::wifi::state_name(flow.settings().state));
    kyou::fw::start_setup_web(flow, {{"guest", -80, false}, {"example-home", -50, true}, {"例のWi-Fi", -70, true}});
}

extern "C" void app_main(void) {
    // QEMU と実機で同じファームウェア。ターゲット名はチップ名(esp32)で、QEMU かどうかは実行側が区別する。
    const esp_app_desc_t* app = esp_app_get_description();
    std::printf("%s\n", kyou::hello_message("esp32", app->version).c_str());
    kyou::fw::log_reset_reason();
    // 収集ルール(ビルド時に埋め込んだもの。ADR-0026)
    static const auto rules = kyou::collection::parse_schedule(kyou::default_rules_text());
    for (const auto& line : kyou::collection::rules_log_lines(rules)) std::printf("%s\n", line.c_str());

    // 保存先(REQ-006): Wi-Fi も NVS を使うので、ネットワークより前に初期化する
    static kyou::fw::NvsStorage storage;
    const bool can_save = kyou::fw::init_nvs();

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
    // ネットワークと時刻: QEMU は open_eth と手元の SNTP サーバ、実機は Wi-Fi と外の NTP
    kyou::fw::start_network_and_time(on_qemu);
    // go-han の予定の取得(REQ-010)。接続先がなければ何もせず、画面と知らせも足さない
    const bool gohan = kyou::fw::start_gohan(on_qemu);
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
    // アプリのループ(phase08a Step 0 の決めること 2、08b の決めること 4): 250 ms ごとに画面の中身を作り、変わったときだけ描く。
    // 待つ間にボタンのイベントが来たら、すぐ「済み」の状態を変えて描き直す。LVGL と LED はこのタスク(app_main)だけから触る
    static kyou::reminder::Garbage garbage(rules, can_save ? &storage : nullptr);
    if (can_save) std::printf("%s\n", garbage.storage_log().c_str());
    static kyou::meals::Board meals(can_save && gohan ? &storage : nullptr);
    if (can_save && gohan) std::printf("%s\n", meals.storage_log().c_str());
    static kyou::App app_loop(garbage, led, gohan ? std::vector<kyou::Feature*>{&meals} : std::vector<kyou::Feature*>{},
                              kyou::App::Home::Others);  // go-han があれば、ふだんの画面にする
    // − と + の長押しで Wi-Fi の設定を消す(REQ-013)。実機の Wi-Fi は、まだビルド時の設定を使っていて消せないので、QEMU だけ。
    // 本体で設定できるようになる phase12a Step 4 で、実機でも受ける
    if (on_qemu) app_loop.enable_reset();
    auto update = [sink](bool advance) {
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
    // go-han の取得のタスクは、計算が長いので見張り(TWDT)に入れない。結果(成功も失敗も。ふだんは 5 分か 1 分ごと)が
    // 15 分届かなければ、固まったとみなして再起動する(phase11c Step 0 の決めること 2)
    kyou::Overdue gohan_overdue(15 * 60 * 1000 / kyou::App::kTickMs);
    kyou::fw::watch_this_task();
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
        if (gohan_overdue.tick(gohan && kyou::fw::clock().now())) {
            std::printf("kyou-board gohan: no result for 15 minutes, restarting\n");
            std::fflush(stdout);
            esp_restart();
        }
        if (kyou::fw::take_screen_off_request()) app_loop.expire_screen();
        if (kyou::fw::take_setup_web_request()) start_setup_web_on_qemu();
        if (kyou::fw::setup_saved()) {
            std::printf("kyou-board wifi: saved, restarting\n");
            std::fflush(stdout);
            vTaskDelay(pdMS_TO_TICKS(1000));  // 応答がページに届くのを待つ
            esp_restart();
        }
        update(true);
        log_stack_free();
        next += period;
    }
}
