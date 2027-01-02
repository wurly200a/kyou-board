#include "kyou/settings_page.hpp"

#include <memory>

#include "cJSON.h"
#include "kyou/wifi_page.hpp"

namespace kyou::settings_page {

namespace {

using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

Json parse(std::string_view json) { return Json(cJSON_ParseWithLength(json.data(), json.size()), cJSON_Delete); }

}  // namespace

std::string state_json(const features::Items& items, std::string_view wifi_name, std::size_t others) {
    const Json root(cJSON_CreateObject(), cJSON_Delete);
    cJSON* list = cJSON_AddArrayToObject(root.get(), "features");
    for (const auto& i : items) {
        cJSON* item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "id", i.id.c_str());
        cJSON_AddBoolToObject(item, "on", i.on);
        cJSON_AddItemToArray(list, item);
    }
    // 直接入れた名前は UTF-8 でないことがある。そのときは出さない
    cJSON_AddStringToObject(root.get(), "wifi", wifi::utf8_ok(wifi_name) ? std::string(wifi_name).c_str() : "");
    cJSON_AddNumberToObject(root.get(), "others", static_cast<double>(others));
    const std::unique_ptr<char, decltype(&cJSON_free)> text(cJSON_PrintUnformatted(root.get()), cJSON_free);
    return text ? text.get() : "{}";
}

std::optional<std::string> parse_login(std::string_view json) {
    const Json root = parse(json);
    const cJSON* password = cJSON_GetObjectItemCaseSensitive(root.get(), "password");
    if (!cJSON_IsString(password)) return std::nullopt;
    return password->valuestring;
}

std::optional<features::Items> parse_features(std::string_view json) {
    const Json root = parse(json);
    const cJSON* list = cJSON_GetObjectItemCaseSensitive(root.get(), "features");
    if (!cJSON_IsArray(list)) return std::nullopt;
    features::Items items;
    const cJSON* item = nullptr;
    cJSON_ArrayForEach(item, list) {
        const cJSON* id = cJSON_GetObjectItemCaseSensitive(item, "id");
        const cJSON* on = cJSON_GetObjectItemCaseSensitive(item, "on");
        if (!cJSON_IsString(id) || !cJSON_IsBool(on)) return std::nullopt;
        items.push_back({id->valuestring, cJSON_IsTrue(on) != 0});
    }
    return items;
}

std::string_view error_code(features::Error error) {
    switch (error) {
        case features::Error::None: return "";
        case features::Error::Mismatch: return "mismatch";
        case features::Error::AllOff: return "all-off";
    }
    return "";
}

}  // namespace kyou::settings_page
