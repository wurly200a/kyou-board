#include "kyou/feature_settings.hpp"

#include <algorithm>

namespace kyou::features {

namespace {

constexpr std::string_view kVersion = "v1";

bool id_ok(std::string_view id) {
    return !id.empty() && id.size() <= 16 && id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == id.npos;
}

const Item* find(const Items& items, std::string_view id) {
    const auto it = std::find_if(items.begin(), items.end(), [&](const Item& i) { return i.id == id; });
    return it == items.end() ? nullptr : &*it;
}

}  // namespace

std::string encode(const Items& items) {
    std::string out(kVersion);
    for (const auto& i : items) out += " " + i.id + (i.on ? "=on" : "=off");
    return out;
}

std::optional<Items> decode(std::string_view text) {
    auto next = [&text] {
        const auto end = std::min(text.find(' '), text.size());
        const auto word = text.substr(0, end);
        text.remove_prefix(std::min(end + 1, text.size()));
        return word;
    };
    if (next() != kVersion) return std::nullopt;
    Items items;
    while (!text.empty()) {
        const auto word = next();
        const auto eq = word.find('=');
        if (eq == word.npos) continue;
        const auto id = word.substr(0, eq), value = word.substr(eq + 1);
        if (!id_ok(id) || (value != "on" && value != "off") || find(items, id)) continue;
        items.push_back({std::string(id), value == "on"});
    }
    return items;
}

Items arrange(const std::optional<Items>& saved, const Items& known) {
    Items out;
    if (saved)
        for (const auto& i : *saved)
            if (find(known, i.id)) out.push_back(i);
    for (const auto& k : known)
        if (!find(out, k.id)) out.push_back(k);
    return out;
}

Error check(const Items& chosen, const Items& known) {
    if (chosen.size() != known.size()) return Error::Mismatch;
    for (const auto& k : known)
        if (!find(chosen, k.id)) return Error::Mismatch;
    return std::any_of(chosen.begin(), chosen.end(), [](const Item& i) { return i.on; }) ? Error::None : Error::AllOff;
}

Items merge(const Items& chosen, const std::optional<Items>& saved) {
    Items out = chosen;
    if (saved)
        for (const auto& i : *saved)
            if (!find(chosen, i.id)) out.push_back(i);
    return out;
}

std::optional<Items> load(Storage* storage) {
    const auto text = storage ? storage->read(kKey) : std::nullopt;
    return text ? decode(*text) : std::nullopt;
}

}  // namespace kyou::features
