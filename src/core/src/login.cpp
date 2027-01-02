#include "kyou/login.hpp"

#include <algorithm>
#include <utility>

#include "kyou/wifi_setup.hpp"

namespace kyou {

namespace {

// かかる時間から、どこまで合っているかが分からないように、いつも最後まで比べる
bool same(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < a.size(); i++) diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

constexpr std::string_view kVersion = "v1";
constexpr std::size_t kDigits = 32;  // 印も、保存するハッシュも、128 ビット

bool is_hex(std::string_view s) { return s.size() == kDigits && s.find_first_not_of("0123456789abcdef") == s.npos; }

std::vector<std::string> decode(std::string_view text) {
    if (!text.starts_with(kVersion)) return {};
    text.remove_prefix(kVersion.size());
    std::vector<std::string> hashes;
    while (!text.empty()) {
        const auto item = text.substr(1, kDigits);
        if (text[0] != ' ' || !is_hex(item) || hashes.size() == Login::kMaxDevices) return {};
        hashes.emplace_back(item);
        text.remove_prefix(1 + kDigits);
    }
    return hashes;
}

}  // namespace

Login::Login(std::string password, std::function<std::uint32_t()> random, std::function<std::string(std::string_view)> hash, Storage* storage)
    : password_(std::move(password)), random_(std::move(random)), hash_(std::move(hash)), storage_(storage) {
    if (!storage_) return;
    if (const auto text = storage_->read(kKey)) hashes_ = decode(*text);
}

std::string Login::hash_of(std::string_view token) const {
    const auto full = hash_(token);
    return full.size() >= kDigits && is_hex(std::string_view(full).substr(0, kDigits)) ? full.substr(0, kDigits) : "";
}

bool Login::write(const std::vector<std::string>& hashes) {
    std::string text(kVersion);
    for (const auto& h : hashes) text += " " + h;
    return storage_ && storage_->write(kKey, text);
}

Login::Attempt Login::attempt(std::string_view typed, std::int64_t now) {
    if (now < locked_until_) return {Result::Locked, ""};
    std::string text;
    for (const char c : typed)
        if (c != ' ') text += c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    if (!wifi::valid_device_password(password_) || !same(text, password_)) {
        if (++wrong_ < kMaxWrong) return {Result::Wrong, ""};
        wrong_ = 0;
        locked_until_ = now + kLockSeconds;
        return {Result::Locked, ""};
    }
    wrong_ = 0;
    std::string token;
    for (int i = 0; i < 4; i++) {
        const std::uint32_t v = random_();
        for (int shift = 28; shift >= 0; shift -= 4) token += "0123456789abcdef"[v >> shift & 15];
    }
    auto hash = hash_of(token);
    if (hash.empty()) return {Result::Wrong, ""};
    if (hashes_.size() >= kMaxDevices) hashes_.erase(hashes_.begin());
    hashes_.push_back(std::move(hash));
    write(hashes_);  // 書けなくても、再起動までは使える
    return {Result::Ok, token};
}

bool Login::valid(std::string_view token) const {
    if (!is_hex(token)) return false;
    const auto hash = hash_of(token);
    return !hash.empty() && std::any_of(hashes_.begin(), hashes_.end(), [&](const auto& h) { return same(hash, h); });
}

bool Login::keep_only(std::string_view token) {
    if (!valid(token)) return false;
    std::vector<std::string> only{hash_of(token)};
    if (!write(only)) return false;
    hashes_ = std::move(only);
    return true;
}

}  // namespace kyou
