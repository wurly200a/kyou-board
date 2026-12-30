#include "setup_web.hpp"

#include <array>
#include <atomic>
#include <cstdio>
#include <string>

#include "esp_http_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern const char kPageStart[] asm("_binary_wifi_html_start");
extern const char kPageEnd[] asm("_binary_wifi_html_end");

namespace kyou::fw {

namespace {

constexpr std::size_t kMaxBody = 1024;

wifi::SetupFlow* s_flow = nullptr;
std::vector<wifi::Seen> s_networks;
std::atomic<bool> s_saved{false};

std::string header(httpd_req_t* r, const char* name) {
    std::array<char, 128> value{};
    return httpd_req_get_hdr_value_str(r, name, value.data(), value.size()) == ESP_OK ? value.data() : "";
}

esp_err_t reply(httpd_req_t* r, const char* status, const std::string& json) {
    httpd_resp_set_status(r, status);
    httpd_resp_set_type(r, "application/json");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_send(r, json.data(), static_cast<ssize_t>(json.size()));
}

esp_err_t refuse(httpd_req_t* r, const char* status, std::string_view error) {
    return reply(r, status, "{\"error\":\"" + std::string(error) + "\"}");
}

esp_err_t get_page(httpd_req_t* r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_send(r, kPageStart, kPageEnd - kPageStart);
}

esp_err_t get_wifi(httpd_req_t* r) { return reply(r, "200 OK", wifi::state_json(s_networks, s_flow->settings())); }

esp_err_t post_wifi(httpd_req_t* r) {
    // 別のサイトのページからの書き込みを断る。JSON だけを受けるので、フォームの送信も通らない
    if (header(r, "Content-Type") != "application/json") return refuse(r, "415 Unsupported Media Type", "type");
    if (const auto origin = header(r, "Origin"); !origin.empty() && origin != "http://" + header(r, "Host"))
        return refuse(r, "403 Forbidden", "origin");
    if (r->content_len > kMaxBody) return refuse(r, "413 Content Too Large", "size");
    std::string body(r->content_len, '\0');
    for (std::size_t got = 0; got < body.size();) {
        const int n = httpd_req_recv(r, body.data() + got, body.size() - got);
        if (n <= 0) return ESP_FAIL;  // 途中で切れた。接続を閉じる
        got += n;
    }
    const auto request = wifi::parse_request(body);
    if (!request) return refuse(r, "400 Bad Request", "json");
    if (const auto e = wifi::check_input(request->ssid, request->password); e != wifi::InputError::None)
        return refuse(r, "400 Bad Request", wifi::error_code(e));
    if (s_flow->save(request->ssid, request->password) != wifi::SetupFlow::Saved::Ok)
        return refuse(r, "500 Internal Server Error", "storage");
    const esp_err_t sent = reply(r, "200 OK", "{\"ok\":true}");
    std::printf("kyou-board wifi: saved from the page (web stack free %u)\n", uxTaskGetStackHighWaterMark(nullptr));
    s_saved = true;
    return sent;
}

// スマートフォンは、つないだ先でどこかのページを開いてみて、違うものが返ると「ログインのページ」として自動で開く。
// 知らない場所への要求は、すべてこのページに送る。iOS は中身のない返事では開かないので、文も付ける(ESP-IDF の captive_portal の見本)
esp_err_t to_page(httpd_req_t* r, httpd_err_code_t) {
    httpd_resp_set_status(r, "302 Found");
    httpd_resp_set_hdr(r, "Location", "http://192.168.4.1/");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_sendstr(r, "kyou-board: http://192.168.4.1/");
}

}  // namespace

bool start_setup_web(wifi::SetupFlow& flow, std::vector<wifi::Seen> networks) {
    s_flow = &flow;
    s_networks = wifi::tidy(std::move(networks));
    httpd_handle_t server = nullptr;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.lru_purge_enable = true;  // 使っていない接続が残っていても、新しい接続を受ける
    config.stack_size = 6144;
    config.max_open_sockets = 5;  // 全部で 10 個(CONFIG_LWIP_MAX_SOCKETS)。Web サーバの中で 3 個、DNS で 1 個使う
    if (const esp_err_t e = httpd_start(&server, &config); e != ESP_OK) {
        std::printf("kyou-board web: not started (%s)\n", esp_err_to_name(e));
        return false;
    }
    const httpd_uri_t uris[] = {
        {.uri = "/", .method = HTTP_GET, .handler = get_page, .user_ctx = nullptr},
        {.uri = "/api/wifi", .method = HTTP_GET, .handler = get_wifi, .user_ctx = nullptr},
        {.uri = "/api/wifi", .method = HTTP_POST, .handler = post_wifi, .user_ctx = nullptr},
    };
    for (const auto& u : uris) ESP_ERROR_CHECK(httpd_register_uri_handler(server, &u));
    ESP_ERROR_CHECK(httpd_register_err_handler(server, HTTPD_404_NOT_FOUND, to_page));
    std::printf("kyou-board web: setup page ready\n");
    return true;
}

bool setup_saved() { return s_saved; }

}  // namespace kyou::fw
