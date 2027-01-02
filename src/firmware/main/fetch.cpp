#include "fetch.hpp"

#include <algorithm>
#include <atomic>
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

using meals::Fetched;
constexpr int kTimeoutMs = 15000;
// 実サーバとの HTTPS で測った使用量は最大 3,880 バイト(go-han、QEMU、2026-12-27)。その 2 倍以上にする
constexpr int kStack = 8192;

struct Job {
    int interval_s;
    int retry_s;
    std::size_t max_body;
    bool on = false;
    std::atomic<bool> now = false;  // 待たずに取る
    std::int64_t due = 0;           // 次に取る時刻(起動からの秒)
};
Job s_gohan{5 * 60, 60, 8192};           // 3 日・4 人で約 1.2 KB(phase11 Step 0)
Job s_weather{60 * 60, 10 * 60, 12288};  // 最大 6,360 バイト(56 の予報区、冬の 1 日。phase14 Step 0)

std::string s_gohan_url, s_gohan_authorization, s_weather_url;
std::optional<weather::Area> s_area;
TaskHandle_t s_task = nullptr;
std::mutex s_mutex;
std::optional<Fetched> s_gohan_result;          // s_mutex で守る
std::optional<WeatherResult> s_weather_result;  // 同じ

// 応答の本文を読む。HTTP の状態を返す。つながらなければ 0。authorization が空なら付けない
int get(const std::string& url, const std::string& authorization, std::size_t max_body, std::string& body) {
    esp_http_client_config_t config = {};
    config.url = url.c_str();
    config.timeout_ms = kTimeoutMs;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) return 0;
    int status = 0;
    // open / read を使うと、転送(3xx)を自動では追わない。トークンをほかの相手に送らないため、このままにする
    if ((authorization.empty() || esp_http_client_set_header(client, "Authorization", authorization.c_str()) == ESP_OK) &&
        esp_http_client_open(client, 0) == ESP_OK && esp_http_client_fetch_headers(client) >= 0) {
        status = esp_http_client_get_status_code(client);
        body.resize(max_body);
        const int n = esp_http_client_read_response(client, body.data(), static_cast<int>(body.size()));
        body.resize(n > 0 ? n : 0);
        if (!esp_http_client_is_complete_data_received(client)) status = 0;  // 途中で切れた・大きすぎる
    }
    esp_http_client_cleanup(client);
    return status;
}

void log_result(const char* what, bool ok, int status, std::int64_t start) {
    if (ok)
        std::printf("kyou-board %s: fetched in %lld ms (heap min %u)\n", what, (esp_timer_get_time() - start) / 1000,
                    static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
    else if (status == 401 || status == 403) std::printf("kyou-board %s: failed (denied)\n", what);
    else if (status == 0) std::printf("kyou-board %s: failed (no connection)\n", what);
    else std::printf("kyou-board %s: failed (%s %d)\n", what, status == 200 ? "unreadable, http" : "http", status);
}

// 取って、結果を置く。取れたら true
bool fetch_gohan(std::chrono::year_month_day today) {
    const std::int64_t start = esp_timer_get_time();
    std::string body;
    const int status = get(s_gohan_url + meals::request_path(today), s_gohan_authorization, s_gohan.max_body, body);
    Fetched r;
    if (status == 200) r.plan = meals::parse_plan(body, today);
    if (r.plan) r.status = Fetched::Status::Ok;
    else if (status == 401 || status == 403) r.status = Fetched::Status::Denied;
    const bool ok = r.plan.has_value();
    log_result("gohan", ok, status, start);
    const std::lock_guard lock(s_mutex);
    s_gohan_result = std::move(r);
    return ok;
}

bool fetch_weather() {
    const std::int64_t start = esp_timer_get_time();
    std::string body;
    const int status = get(s_weather_url, "", s_weather.max_body, body);
    WeatherResult r;
    if (status == 200) r.forecast = weather::parse_forecast(body, *s_area);
    const bool ok = r.forecast.has_value();
    log_result("weather", ok, status, start);
    const std::lock_guard lock(s_mutex);
    s_weather_result = std::move(r);
    return ok;
}

std::int64_t seconds() { return esp_timer_get_time() / 1000000; }

template <class Fetch>
void run(Job& job, Fetch fetch) {
    if (!job.on || (!job.now.exchange(false) && seconds() < job.due)) return;
    job.due = seconds() + (fetch() ? job.interval_s : job.retry_s);
}

void fetch_task(void*) {
    for (;;) {
        const auto now = clock().now();
        if (!now) {
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }
        run(s_gohan, [&] { return fetch_gohan(to_jst(*now).date); });
        // 日付が変わったら、待たずに新しい 3 日分を取る
        if (const auto after = clock().now(); after && s_gohan.on) {
            const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(to_jst(*after).time.to_duration()).count();
            s_gohan.due = std::min<std::int64_t>(s_gohan.due, seconds() + 24 * 60 * 60 - elapsed + 1);
        }
        run(s_weather, fetch_weather);

        std::int64_t due = INT64_MAX;
        for (const Job* job : {&s_gohan, &s_weather})
            if (job->on) due = std::min(due, job->due);
        const auto wait = std::max<std::int64_t>(due - seconds(), 0);
        if (wait > 0) ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(wait * 1000));
    }
}

void fetch_now(Job& job) {
    if (!s_task || !job.on) return;
    job.now = true;
    xTaskNotifyGive(s_task);
}

}  // namespace

Fetching start_fetch(bool on_qemu, const FetchPlan& plan) {
    constexpr const char* kMock = "http://10.0.2.2:8080";
    s_gohan_url = on_qemu ? kMock : KYOU_GOHAN_URL;
    s_gohan_authorization = std::string("Bearer ") + (on_qemu ? "mock-token" : KYOU_GOHAN_TOKEN);
    // 実機は https だけ。ビルド(scripts/lib/gohan_credentials.py)でも断っている
    s_gohan.on = plan.gohan && !s_gohan_url.empty() && (on_qemu || s_gohan_url.starts_with("https://"));
    s_area = plan.weather;
    s_weather.on = s_area.has_value();
    if (s_area) s_weather_url = (on_qemu ? kMock : "https://www.jma.go.jp") + weather::request_path(*s_area);
    if (s_gohan.on || s_weather.on) {
        // これらのライブラリは、失敗したときに接続先の名前をログに出す("couldn't get hostname for :..." など)。理由は log_result の行で足りる
        for (const char* tag : {"esp-tls", "esp-tls-mbedtls", "HTTP_CLIENT", "transport_base", "transport", "esp-x509-crt-bundle"})
            esp_log_level_set(tag, ESP_LOG_NONE);
        // 画面とボタンのタスク(app_main、CPU 0)を待たせないように、もう 1 つの CPU で動かす。
        // 優先度はアイドルと同じ: 1 にすると、暗号の計算が長い QEMU(約 12 秒)で、CPU 1 のアイドルが動けずウォッチドッグの警告が出た
        if (xTaskCreatePinnedToCore(fetch_task, "fetch", kStack, nullptr, tskIDLE_PRIORITY, &s_task, 1) != pdPASS) {
            std::printf("kyou-board fetch: no memory\n");
            s_task = nullptr;
            s_gohan.on = s_weather.on = false;
        }
    }
    if (plan.gohan) std::printf("kyou-board gohan: %s\n", s_gohan.on ? "on" : "off");
    if (plan.weather) std::printf("kyou-board weather: %s\n", s_weather.on ? "on" : "off");
    return {s_gohan.on, s_weather.on};
}

std::optional<Fetched> take_gohan_result() {
    const std::lock_guard lock(s_mutex);
    return std::exchange(s_gohan_result, std::nullopt);
}

std::optional<WeatherResult> take_weather_result() {
    const std::lock_guard lock(s_mutex);
    return std::exchange(s_weather_result, std::nullopt);
}

void fetch_gohan_now() { fetch_now(s_gohan); }
void fetch_weather_now() { fetch_now(s_weather); }

unsigned fetch_stack_free() { return s_task ? uxTaskGetStackHighWaterMark(s_task) : 0; }

bool gohan_available(bool on_qemu) { return on_qemu || std::string_view(KYOU_GOHAN_URL).size() > 0; }

}  // namespace kyou::fw
