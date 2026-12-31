#include "web_util.hpp"

#include <array>

#include "kyou/json_depth.hpp"

namespace kyou::fw {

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

esp_err_t send_page(httpd_req_t* r, const char* start, const char* end) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_send(r, start, end - start);
}

std::optional<std::string> json_body(httpd_req_t* r, esp_err_t& result, std::size_t max) {
    auto no = [&](const char* status, const char* error) {
        result = refuse(r, status, error);
        return std::nullopt;
    };
    if (header(r, "Content-Type") != "application/json") return no("415 Unsupported Media Type", "type");
    // ヘッダが長すぎて読めないときも、比べる相手と違うものになるので断る
    if (httpd_req_get_hdr_value_len(r, "Origin") > 0 && header(r, "Origin") != "http://" + header(r, "Host"))
        return no("403 Forbidden", "origin");
    if (r->content_len > max) return no("413 Content Too Large", "size");
    std::string body(r->content_len, '\0');
    for (std::size_t got = 0; got < body.size();) {
        const int n = httpd_req_recv(r, body.data() + got, body.size() - got);
        if (n <= 0) {
            result = ESP_FAIL;  // 途中で切れた。接続を閉じる
            return std::nullopt;
        }
        got += n;
    }
    if (!shallow_json(body)) return no("400 Bad Request", "json");
    return body;
}

}  // namespace kyou::fw
