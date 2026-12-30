#include "kyou/wifi_setup.hpp"

#include <algorithm>

namespace kyou::wifi {

namespace {

constexpr std::string_view kVersion = "v1";
constexpr std::string_view kDigits = "0123456789abcdef";
constexpr std::string_view kPasswordChars = "abcdefghjkmnpqrstuvwxyz23456789";  // 31 字
static_assert(kPasswordChars.size() == 31);

std::string to_hex(std::string_view s) {
    std::string out;
    for (const unsigned char c : s) {
        out += kDigits[c >> 4];
        out += kDigits[c & 15];
    }
    return out;
}

std::optional<std::string> from_hex(std::string_view s) {
    if (s.size() % 2 != 0) return std::nullopt;
    std::string out;
    for (std::size_t i = 0; i < s.size(); i += 2) {
        const auto hi = kDigits.find(s[i]), lo = kDigits.find(s[i + 1]);
        if (hi == kDigits.npos || lo == kDigits.npos) return std::nullopt;
        out += static_cast<char>(hi << 4 | lo);
    }
    return out;
}

// "<名前>=<値>" の値。項目は空白で区切る。なければ nullopt
std::optional<std::string_view> field(std::string_view text, std::string_view name) {
    while (!text.empty()) {
        const auto end = std::min(text.find(' '), text.size());
        const auto item = text.substr(0, end);
        if (item.size() > name.size() && item.starts_with(name) && item[name.size()] == '=') return item.substr(name.size() + 1);
        text.remove_prefix(std::min(end + 1, text.size()));
    }
    return std::nullopt;
}

bool has_version(std::string_view text) { return text == kVersion || text.starts_with(std::string(kVersion) + " "); }

bool ssid_ok(std::string_view s) { return !s.empty() && s.size() <= 32 && s.find('\0') == s.npos; }

}  // namespace

InputError check_input(std::string_view ssid, std::string_view password) {
    if (ssid.empty()) return InputError::SsidEmpty;
    if (ssid.size() > 32) return InputError::SsidTooLong;
    if (!ssid_ok(ssid)) return InputError::SsidBad;
    if (password.size() < 8 || password.size() > 64) return InputError::PasswordLength;
    if (password.size() == 64) {
        const bool hex = password.find_first_not_of("0123456789abcdefABCDEF") == password.npos;
        return hex ? InputError::None : InputError::PasswordLength;
    }
    const bool ascii = std::all_of(password.begin(), password.end(), [](char c) { return c >= 0x20 && c <= 0x7e; });
    return ascii ? InputError::None : InputError::PasswordBad;
}

const char* state_name(Settings::State state) {
    switch (state) {
        case Settings::State::Unset: return "unset";
        case Settings::State::Trying: return "trying";
        case Settings::State::Confirmed: return "confirmed";
        case Settings::State::Failed: return "failed";
    }
    return "unset";
}

std::string encode_settings(const Settings& s) {
    std::string out = std::string(kVersion) + " state=" + state_name(s.state);
    if (s.state == Settings::State::Unset) return out;
    out += " ssid=" + to_hex(s.ssid);
    if (s.state != Settings::State::Failed) return out + " pass=" + to_hex(s.password);
    return out + " why=" + (s.failure == Failure::Password ? "password" : s.failure == Failure::NotFound ? "notfound" : "unknown");
}

std::optional<Settings> decode_settings(std::string_view text) {
    if (!has_version(text)) return std::nullopt;
    const auto state = field(text, "state");
    if (state == "unset") return Settings{};
    Settings s;
    if (state == "trying") s.state = Settings::State::Trying;
    else if (state == "confirmed") s.state = Settings::State::Confirmed;
    else if (state == "failed") s.state = Settings::State::Failed;
    else return std::nullopt;

    const auto ssid = from_hex(field(text, "ssid").value_or(""));
    if (!ssid || !ssid_ok(*ssid)) return std::nullopt;
    s.ssid = *ssid;
    if (s.state == Settings::State::Failed) {
        const auto why = field(text, "why");
        s.failure = why == "password" ? Failure::Password : why == "notfound" ? Failure::NotFound : Failure::Unknown;
        return s;
    }
    const auto password = from_hex(field(text, "pass").value_or(""));
    if (!password || check_input(*ssid, *password) != InputError::None) return std::nullopt;
    s.password = *password;
    return s;
}

std::string make_device_password(const std::function<std::uint32_t()>& random) {
    std::string out;
    while (out.size() < kDevicePasswordLength) {
        const auto n = random() >> 27;  // 0〜31。31 は捨てる(どの字も同じ確率にするため)
        if (n < kPasswordChars.size()) out += kPasswordChars[n];
    }
    return out;
}

bool valid_device_password(std::string_view p) {
    return p.size() == kDevicePasswordLength && p.find_first_not_of(kPasswordChars) == p.npos;
}

std::string ap_name(std::uint8_t mac4, std::uint8_t mac5) {
    const char bytes[] = {static_cast<char>(mac4), static_cast<char>(mac5)};
    return "kyou-" + to_hex({bytes, 2});
}

std::string qr_text(std::string_view name, std::string_view password) {
    return "WIFI:T:WPA;S:" + std::string(name) + ";P:" + std::string(password) + ";;";
}

SetupFlow::SetupFlow(Storage* storage) : storage_(storage) {
    if (!storage_) return;
    if (const auto text = storage_->read(kSettingsKey)) settings_ = decode_settings(*text).value_or(Settings{});
}

bool SetupFlow::needs_setup() const {
    return settings_.state == Settings::State::Unset || settings_.state == Settings::State::Failed;
}

bool SetupFlow::write(const Settings& next) {
    if (!storage_ || !storage_->write(kSettingsKey, encode_settings(next))) return false;
    settings_ = next;
    return true;
}

SetupFlow::Saved SetupFlow::save(std::string_view ssid, std::string_view password) {
    if (check_input(ssid, password) != InputError::None) return Saved::BadInput;
    Settings next;
    next.state = Settings::State::Trying;
    next.ssid = ssid;
    next.password = password;
    return write(next) ? Saved::Ok : Saved::StorageFailed;
}

void SetupFlow::connected() {
    if (settings_.state != Settings::State::Trying) return;
    Settings next = settings_;
    next.state = Settings::State::Confirmed;
    if (!write(next)) settings_ = next;  // この起動の間は、つながったものとして動く(時間切れにしない)
}

bool SetupFlow::tick_second() {
    if (settings_.state != Settings::State::Trying || ++seconds_ < kTrySeconds) return false;
    Settings next;
    next.state = Settings::State::Failed;
    next.ssid = settings_.ssid;
    next.failure = last_failure_;
    if (write(next)) return true;
    seconds_ = 0;  // 書けないまま再起動すると同じことをくり返すだけなので、つなぎ直しを続ける
    return false;
}

std::string SetupFlow::device_password(const std::function<std::uint32_t()>& random) {
    if (storage_) {
        if (const auto text = storage_->read(kDeviceKey); text && has_version(*text)) {
            if (const auto p = field(*text, "pass"); p && valid_device_password(*p)) return std::string(*p);
        }
    }
    const auto made = make_device_password(random);
    if (storage_) storage_->write(kDeviceKey, std::string(kVersion) + " pass=" + made);
    return made;
}

}  // namespace kyou::wifi
