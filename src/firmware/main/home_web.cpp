#include "home_web.hpp"

#include <array>
#include <atomic>
#include <cstdio>
#include <optional>
#include <utility>

#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kyou/garbage_page.hpp"
#include "kyou/login.hpp"
#include "kyou/settings_file.hpp"
#include "kyou/settings_page.hpp"
#include "kyou/ui/font.hpp"
#include "mbedtls/sha256.h"
#include "net.hpp"
#include "web_util.hpp"

extern const char kHomeStart[] asm("_binary_home_html_start");
extern const char kHomeEnd[] asm("_binary_home_html_end");
extern const char kGarbageStart[] asm("_binary_garbage_html_start");
extern const char kGarbageEnd[] asm("_binary_garbage_html_end");

namespace kyou::fw {

namespace {

httpd_handle_t s_server = nullptr;
HomeWeb s_config;
std::optional<Login> s_login;
std::atomic<WebRequest> s_request{WebRequest::None};

std::int64_t seconds() { return esp_timer_get_time() / 1000000; }

std::string sha256(std::string_view text) {
    std::array<unsigned char, 32> out{};
    if (mbedtls_sha256(reinterpret_cast<const unsigned char*>(text.data()), text.size(), out.data(), 0) != 0) return "";
    std::string hex;
    for (const auto b : out) {
        hex += "0123456789abcdef"[b >> 4];
        hex += "0123456789abcdef"[b & 15];
    }
    return hex;
}

// ブラウザが持っている印。なければ空
std::string token_of(httpd_req_t* r) {
    char token[40];
    std::size_t size = sizeof token;
    return httpd_req_get_cookie_val(r, "sid", token, &size) == ESP_OK ? token : "";
}

bool logged_in(httpd_req_t* r) { return s_login->valid(token_of(r)); }

// 印をブラウザに持たせる。期限は、ブラウザが受け付けるいちばん長い約 400 日。ページを開くたびに渡し直すので、使っている間は切れない。
// 応答を送るまで、cookie を残しておくこと(ヘッダは写されない)
void keep_login(httpd_req_t* r, std::string& cookie, const std::string& token) {
    cookie = "sid=" + token + "; Max-Age=34560000; HttpOnly; SameSite=Strict; Path=/";
    httpd_resp_set_hdr(r, "Set-Cookie", cookie.c_str());
}

esp_err_t login_first(httpd_req_t* r) { return refuse(r, "401 Unauthorized", "login"); }

esp_err_t get_page(httpd_req_t* r) { return send_page(r, kHomeStart, kHomeEnd); }

esp_err_t get_garbage_page(httpd_req_t* r) { return send_page(r, kGarbageStart, kGarbageEnd); }

esp_err_t post_login(httpd_req_t* r) {
    esp_err_t result = ESP_OK;
    const auto body = json_body(r, result);
    if (!body) return result;
    const auto typed = settings_page::parse_login(*body);
    if (!typed) return refuse(r, "400 Bad Request", "json");
    const auto attempt = s_login->attempt(*typed, seconds());
    if (attempt.result == Login::Result::Locked) {
        std::printf("kyou-board web: login locked\n");
        return refuse(r, "429 Too Many Requests", "locked");
    }
    if (attempt.result == Login::Result::Wrong) return refuse(r, "401 Unauthorized", "password");
    std::printf("kyou-board web: logged in\n");
    std::string cookie;
    keep_login(r, cookie, attempt.token);
    return reply(r, "200 OK", "{\"ok\":true}");
}

esp_err_t get_settings(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    std::string cookie;
    keep_login(r, cookie, token_of(r));
    return reply(r, "200 OK", settings_page::state_json(features::arrange(features::load(s_config.storage), s_config.known), s_config.wifi_name,
                                                        s_login->devices() - 1));
}

esp_err_t done(httpd_req_t* r, WebRequest request, const char* what) {
    const esp_err_t sent = reply(r, "200 OK", "{\"ok\":true}");
    std::printf("kyou-board web: %s (stack free %u)\n", what, uxTaskGetStackHighWaterMark(nullptr));
    s_request = request;
    return sent;
}

esp_err_t post_settings(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    esp_err_t result = ESP_OK;
    const auto body = json_body(r, result);
    if (!body) return result;
    const auto chosen = settings_page::parse_features(*body);
    if (!chosen) return refuse(r, "400 Bad Request", "json");
    if (const auto e = features::check(*chosen, s_config.known); e != features::Error::None)
        return refuse(r, "400 Bad Request", settings_page::error_code(e));
    const auto text = features::encode(features::merge(*chosen, features::load(s_config.storage)));
    if (!s_config.storage || !s_config.storage->write(features::kKey, text)) return refuse(r, "500 Internal Server Error", "storage");
    return done(r, WebRequest::Restart, "settings saved");
}

// 画面に出せない字は「〓」になる。フォントの表を読むだけなので、このタスクから呼んでよい
bool shows(const std::string& text) { return text.find("〓") != text.npos || ui::displayable(text).find("〓") == std::string::npos; }

std::optional<collection::Date> today() {
    const auto now = clock().now();
    return now ? std::optional(to_jst(*now).date) : std::nullopt;
}

esp_err_t get_garbage(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    std::string cookie;
    keep_login(r, cookie, token_of(r));
    const auto day = today();
    return reply(r, "200 OK", garbage_page::state_json(reminder::read_tables(s_config.storage, day), reminder::read_hours(s_config.storage), day));
}

esp_err_t post_garbage_check(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    esp_err_t result = ESP_OK;
    const auto body = json_body(r, result, garbage_page::kMaxBody);
    if (!body) return result;
    const auto table = garbage_page::parse_check(*body);
    if (!table) return refuse(r, "400 Bad Request", "json");
    const auto start = esp_timer_get_time();
    const auto json = garbage_page::check_json(collection::check_table(*table), shows);
    std::printf("kyou-board web: table checked in %d ms, %u bytes, lowest heap %u (stack free %u)\n",
                static_cast<int>((esp_timer_get_time() - start) / 1000), static_cast<unsigned>(json.size()),
                static_cast<unsigned>(esp_get_minimum_free_heap_size()), uxTaskGetStackHighWaterMark(nullptr));
    return reply(r, "200 OK", json);
}

esp_err_t post_garbage(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    esp_err_t result = ESP_OK;
    const auto body = json_body(r, result, garbage_page::kMaxBody);
    if (!body) return result;
    const auto change = garbage_page::parse_change(*body);
    if (!change) return refuse(r, "400 Bad Request", "json");
    if (const auto e = reminder::save(s_config.storage, *change); e != reminder::SaveError::None)
        return refuse(r, e == reminder::SaveError::Storage ? "500 Internal Server Error" : "400 Bad Request", garbage_page::error_code(e));
    return done(r, WebRequest::Restart, "garbage settings saved");
}

esp_err_t get_export(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    return reply(r, "200 OK", settings_file::export_json(reminder::read_tables(s_config.storage, today()), reminder::read_hours(s_config.storage),
                                                         features::arrange(features::load(s_config.storage), s_config.known)));
}

esp_err_t post_import(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    esp_err_t result = ESP_OK;
    const auto body = json_body(r, result, garbage_page::kMaxBody);
    if (!body) return result;
    const auto error = settings_file::save(s_config.storage, settings_file::parse(*body), s_config.known);
    if (!error.empty()) return refuse(r, error == "storage" ? "500 Internal Server Error" : "400 Bad Request", error);
    return done(r, WebRequest::Restart, "settings imported");
}

esp_err_t post_logout_others(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    esp_err_t result = ESP_OK;
    if (!json_body(r, result)) return result;
    if (!s_login->keep_only(token_of(r))) return refuse(r, "500 Internal Server Error", "storage");
    std::printf("kyou-board web: other devices logged out\n");
    return reply(r, "200 OK", "{\"ok\":true}");
}

esp_err_t post_erase(httpd_req_t* r) {
    if (!logged_in(r)) return login_first(r);
    esp_err_t result = ESP_OK;
    if (!json_body(r, result)) return result;
    return done(r, WebRequest::EraseAll, "erase requested");
}

}  // namespace

bool start_home_web(HomeWeb config) {
    s_config = std::move(config);
    s_login.emplace(s_config.password, esp_random, sha256, s_config.logins);
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    c.lru_purge_enable = true;  // 使っていない接続が残っていても、新しい接続を受ける
    c.stack_size = 6144;
    c.max_uri_handlers = 12;  // 既定は 8
    c.max_open_sockets = 4;  // 全部で 10 個(CONFIG_LWIP_MAX_SOCKETS)。Web サーバの中で 3 個、go-han の取得で 1 個使う
    if (const esp_err_t e = httpd_start(&s_server, &c); e != ESP_OK) {
        std::printf("kyou-board web: not started (%s)\n", esp_err_to_name(e));
        s_server = nullptr;
        return false;
    }
    const httpd_uri_t uris[] = {
        {.uri = "/", .method = HTTP_GET, .handler = get_page, .user_ctx = nullptr},
        {.uri = "/garbage", .method = HTTP_GET, .handler = get_garbage_page, .user_ctx = nullptr},
        {.uri = "/api/login", .method = HTTP_POST, .handler = post_login, .user_ctx = nullptr},
        {.uri = "/api/settings", .method = HTTP_GET, .handler = get_settings, .user_ctx = nullptr},
        {.uri = "/api/settings", .method = HTTP_POST, .handler = post_settings, .user_ctx = nullptr},
        {.uri = "/api/garbage", .method = HTTP_GET, .handler = get_garbage, .user_ctx = nullptr},
        {.uri = "/api/garbage", .method = HTTP_POST, .handler = post_garbage, .user_ctx = nullptr},
        {.uri = "/api/garbage/check", .method = HTTP_POST, .handler = post_garbage_check, .user_ctx = nullptr},
        {.uri = "/api/export", .method = HTTP_GET, .handler = get_export, .user_ctx = nullptr},
        {.uri = "/api/import", .method = HTTP_POST, .handler = post_import, .user_ctx = nullptr},
        {.uri = "/api/logout-others", .method = HTTP_POST, .handler = post_logout_others, .user_ctx = nullptr},
        {.uri = "/api/erase", .method = HTTP_POST, .handler = post_erase, .user_ctx = nullptr},
    };
    for (const auto& u : uris) ESP_ERROR_CHECK(httpd_register_uri_handler(s_server, &u));
    std::printf("kyou-board web: settings page ready\n");
    return true;
}

void stop_home_web() {
    if (s_server) httpd_stop(s_server);
    s_server = nullptr;
}

WebRequest take_web_request() { return s_request.exchange(WebRequest::None); }

}  // namespace kyou::fw
