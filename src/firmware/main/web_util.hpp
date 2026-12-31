#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "esp_http_server.h"

// 初期設定のページ(setup_web)と設定画面(home_web)で共通の部品
namespace kyou::fw {

std::string header(httpd_req_t* r, const char* name);  // なければ空
esp_err_t reply(httpd_req_t* r, const char* status, const std::string& json);
esp_err_t refuse(httpd_req_t* r, const char* status, std::string_view error);  // {"error":"..."}
esp_err_t send_page(httpd_req_t* r, const char* start, const char* end);

// 書き込みの要求の本文を受け取る。JSON でないもの(フォームの送信も)、別のサイトのページからのもの、大きすぎるもの、入れ子の深いものは断る。
// 断った・途中で切れたときは nullopt で、result をハンドラから返す
std::optional<std::string> json_body(httpd_req_t* r, esp_err_t& result, std::size_t max = 1024);

}  // namespace kyou::fw
