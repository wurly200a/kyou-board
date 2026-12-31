#include "gohan.hpp"

#include <algorithm>
#include <cstdio>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>

#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gohan_credentials.h"  // build/secrets/(生成物。git 管理外。ADR-0024)
#include "net.hpp"

namespace kyou::fw {

namespace {

constexpr int kIntervalS = 5 * 60;
constexpr int kRetryS = 60;
constexpr int kTimeoutMs = 15000;
constexpr std::size_t kMaxBody = 8192;  // 3 日・4 人で約 1.2 KB(phase11 Step 0)
// 実サーバとの HTTPS で測った使用量は最大 3,880 バイト(QEMU、2026-12-27)。その 2 倍以上にする
constexpr int kStack = 8192;

struct Target {
    std::string url;
    std::string authorization;
};
Target s_target;
TaskHandle_t s_task = nullptr;
std::mutex s_mutex;
std::optional<GohanResult> s_result;  // s_mutex で守る

// 応答の本文を読む。HTTP の状態を返す。つながらなければ 0
int get(const std::string& url, std::string& body) {
    esp_http_client_config_t config = {};
    config.url = url.c_str();
    config.timeout_ms = kTimeoutMs;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) return 0;
    int status = 0;
    // open / read を使うと、転送(3xx)を自動では追わない。トークンをほかの相手に送らないため、このままにする
    if (esp_http_client_set_header(client, "Authorization", s_target.authorization.c_str()) == ESP_OK &&
        esp_http_client_open(client, 0) == ESP_OK && esp_http_client_fetch_headers(client) >= 0) {
        status = esp_http_client_get_status_code(client);
        body.resize(kMaxBody);
        const int n = esp_http_client_read_response(client, body.data(), static_cast<int>(body.size()));
        body.resize(n > 0 ? n : 0);
        if (!esp_http_client_is_complete_data_received(client)) status = 0;  // 途中で切れた・大きすぎる
    }
    esp_http_client_cleanup(client);
    return status;
}

GohanResult fetch(std::chrono::year_month_day today) {
    const int64_t start = esp_timer_get_time();
    std::string body;
    const int status = get(s_target.url + meals::request_path(today), body);
    GohanResult r;
    if (status == 200) r.plan = meals::parse_plan(body, today);
    if (r.plan) {
        r.status = GohanResult::Status::Ok;
        std::printf("kyou-board gohan: fetched in %lld ms (heap min %u)\n", (esp_timer_get_time() - start) / 1000,
                    static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
    } else if (status == 401 || status == 403) {
        r.status = GohanResult::Status::Denied;
        std::printf("kyou-board gohan: failed (denied)\n");
    } else if (status == 0) {
        std::printf("kyou-board gohan: failed (no connection)\n");
    } else {
        std::printf("kyou-board gohan: failed (%s %d)\n", status == 200 ? "unreadable, http" : "http", status);
    }
    return r;
}

void gohan_task(void*) {
    for (;;) {
        const auto now = clock().now();
        if (!now) {
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }
        auto result = fetch(to_jst(*now).date);
        int wait_s = result.status == GohanResult::Status::Ok ? kIntervalS : kRetryS;
        {
            const std::lock_guard lock(s_mutex);
            s_result = std::move(result);
        }
        // 日付が変わったら、待たずに新しい 3 日分を取る
        if (const auto after = clock().now()) {
            const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(to_jst(*after).time.to_duration()).count();
            wait_s = std::min<int>(wait_s, 24 * 60 * 60 - static_cast<int>(elapsed) + 1);
        }
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(wait_s * 1000));
    }
}

}  // namespace

bool start_gohan(bool on_qemu) {
    const std::string_view url = on_qemu ? "http://10.0.2.2:8080" : KYOU_GOHAN_URL;
    // 実機は https だけ。ビルド(scripts/lib/gohan_credentials.py)でも断っている
    if (url.empty() || (!on_qemu && !url.starts_with("https://"))) {
        std::printf("kyou-board gohan: off\n");
        return false;
    }
    s_target = {std::string(url), std::string("Bearer ") + (on_qemu ? "mock-token" : KYOU_GOHAN_TOKEN)};
    // これらのライブラリは、失敗したときに接続先の名前をログに出す("couldn't get hostname for :..." など)。理由は上の行で足りる
    for (const char* tag : {"esp-tls", "esp-tls-mbedtls", "HTTP_CLIENT", "transport_base", "transport", "esp-x509-crt-bundle"})
        esp_log_level_set(tag, ESP_LOG_NONE);
    // 画面とボタンのタスク(app_main、CPU 0)を待たせないように、もう 1 つの CPU で動かす。
    // 優先度はアイドルと同じ: 1 にすると、暗号の計算が長い QEMU(約 12 秒)で、CPU 1 のアイドルが動けずウォッチドッグの警告が出た
    if (xTaskCreatePinnedToCore(gohan_task, "gohan", kStack, nullptr, tskIDLE_PRIORITY, &s_task, 1) != pdPASS) {
        std::printf("kyou-board gohan: off (no memory)\n");
        s_task = nullptr;
        return false;
    }
    std::printf("kyou-board gohan: on\n");
    return true;
}

std::optional<GohanResult> take_gohan_result() {
    const std::lock_guard lock(s_mutex);
    return std::exchange(s_result, std::nullopt);
}

void fetch_gohan_now() {
    if (s_task) xTaskNotifyGive(s_task);
}

unsigned gohan_stack_free() { return s_task ? uxTaskGetStackHighWaterMark(s_task) : 0; }

bool gohan_available(bool on_qemu) { return on_qemu || std::string_view(KYOU_GOHAN_URL).size() > 0; }

}  // namespace kyou::fw
