#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "kyou/wifi_setup.hpp"

// 初期設定のページ(src/firmware/main/pages/wifi.html)とやり取りする JSON(REQ-012。phase12a Step 2)。
//   GET  /api/wifi  → {"networks":[{"ssid":"...","level":3,"ok":true}],"failed":{"ssid":"...","why":"password"}}
//                      level: 3 = 強い、2 = ふつう、1 = 弱い。ok = 対応している方式。failed は、前につながらなかったときだけ
//   POST /api/wifi  ← {"ssid":"...","password":"..."}  → {"ok":true} か {"error":"password-length"} など
namespace kyou::wifi {

// 検索で見つかった Wi-Fi
struct Seen {
    std::string ssid;
    int rssi = 0;  // dBm
    bool supported = true;  // WPA2 / WPA3 Personal
    bool operator==(const Seen&) const = default;
};

// 一覧に出す形にする: 名前のないもの・UTF-8 でないものを除き、同じ名前は強いほうだけにし、強い順に kMaxSeen 個まで
inline constexpr std::size_t kMaxSeen = 12;
std::vector<Seen> tidy(std::vector<Seen> seen);

// 正しい UTF-8 か(JSON に入れてよいか)
bool utf8_ok(std::string_view s);

std::string state_json(const std::vector<Seen>& networks, const Settings& settings);

struct Request {
    std::string ssid;
    std::string password;
};
// JSON でない、項目がない、文字列でないときは nullopt
std::optional<Request> parse_request(std::string_view json);

// 誤りをページに伝える名前: "ssid-empty"、"ssid-too-long"、"ssid-bad"、"password-length"、"password-bad"。None は空
std::string_view error_code(InputError error);

}  // namespace kyou::wifi
