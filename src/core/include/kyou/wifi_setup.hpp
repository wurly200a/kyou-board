#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "kyou/storage.hpp"

// 本体での Wi-Fi の設定(REQ-012。phase12a Step 0)。保存する文字列、入力の検査、状態の移り方。
// 電波・Web サーバ・画面には触らない。ここで扱う値(SSID・パスワード)をログに出さない(REQ-110)
namespace kyou::wifi {

// つながらなかった理由。ページに出す文を分けるため
enum class Failure { Unknown, Password, NotFound };

struct Settings {
    enum class State {
        Unset,      // 設定がない。アクセスポイントになる
        Trying,     // ページで保存した。つながるかをまだ確かめていない
        Confirmed,  // 一度つながった。切れてもアクセスポイントには戻らない
        Failed,     // 確かめて、つながらなかった。アクセスポイントになる。パスワードは持たない
    };
    State state = State::Unset;
    std::string ssid;
    std::string password;                // Trying と Confirmed のときだけ
    Failure failure = Failure::Unknown;  // Failed のときだけ
    bool operator==(const Settings&) const = default;
};

// ログと保存に使う名前: "unset"、"trying"、"confirmed"、"failed"
const char* state_name(Settings::State state);

// 保存する文字列。値は、空白や日本語があってもよいように 16 進で書く
//   "v1 state=confirmed ssid=6578 pass=70617373"、"v1 state=failed ssid=6578 why=password"、"v1 state=unset"
// 知らない項目は無視する。知らない版・壊れた値は nullopt(初期設定から始める)
inline constexpr std::string_view kSettingsKey = "wifi";
std::string encode_settings(const Settings& settings);
std::optional<Settings> decode_settings(std::string_view text);

enum class InputError { None, SsidEmpty, SsidTooLong, SsidBad, PasswordLength, PasswordBad };
// SSID は 1〜32 バイト(NUL を含まない)。パスワードは WPA2 / WPA3 Personal の 8〜63 字の ASCII か、64 桁の 16 進
InputError check_input(std::string_view ssid, std::string_view password);

// 本体のパスワード(アクセスポイント用。phase12b で設定画面にも使う)。まぎらわしい 0 o 1 l i を使わない 10 文字。
// random は 32 ビットの乱数。実機では Wi-Fi を起動してから呼ぶ(それより前は、乱数が十分でない)
inline constexpr std::string_view kDeviceKey = "device";
inline constexpr std::size_t kDevicePasswordLength = 10;
std::string make_device_password(const std::function<std::uint32_t()>& random);
bool valid_device_password(std::string_view password);

// アクセスポイントの名前: MAC アドレスの最後の 2 バイトから "kyou-7f3a"
std::string ap_name(std::uint8_t mac4, std::uint8_t mac5);
// スマートフォンのカメラで読むとつながる QR コードの中身: "WIFI:T:WPA;S:<名前>;P:<パスワード>;;"
std::string qr_text(std::string_view ap_name, std::string_view device_password);

// 状態の移り方。書き込みはすべてここを通す。再起動は呼んだ側が行う
class SetupFlow {
public:
    // storage から読む。nullptr(保存場所が使えない)なら、設定なしとして動き、保存は失敗する
    explicit SetupFlow(Storage* storage);

    // このあと、アクセスポイントになるか(false なら、設定した Wi-Fi につなぐ)
    bool needs_setup() const;
    const Settings& settings() const { return settings_; }

    enum class Saved { Ok, BadInput, StorageFailed };
    // ページで保存した。Ok なら Trying になっているので、再起動してつなぐ
    Saved save(std::string_view ssid, std::string_view password);

    // つながった(IP を得た)。Trying なら Confirmed にして書く。書けなくても、つながったまま使える(次の起動で確かめ直す)
    void connected();
    // つながらなかった理由の候補。最後のものを、時間切れのときに残す
    void note_failure(Failure failure) { last_failure_ = failure; }
    // Trying の間、1 秒ごとに呼ぶ。kTrySeconds つながらなければ Failed にして書き、true(再起動する)。ほかの状態では何もしない
    bool tick_second();
    static constexpr int kTrySeconds = 60;

    // 保存してある本体のパスワード。なければ作って書く(書けなくても、作った値を返す)
    std::string device_password(const std::function<std::uint32_t()>& random);

private:
    bool write(const Settings& next);  // 書けたときだけ settings_ を替える

    Storage* storage_;
    Settings settings_;
    Failure last_failure_ = Failure::Unknown;
    int seconds_ = 0;
};

}  // namespace kyou::wifi
