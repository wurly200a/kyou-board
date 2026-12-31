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

}  // namespace

Login::Login(std::string password, std::function<std::uint32_t()> random)
    : password_(std::move(password)), random_(std::move(random)) {}

void Login::drop_idle(std::int64_t now) {
    std::erase_if(sessions_, [now](const Session& s) { return now - s.used >= kIdleSeconds; });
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
    drop_idle(now);
    if (sessions_.size() >= kMaxSessions)
        sessions_.erase(std::min_element(sessions_.begin(), sessions_.end(),
                                         [](const Session& a, const Session& b) { return a.used < b.used; }));
    std::string token;
    for (int i = 0; i < 4; i++) {
        const std::uint32_t v = random_();
        for (int shift = 28; shift >= 0; shift -= 4) token += "0123456789abcdef"[v >> shift & 15];
    }
    sessions_.push_back({token, now});
    return {Result::Ok, token};
}

bool Login::valid(std::string_view token, std::int64_t now) {
    drop_idle(now);
    for (auto& s : sessions_) {
        if (!same(token, s.token)) continue;
        s.used = now;
        return true;
    }
    return false;
}

}  // namespace kyou
