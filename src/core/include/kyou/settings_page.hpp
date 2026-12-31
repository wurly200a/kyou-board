#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "kyou/feature_settings.hpp"

// 家のネットワークから開く設定画面(src/firmware/main/pages/home.html)とやり取りする JSON(REQ-008、REQ-014。phase12b Step 4)。
//   POST /api/login    ← {"password":"..."}  → {"ok":true} と Cookie / 401 {"error":"password"} / 429 {"error":"locked"}
// ここから下は、ログインしていなければ 401 {"error":"login"}
//   GET  /api/settings → {"features":[{"id":"meals","on":true}],"wifi":"example-home"}   Wi-Fi のパスワードは返さない
//   POST /api/settings ← {"features":[...]}  → {"ok":true}(このあと再起動) / 400 {"error":"all-off"} など
//   POST /api/erase    ← {}                  → {"ok":true}(このあと、すべて消して再起動)
namespace kyou::settings_page {

std::string state_json(const features::Items& items, std::string_view wifi_name);

// JSON でない、項目がない、型が違うときは nullopt
std::optional<std::string> parse_login(std::string_view json);
std::optional<features::Items> parse_features(std::string_view json);

// "mismatch"、"all-off"。None は空
std::string_view error_code(features::Error error);

}  // namespace kyou::settings_page
