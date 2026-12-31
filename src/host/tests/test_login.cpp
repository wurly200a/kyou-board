// 設定画面のログイン(REQ-014。phase12b Step 1)。パスワードは架空
#include <gtest/gtest.h>

#include "kyou/login.hpp"

using kyou::Login;
using Result = Login::Result;

namespace {

constexpr const char* kPassword = "k7m2x9pf3w";

Login make(std::string password = kPassword) {
    return Login(std::move(password), [n = 0u]() mutable { return 0xabcdef00u + n++; });
}

}  // namespace

TEST(Req014_Login, RightPasswordGivesASession) {
    auto login = make();
    EXPECT_FALSE(login.valid("", 0));
    const auto a = login.attempt(kPassword, 0);
    EXPECT_EQ(a.result, Result::Ok);
    EXPECT_EQ(a.token, "abcdef00abcdef01abcdef02abcdef03");
    EXPECT_TRUE(login.valid(a.token, 1));
    EXPECT_FALSE(login.valid("", 1));
    EXPECT_FALSE(login.valid("abcdef00abcdef01abcdef02abcdef04", 1));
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
    EXPECT_TRUE(login.valid(token, 2));
}

TEST(Req014_Login, SessionEndsAfterThirtyIdleMinutes) {
    auto login = make();
    const auto token = login.attempt(kPassword, 0).token;
    EXPECT_TRUE(login.valid(token, 1799));
    EXPECT_TRUE(login.valid(token, 1799 + 1799));
    EXPECT_FALSE(login.valid(token, 1799 + 1799 + 1800));
}

TEST(Req014_Login, FifthDeviceReplacesTheLeastRecentlyUsed) {
    auto login = make();
    std::vector<std::string> t;
    for (int i = 0; i < 4; i++) t.push_back(login.attempt(kPassword, i).token);
    EXPECT_TRUE(login.valid(t[0], 10));
    t.push_back(login.attempt(kPassword, 11).token);
    EXPECT_FALSE(login.valid(t[1], 12));
    for (int i : {0, 2, 3, 4}) EXPECT_TRUE(login.valid(t[i], 12)) << i;
}

// 本体のパスワードがない(壊れている)ときに、空の入力で入れてしまわない
TEST(Req014_Login, NoDevicePasswordMeansNobodyCanLogIn) {
    auto login = make("");
    EXPECT_EQ(login.attempt("", 0).result, Result::Wrong);
}
