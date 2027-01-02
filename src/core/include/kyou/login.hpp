#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "kyou/storage.hpp"

// 設定画面のログイン(REQ-014、REQ-025)。通信には触らない。使うのは Web サーバのタスクだけ。
// 一度ログインした端末は、再起動のあともログインしたまま。保存するのは印(token)のハッシュだけで、印そのものは端末だけが持つ。
// 時刻は、起動からの秒(戻らないもの)で渡す。パスワードと印はログに出さない
namespace kyou {

class Login {
public:
    static constexpr int kMaxWrong = 5;               // 続けてこの回数間違えると、
    static constexpr std::int64_t kLockSeconds = 30;  // この間、正しくても受け付けない
    static constexpr std::size_t kMaxDevices = 12;    // これを超えると、いちばん前にログインしたものが切れる
    // 保存する文字列: "v1 <ハッシュ> <ハッシュ>"(ログインした順)。知らない版・壊れた値は、誰もログインしていないものとして扱う
    static constexpr std::string_view kKey = "logins";

    // password: 本体のパスワード。形が正しくなければ、誰もログインできない。random: 32 ビットの乱数
    // hash: 元に戻せない形にする(実機では SHA-256)。32 桁以上の 16 進を返し、先頭の 32 桁を使う。空なら失敗で、ログインさせない
    // storage: 本体のパスワードと同じ領域(一緒に消えるように)。nullptr なら、再起動すると切れる
    Login(std::string password, std::function<std::uint32_t()> random, std::function<std::string(std::string_view)> hash, Storage* storage);

    enum class Result { Ok, Wrong, Locked };
    struct Attempt {
        Result result;
        std::string token;  // Ok のときだけ。32 桁の 16 進
    };
    // 入れた文字の間の空白と、大文字・小文字の違いは気にしない(画面では "k7m2x 9pf3w" と出すため)
    Attempt attempt(std::string_view typed, std::int64_t now);

    // ログインしている印か
    bool valid(std::string_view token) const;

    // ログインしている端末の数
    std::size_t devices() const { return hashes_.size(); }
    // この印のほかを、すべてログアウトする。保存できなければ false で、何も変えない(再起動で戻ってしまうため)
    bool keep_only(std::string_view token);

private:
    std::string hash_of(std::string_view token) const;  // できなければ空
    bool write(const std::vector<std::string>& hashes);

    std::string password_;
    std::function<std::uint32_t()> random_;
    std::function<std::string(std::string_view)> hash_;
    Storage* storage_;
    std::vector<std::string> hashes_;
    int wrong_ = 0;
    std::int64_t locked_until_ = 0;
};

}  // namespace kyou
