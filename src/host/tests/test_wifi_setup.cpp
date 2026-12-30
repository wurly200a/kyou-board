// 本体での Wi-Fi の設定: 保存の形、入力の検査、状態の移り方(REQ-012。phase12a Step 1)。値はすべて架空
#include <gtest/gtest.h>

#include <map>
#include <set>

#include "kyou/wifi_setup.hpp"

using namespace kyou::wifi;
using State = Settings::State;

namespace {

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

Settings with(State state, std::string ssid, std::string password, Failure failure = Failure::Unknown) {
    Settings s;
    s.state = state;
    s.ssid = std::move(ssid);
    s.password = std::move(password);
    s.failure = failure;
    return s;
}

// 決まった値を順に返す乱数
struct Sequence {
    std::uint32_t n = 0;
    std::uint32_t operator()() { return (n++ % 32) << 27; }
};

}  // namespace

TEST(Req012_Settings, RoundTripKeepsAnyCharacters) {
    for (const auto& s : {Settings{}, with(State::Trying, "例の Wi-Fi", "pass word=;\"'"), with(State::Confirmed, "example-home", "12345678"),
                          with(State::Failed, "example-home", "", Failure::Password), with(State::Failed, "a", "", Failure::NotFound),
                          with(State::Failed, "a", "")})
        EXPECT_EQ(decode_settings(encode_settings(s)), s) << encode_settings(s);
    EXPECT_EQ(encode_settings(with(State::Confirmed, "ex", "password")), "v1 state=confirmed ssid=6578 pass=70617373776f7264");
}

TEST(Req012_Settings, UnknownItemsAreIgnoredAndBrokenValuesRejected) {
    EXPECT_EQ(decode_settings("v1 later=1 state=confirmed ssid=6578 pass=70617373776f7264 more=x"), with(State::Confirmed, "ex", "password"));
    for (const char* bad : {"", "v2 state=unset", "v10 state=unset", "v1", "v1 state=other", "v1 state=trying", "v1 state=trying ssid=6578",
                            "v1 state=trying ssid=657 pass=70617373776f7264", "v1 state=trying ssid=zz pass=70617373776f7264",
                            "v1 state=trying ssid= pass=70617373776f7264", "v1 state=confirmed ssid=6578 pass=7061", "v1 state=failed"})
        EXPECT_FALSE(decode_settings(bad)) << bad;
}

TEST(Req012_Input, ChecksLengthAndCharacters) {
    EXPECT_EQ(check_input("example-home", "12345678"), InputError::None);
    EXPECT_EQ(check_input("", "12345678"), InputError::SsidEmpty);
    EXPECT_EQ(check_input(std::string(32, 'a'), "12345678"), InputError::None);
    EXPECT_EQ(check_input(std::string(33, 'a'), "12345678"), InputError::SsidTooLong);
    EXPECT_EQ(check_input("あいうえおかきくけこ", "12345678"), InputError::None);         // 30 バイト
    EXPECT_EQ(check_input("あいうえおかきくけこさ", "12345678"), InputError::SsidTooLong);  // 33 バイト
    EXPECT_EQ(check_input(std::string_view("a\0b", 3), "12345678"), InputError::SsidBad);
    EXPECT_EQ(check_input("a", "1234567"), InputError::PasswordLength);
    EXPECT_EQ(check_input("a", std::string(63, 'x')), InputError::None);
    EXPECT_EQ(check_input("a", std::string(64, 'x')), InputError::PasswordLength);
    EXPECT_EQ(check_input("a", std::string(64, 'F')), InputError::None);  // 64 桁の 16 進
    EXPECT_EQ(check_input("a", "ぱすわーど"), InputError::PasswordBad);
    EXPECT_EQ(check_input("a", "1234567\n"), InputError::PasswordBad);
}

TEST(Req012_DevicePassword, IsRandomAndAvoidsConfusingLetters) {
    std::set<char> seen;
    Sequence random;
    for (int i = 0; i < 31; i++) {
        const auto p = make_device_password(std::ref(random));
        EXPECT_TRUE(valid_device_password(p)) << p;
        seen.insert(p.begin(), p.end());
    }
    EXPECT_EQ(seen.size(), 31u);  // すべての字が出る
    for (const char c : {'0', 'o', '1', 'l', 'i'}) EXPECT_FALSE(seen.contains(c)) << c;
    EXPECT_FALSE(valid_device_password("short"));
    EXPECT_FALSE(valid_device_password("abcdefghi0"));
}

TEST(Req012_DevicePassword, IsKeptUntilErased) {
    MemoryStorage storage;
    Sequence random;
    const auto first = SetupFlow(&storage).device_password(std::ref(random));
    EXPECT_EQ(SetupFlow(&storage).device_password(std::ref(random)), first);
    storage.values.clear();  // 初期設定に戻した
    EXPECT_NE(SetupFlow(&storage).device_password(std::ref(random)), first);
    storage.values[std::string(kDeviceKey)] = "v1 pass=broken";
    EXPECT_TRUE(valid_device_password(SetupFlow(&storage).device_password(std::ref(random))));
}

TEST(Req012_AccessPoint, NameAndQrText) {
    EXPECT_EQ(ap_name(0x7f, 0x3a), "kyou-7f3a");
    EXPECT_EQ(ap_name(0x00, 0xff), "kyou-00ff");
    EXPECT_EQ(qr_text("kyou-7f3a", "k7m2x9pf3w"), "WIFI:T:WPA;S:kyou-7f3a;P:k7m2x9pf3w;;");
}

TEST(Req012_Setup, SavedNetworkIsTriedThenConfirmed) {
    MemoryStorage storage;
    SetupFlow setup(&storage);
    EXPECT_TRUE(setup.needs_setup());
    EXPECT_FALSE(setup.tick_second());
    EXPECT_EQ(setup.save("example-home", "short"), SetupFlow::Saved::BadInput);
    EXPECT_TRUE(storage.values.empty());
    EXPECT_EQ(setup.save("example-home", "12345678"), SetupFlow::Saved::Ok);

    SetupFlow trying(&storage);  // 再起動
    EXPECT_FALSE(trying.needs_setup());
    EXPECT_EQ(trying.settings().state, State::Trying);
    trying.connected();
    for (int i = 0; i < 2 * SetupFlow::kTrySeconds; i++) EXPECT_FALSE(trying.tick_second());

    EXPECT_EQ(SetupFlow(&storage).settings(), with(State::Confirmed, "example-home", "12345678"));
}

TEST(Req012_Setup, FailureReturnsToSetupWithoutThePassword) {
    MemoryStorage storage;
    ASSERT_EQ(SetupFlow(&storage).save("example-home", "12345678"), SetupFlow::Saved::Ok);
    {
        SetupFlow interrupted(&storage);  // 確かめている途中で電源が切れた
        for (int i = 0; i < SetupFlow::kTrySeconds - 1; i++) EXPECT_FALSE(interrupted.tick_second());
    }
    SetupFlow trying(&storage);
    trying.note_failure(Failure::NotFound);
    trying.note_failure(Failure::Password);
    for (int i = 0; i < SetupFlow::kTrySeconds - 1; i++) EXPECT_FALSE(trying.tick_second());
    EXPECT_TRUE(trying.tick_second());

    SetupFlow failed(&storage);
    EXPECT_TRUE(failed.needs_setup());
    EXPECT_EQ(failed.settings(), with(State::Failed, "example-home", "", Failure::Password));
    EXPECT_EQ(failed.save("other", "abcdefgh"), SetupFlow::Saved::Ok);  // やり直せる
    EXPECT_EQ(SetupFlow(&storage).settings().state, State::Trying);
}

// 一度つながった Wi-Fi は、起動したときにつながらなくても、アクセスポイントに戻らない(REQ-021)
TEST(Req021_Setup, ConfirmedNetworkNeverFallsBack) {
    MemoryStorage storage;
    storage.values[std::string(kSettingsKey)] = encode_settings(with(State::Confirmed, "example-home", "12345678"));
    SetupFlow setup(&storage);
    setup.note_failure(Failure::NotFound);
    for (int i = 0; i < 100 * SetupFlow::kTrySeconds; i++) EXPECT_FALSE(setup.tick_second());
    EXPECT_FALSE(setup.needs_setup());
    EXPECT_EQ(SetupFlow(&storage).settings().state, State::Confirmed);
}

TEST(Req012_Setup, StorageTroubleDoesNotLoopOrPretend) {
    SetupFlow none(nullptr);
    EXPECT_TRUE(none.needs_setup());
    EXPECT_EQ(none.save("example-home", "12345678"), SetupFlow::Saved::StorageFailed);
    Sequence random;
    EXPECT_TRUE(valid_device_password(none.device_password(std::ref(random))));

    MemoryStorage storage;
    ASSERT_EQ(SetupFlow(&storage).save("example-home", "12345678"), SetupFlow::Saved::Ok);
    storage.fail = true;
    SetupFlow trying(&storage);
    for (int i = 0; i < 2 * SetupFlow::kTrySeconds; i++) EXPECT_FALSE(trying.tick_second());  // 書けないなら再起動しない
    trying.connected();
    EXPECT_EQ(trying.settings().state, State::Confirmed);  // この起動の間は、つながったものとして動く

    storage.values[std::string(kSettingsKey)] = "v9 something";
    EXPECT_TRUE(SetupFlow(&storage).needs_setup());
}
