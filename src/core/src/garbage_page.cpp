#include "kyou/garbage_page.hpp"

#include <memory>

#include "cJSON.h"
#include "kyou/reminder.hpp"
#include "kyou/wifi_page.hpp"

namespace kyou::garbage_page {

namespace {

using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

Json parse(std::string_view json) { return Json(cJSON_ParseWithLength(json.data(), json.size()), cJSON_Delete); }

std::string print(const cJSON* json) {
    const std::unique_ptr<char, decltype(&cJSON_free)> text(cJSON_PrintUnformatted(json), cJSON_free);
    return text ? text.get() : "{}";
}

// 正しい UTF-8 の文字列でなければ nullopt
std::optional<std::string> text_of(const cJSON* json, const char* name) {
    const cJSON* v = cJSON_GetObjectItemCaseSensitive(json, name);
    if (!cJSON_IsString(v) || !wifi::utf8_ok(v->valuestring)) return std::nullopt;
    return v->valuestring;
}

std::string hm(int minutes) {
    const auto two = [](int n) { return std::string(n < 10 ? "0" : "") + std::to_string(n); };
    return two(minutes / 60) + ":" + two(minutes % 60);
}

// 保存の形に組み立てて、同じ検査(形、30 分刻み、範囲)を通す
std::optional<reminder::Hours> parse_hours(const cJSON* json) {
    const cJSON* evening = cJSON_GetObjectItemCaseSensitive(json, "evening");
    const cJSON* morning = cJSON_GetObjectItemCaseSensitive(json, "morning");
    const cJSON* evening_on = cJSON_GetObjectItemCaseSensitive(evening, "on");
    const cJSON* morning_on = cJSON_GetObjectItemCaseSensitive(morning, "on");
    const auto from = text_of(evening, "from"), morning_from = text_of(morning, "from"), until = text_of(morning, "until");
    if (!cJSON_IsBool(evening_on) || !cJSON_IsBool(morning_on) || !from || !morning_from || !until) return std::nullopt;
    return reminder::decode_hours("v1 evening=" + *from + " morning=" + *morning_from + "-" + *until +
                                  (cJSON_IsTrue(evening_on) ? "" : " evening-off") + (cJSON_IsTrue(morning_on) ? "" : " morning-off"));
}

}  // namespace

std::string state_json(const reminder::SavedTables& tables, const reminder::Hours& hours, std::optional<collection::Date> today) {
    const Json root(cJSON_CreateObject(), cJSON_Delete);
    cJSON_AddStringToObject(root.get(), "today", today ? reminder::iso_date(*today).c_str() : "");
    cJSON_AddStringToObject(root.get(), "table", tables.current.c_str());
    cJSON_AddStringToObject(root.get(), "next", tables.next.c_str());
    cJSON* h = cJSON_AddObjectToObject(root.get(), "hours");
    cJSON* evening = cJSON_AddObjectToObject(h, "evening");
    cJSON_AddBoolToObject(evening, "on", hours.evening);
    cJSON_AddStringToObject(evening, "from", hm(hours.evening_from).c_str());
    cJSON* morning = cJSON_AddObjectToObject(h, "morning");
    cJSON_AddBoolToObject(morning, "on", hours.morning);
    cJSON_AddStringToObject(morning, "from", hm(hours.morning_from).c_str());
    cJSON_AddStringToObject(morning, "until", hm(hours.morning_until).c_str());
    return print(root.get());
}

std::optional<std::string> parse_check(std::string_view json) { return text_of(parse(json).get(), "table"); }

std::optional<reminder::Change> parse_change(std::string_view json) {
    const Json root = parse(json);
    const bool tables = cJSON_HasObjectItem(root.get(), "table") || cJSON_HasObjectItem(root.get(), "next");
    const cJSON* hours = cJSON_GetObjectItemCaseSensitive(root.get(), "hours");
    if (!tables && !hours) return std::nullopt;
    reminder::Change change;
    if (tables) {
        auto current = text_of(root.get(), "table"), next = text_of(root.get(), "next");
        if (!current || !next) return std::nullopt;
        change.tables = reminder::SavedTables{std::move(*current), std::move(*next)};
    }
    if (hours) {
        change.hours = parse_hours(hours);
        if (!change.hours) return std::nullopt;
    }
    return change;
}

std::string check_json(const collection::TableCheck& check, const std::function<bool(const std::string&)>& shows) {
    const Json root(cJSON_CreateObject(), cJSON_Delete);
    cJSON* errors = cJSON_AddArrayToObject(root.get(), "errors");
    for (const auto& e : check.errors) {
        cJSON* item = cJSON_CreateObject();
        cJSON_AddNumberToObject(item, "line", e.line);
        cJSON_AddStringToObject(item, "message", e.message.c_str());
        cJSON_AddItemToArray(errors, item);
    }
    cJSON* warnings = cJSON_AddArrayToObject(root.get(), "warnings");
    const auto warn = [&](const char* kind, const char* name, const std::string& value) {
        cJSON* item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "kind", kind);
        cJSON_AddStringToObject(item, name, value.c_str());
        cJSON_AddItemToArray(warnings, item);
    };
    for (const auto& w : check.warnings) {
        if (w.kind == collection::Warning::Kind::NoCollection) warn("no-collection", "item", w.item);
        else warn("outside-period", "date", reminder::iso_date(*w.date));
    }
    if (check.ok())
        for (const auto& item : check.schedule.items)
            if (!shows(item.short_name)) warn("no-glyph", "item", item.code);

    // 1 年の一覧は、cJSON の木にするとメモリを多く使うので、文字列に直接書く
    std::string out = print(root.get());
    out.pop_back();  // 終わりの "}"
    out.reserve(out.size() + 12 + check.days.size() * 27);  // 1 日は最大 ,["2027-04-02",4095,false]
    out += ",\"days\":[";
    for (const auto& d : check.days) {
        if (out.back() != '[') out += ',';
        out += "[\"" + reminder::iso_date(d.date) + "\"," + std::to_string(d.items) + (d.changed ? ",true]" : ",false]");
    }
    return out + "]}";
}

std::string_view error_code(reminder::SaveError error) {
    switch (error) {
        case reminder::SaveError::None: return "";
        case reminder::SaveError::Table: return "table";
        case reminder::SaveError::Next: return "next";
        case reminder::SaveError::Order: return "order";
        case reminder::SaveError::Storage: return "storage";
    }
    return "";
}

}  // namespace kyou::garbage_page
