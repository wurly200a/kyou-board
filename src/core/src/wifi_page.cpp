#include "kyou/wifi_page.hpp"

#include <algorithm>
#include <memory>

#include "cJSON.h"

namespace kyou::wifi {

namespace {

using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

int level(int rssi) { return rssi >= -60 ? 3 : rssi >= -75 ? 2 : 1; }

std::string_view why(Failure f) {
    return f == Failure::Password ? "password" : f == Failure::NotFound ? "notfound" : "unknown";
}

}  // namespace

// 正しい UTF-8 か(JSON に入れるため)。長すぎる表現やサロゲートは断る
bool utf8_ok(std::string_view s) {
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 1 : c >= 0xc2 && c <= 0xdf ? 2 : (c & 0xf0) == 0xe0 ? 3 : c >= 0xf0 && c <= 0xf4 ? 4 : 0;
        if (n == 0 || i + n > s.size()) return false;
        char32_t v = n == 1 ? c : c & (0x7f >> n);
        for (int k = 1; k < n; k++) {
            const auto d = static_cast<unsigned char>(s[i + k]);
            if ((d & 0xc0) != 0x80) return false;
            v = v << 6 | (d & 0x3f);
        }
        if ((n == 3 && (v < 0x800 || (v >= 0xd800 && v <= 0xdfff))) || (n == 4 && (v < 0x10000 || v > 0x10ffff))) return false;
        i += n;
    }
    return true;
}

std::vector<Seen> tidy(std::vector<Seen> seen) {
    std::erase_if(seen, [](const Seen& s) { return s.ssid.empty() || s.ssid.find('\0') != std::string::npos || !utf8_ok(s.ssid); });
    std::stable_sort(seen.begin(), seen.end(), [](const Seen& a, const Seen& b) { return a.rssi > b.rssi; });
    std::vector<Seen> out;
    for (auto& s : seen) {
        const auto same = std::find_if(out.begin(), out.end(), [&](const Seen& o) { return o.ssid == s.ssid; });
        if (same == out.end()) out.push_back(std::move(s));
        else if (s.supported) same->supported = true;  // 同じ名前で、対応している方式のものもある
    }
    if (out.size() > kMaxSeen) out.resize(kMaxSeen);
    return out;
}

std::string state_json(const std::vector<Seen>& networks, const Settings& settings) {
    const Json root(cJSON_CreateObject(), cJSON_Delete);
    cJSON* list = cJSON_AddArrayToObject(root.get(), "networks");
    for (const auto& n : networks) {
        cJSON* item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "ssid", n.ssid.c_str());
        cJSON_AddNumberToObject(item, "level", level(n.rssi));
        cJSON_AddBoolToObject(item, "ok", n.supported);
        cJSON_AddItemToArray(list, item);
    }
    if (settings.state == Settings::State::Failed && utf8_ok(settings.ssid)) {
        cJSON* failed = cJSON_AddObjectToObject(root.get(), "failed");
        cJSON_AddStringToObject(failed, "ssid", settings.ssid.c_str());
        cJSON_AddStringToObject(failed, "why", std::string(why(settings.failure)).c_str());
    }
    const std::unique_ptr<char, decltype(&cJSON_free)> text(cJSON_PrintUnformatted(root.get()), cJSON_free);
    return text ? text.get() : "{}";
}

std::optional<Request> parse_request(std::string_view json) {
    const Json root(cJSON_ParseWithLength(json.data(), json.size()), cJSON_Delete);
    const cJSON* ssid = cJSON_GetObjectItemCaseSensitive(root.get(), "ssid");
    const cJSON* password = cJSON_GetObjectItemCaseSensitive(root.get(), "password");
    if (!cJSON_IsString(ssid) || !cJSON_IsString(password)) return std::nullopt;
    return Request{ssid->valuestring, password->valuestring};
}

std::string_view error_code(InputError error) {
    switch (error) {
        case InputError::None: return "";
        case InputError::SsidEmpty: return "ssid-empty";
        case InputError::SsidTooLong: return "ssid-too-long";
        case InputError::SsidBad: return "ssid-bad";
        case InputError::PasswordLength: return "password-length";
        case InputError::PasswordBad: return "password-bad";
    }
    return "";
}

}  // namespace kyou::wifi
