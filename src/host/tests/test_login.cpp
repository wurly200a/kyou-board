// 設定画面のログイン(REQ-014、REQ-025)。パスワードは架空
#include <gtest/gtest.h>

#include <map>
#include <vector>

#include "kyou/login.hpp"

using kyou::Login;
using Result = Login::Result;

namespace {

constexpr const char* kPassword = "k7m2x9pf3w";

struct MemoryStorage : kyou::Storage {
    std::map<std::string, std::string, std::less<>> values;
    bool fail = false;
    std::optional<std::string> read(std::string_view key) override {
        const auto it = values.find(key);
        return it == values.end() ? std::nullopt : std::optional(it->second);
    }
    bool write(std::string_view key, std::string_view value) override {
        if (!fail) values[std::string(key)] = value;
        return !fail;
    }
};

// 実機の SHA-256 の代わり。逆順にして、印そのものと見分けられるようにする。後ろの 32 桁は使われない
std::string fake_hash(std::string_view s) { return std::string(s.rbegin(), s.rend()) + std::string(32, 'f'); }

Login make(kyou::Storage* storage = nullptr, std::uint32_t first = 0xabcdef00u, std::string password = kPassword) {
    return Login(std::move(password), [n = first]() mutable { return n++; }, fake_hash, storage);
}

}  // namespace

TEST(Req014_Login, RightPasswordGivesASession) {
    auto login = make();
    EXPECT_FALSE(login.valid(""));
    const auto a = login.attempt(kPassword, 0);
    EXPECT_EQ(a.result, Result::Ok);
    EXPECT_EQ(a.token, "abcdef00abcdef01abcdef02abcdef03");
    EXPECT_TRUE(login.valid(a.token));
    EXPECT_FALSE(login.valid(""));
    EXPECT_FALSE(login.valid("abcdef00abcdef01abcdef02abcdef04"));
}

TEST(Req014_Login, SpacesAndCapitalsDoNotMatter) {
    auto login = make();
    EXPECT_EQ(login.attempt("K7m2x 9pf3w ", 0).result, Result::Ok);
}

TEST(Req014_Login, WrongPasswordsAreRefusedWithoutASession) {
    auto login = make();
    for (const char* bad : {"", "k7m2x9pf3", "k7m2x9pf3x", "k7m2x9pf3ww"}) {
        const auto a = login.attempt(bad, 0);
        EXPECT_EQ(a.result, Result::Wrong) << bad;
        EXPECT_TRUE(a.token.empty());
    }
}

TEST(Req014_Login, FiveWrongInARowLockForThirtySeconds) {
    auto login = make();
    for (int i = 0; i < 4; i++) EXPECT_EQ(login.attempt("x", 100).result, Result::Wrong);
    EXPECT_EQ(login.attempt("x", 100).result, Result::Locked);
    EXPECT_EQ(login.attempt(kPassword, 129).result, Result::Locked);  // 正しくても受け付けない
    EXPECT_EQ(login.attempt("x", 130).result, Result::Wrong);         // 数え直す
    EXPECT_EQ(login.attempt(kPassword, 131).result, Result::Ok);
    for (int i = 0; i < 4; i++) EXPECT_EQ(login.attempt("x", 132).result, Result::Wrong);  // 成功すると回数は 0 に戻る
}

TEST(Req014_Login, LockDoesNotEndOtherSessions) {
    auto login = make();
    const auto token = login.attempt(kPassword, 0).token;
    for (int i = 0; i < 5; i++) login.attempt("x", 1);
    EXPECT_TRUE(login.valid(token));
}

TEST(Req025_Login, DeviceStaysLoggedInAfterARestart) {
    MemoryStorage storage;
    const auto token = make(&storage).attempt(kPassword, 0).token;
    // 保存するのはハッシュだけ。印そのものは残さない
    EXPECT_EQ(storage.values.at("logins"), "v1 30fedcba20fedcba10fedcba00fedcba");
    auto login = make(&storage, 1);
    EXPECT_TRUE(login.valid(token));
    EXPECT_EQ(login.devices(), 1u);
    EXPECT_FALSE(login.valid("30fedcba20fedcba10fedcba00fedcba"));  // 保存した値を読んだ人は、それでは入れない
}

TEST(Req025_Login, ThirteenthDeviceReplacesTheFirst) {
    MemoryStorage storage;
    std::vector<std::string> t;
    {
        auto login = make(&storage);
        for (int i = 0; i < 13; i++) t.push_back(login.attempt(kPassword, i).token);
    }
    auto login = make(&storage);
    EXPECT_EQ(login.devices(), 12u);
    EXPECT_FALSE(login.valid(t[0]));
    for (int i = 1; i < 13; i++) EXPECT_TRUE(login.valid(t[i])) << i;
}

TEST(Req025_Login, OtherDevicesCanBeLoggedOut) {
    MemoryStorage storage;
    auto login = make(&storage);
    const auto lost = login.attempt(kPassword, 0).token, mine = login.attempt(kPassword, 0).token;
    EXPECT_FALSE(login.keep_only("abcdef00abcdef01abcdef02abcdef04"));  // ログインしていない印では、何も変わらない
    storage.fail = true;  // 保存できないと、再起動で戻ってしまうので、変えずに失敗を伝える
    EXPECT_FALSE(login.keep_only(mine));
    EXPECT_TRUE(login.valid(lost));
    storage.fail = false;
    EXPECT_TRUE(login.keep_only(mine));
    for (const bool restarted : {false, true}) {
        if (restarted) login = make(&storage);
        EXPECT_FALSE(login.valid(lost)) << restarted;
        EXPECT_TRUE(login.valid(mine)) << restarted;
        EXPECT_EQ(login.devices(), 1u) << restarted;
    }
}

TEST(Req025_Login, WithoutStorageTheLoginLastsUntilARestart) {
    auto login = make();
    EXPECT_TRUE(login.valid(login.attempt(kPassword, 0).token));
}

TEST(Req025_Login, BrokenRecordsMeanNobodyIsLoggedIn) {
    const std::string h = "30fedcba20fedcba10fedcba00fedcba";
    std::string many = "v1";
    for (int i = 0; i < 13; i++) many += " " + h;
    for (const auto& bad : {std::string(), std::string("v1"), "v2 " + h, "v1" + h, "v1 " + h + " ", "v1 " + h + " x", "v1 " + h.substr(1), many}) {
        MemoryStorage storage;
        storage.values["logins"] = bad;
        EXPECT_EQ(make(&storage).devices(), 0u) << bad;
    }
}

TEST(Req025_Login, FailedHashGivesNoLogin) {
    Login login(kPassword, [] { return 1u; }, [](std::string_view) { return std::string(); }, nullptr);
    EXPECT_NE(login.attempt(kPassword, 0).result, Result::Ok);
    EXPECT_FALSE(login.valid("00000001000000010000000100000001"));
}

// 本体のパスワードがない(壊れている)ときに、空の入力で入れてしまわない
TEST(Req014_Login, NoDevicePasswordMeansNobodyCanLogIn) {
    auto login = make(nullptr, 0, "");
    EXPECT_EQ(login.attempt("", 0).result, Result::Wrong);
}
