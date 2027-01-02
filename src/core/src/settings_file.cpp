#include "kyou/settings_file.hpp"

#include <memory>

#include "cJSON.h"
#include "kyou/garbage_page.hpp"
#include "kyou/settings_page.hpp"

namespace kyou::settings_file {

namespace {

constexpr const char* kKind = "kyou-board-settings";
constexpr std::size_t kMaxItems = 16;

using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

Json parse_json(std::string_view json) { return Json(cJSON_ParseWithLength(json.data(), json.size()), cJSON_Delete); }

}  // namespace

std::string export_json(const reminder::SavedTables& tables, const reminder::Hours& hours, const features::Items& items) {
    // 項目の形は、ページとやり取りするものをそのまま使う。入れるものだけを、名前を挙げて移す(ほかのものが混ざらないように)
    const Json garbage = parse_json(garbage_page::state_json(tables, hours, std::nullopt));
    const Json page = parse_json(settings_page::state_json(items, "", 0));
    const Json root(cJSON_CreateObject(), cJSON_Delete);
    cJSON_AddStringToObject(root.get(), "kind", kKind);
    cJSON_AddNumberToObject(root.get(), "version", kVersion);
    const auto move = [&](const Json& from, const char* name) {
        if (cJSON* v = cJSON_DetachItemFromObjectCaseSensitive(from.get(), name)) cJSON_AddItemToObject(root.get(), name, v);
    };
    if (!tables.current.empty()) {
        move(garbage, "table");
        move(garbage, "next");
    }
    move(garbage, "hours");
    move(page, "features");
    const std::unique_ptr<char, decltype(&cJSON_free)> text(cJSON_PrintUnformatted(root.get()), cJSON_free);
    return text ? text.get() : "{}";
}

Import parse(std::string_view json) {
    const auto no = [](Import::Error e) { return Import{e, {}, {}}; };
    Import out;
    bool garbage = false;
    {
        const Json root = parse_json(json);
        const cJSON* kind = cJSON_GetObjectItemCaseSensitive(root.get(), "kind");
        const cJSON* version = cJSON_GetObjectItemCaseSensitive(root.get(), "version");
        if (!cJSON_IsString(kind) || std::string_view(kind->valuestring) != kKind || !cJSON_IsNumber(version) || version->valueint < 1)
            return no(Import::Error::File);
        if (version->valueint > kVersion) return no(Import::Error::Version);
        const auto has = [&](const char* name) { return cJSON_GetObjectItemCaseSensitive(root.get(), name) != nullptr; };
        garbage = has("table") || has("next") || has("hours");
        if (!garbage && !has("features")) return no(Import::Error::File);
        if (has("features")) out.items.emplace();
    }
    if (garbage) {
        auto change = garbage_page::parse_change(json);
        if (!change) return no(Import::Error::File);
        out.garbage = std::move(*change);
    }
    if (out.items) {
        out.items = settings_page::parse_features(json);
        if (!out.items || out.items->size() > kMaxItems) return no(Import::Error::File);
        out.items = features::decode(features::encode(*out.items));  // 保存できない名前と、重なったものを除く
    }
    return out;
}

std::string_view save(Storage* storage, const Import& file, const features::Items& known) {
    if (file.error != Import::Error::None) return file.error == Import::Error::Version ? "version" : "file";
    if (const auto e = reminder::save(storage, file.garbage); e != reminder::SaveError::None) return garbage_page::error_code(e);
    if (!file.items) return "";
    const auto chosen = features::arrange(file.items, known);
    if (features::check(chosen, known) != features::Error::None) return "";
    return storage && storage->write(features::kKey, features::encode(features::merge(chosen, file.items))) ? "" : "storage";
}

}  // namespace kyou::settings_file
