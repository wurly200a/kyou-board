#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

// 設定画面のログイン(REQ-014。phase12b Step 0 の決めること 5)。通信には触らない。使うのは Web サーバのタスクだけ。
// 覚えているのは RAM の中だけなので、再起動するとログインし直しになる。
// 時刻は、起動からの秒(戻らないもの)で渡す。パスワードと印(token)はログに出さない
namespace kyou {

class Login {
public:
    static constexpr int kMaxWrong = 5;                    // 続けてこの回数間違えると、
    static constexpr std::int64_t kLockSeconds = 30;       // この間、正しくても受け付けない
    static constexpr std::int64_t kIdleSeconds = 30 * 60;  // この間使わなければ切れる
    static constexpr std::size_t kMaxSessions = 4;         // これを超えると、いちばん長く使っていないものが切れる

    // password: 本体のパスワード。形が正しくなければ、誰もログインできない。random: 32 ビットの乱数
    Login(std::string password, std::function<std::uint32_t()> random);

    enum class Result { Ok, Wrong, Locked };
    struct Attempt {
        Result result;
        std::string token;  // Ok のときだけ。32 桁の 16 進
    };
    // 入れた文字の間の空白と、大文字・小文字の違いは気にしない(画面では "k7m2x 9pf3w" と出すため)
    Attempt attempt(std::string_view typed, std::int64_t now);

    // ログインしている印か。使ったものとして、切れるまでの時間を数え直す
    bool valid(std::string_view token, std::int64_t now);

private:
    struct Session {
        std::string token;
        std::int64_t used;
    };
    void drop_idle(std::int64_t now);

    std::string password_;
    std::function<std::uint32_t()> random_;
    std::vector<Session> sessions_;
    int wrong_ = 0;
    std::int64_t locked_until_ = 0;
};

}  // namespace kyou
