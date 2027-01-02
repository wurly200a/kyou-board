#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "kyou/clock.hpp"
#include "kyou/garbage_settings.hpp"

// 天気予報と雨の知らせ(REQ-017、REQ-021。phase14 Step 0 の決めること 4〜8)。
// 気象庁の予報 JSON の読み取り、地域と条件の設定、雨を知らせるかの判断。ネットワーク・画面・保存先には触らない。
// JSON の形は公開の説明がなく、予告なく変わることがある。形を知っているのは parse_forecast だけにする
namespace kyou::weather {

using Date = std::chrono::year_month_day;

enum class Sky : std::uint8_t { Unknown, Sunny, Cloudy, Rain, Snow };
enum class Link : std::uint8_t {
    None,       // second はない
    Then,       // 後、〜から
    Sometimes,  // 時々、一時、〜まで
};

// 1 日の天気の文("くもり 昼過ぎ から 雨 所により 雷 を伴う")を、絵にできる形にしたもの
struct Outlook {
    Sky first = Sky::Unknown;
    Link link = Link::None;
    Sky second = Sky::Unknown;
    bool snow = false;  // 降るなら雪(文の中で、雨より雪が先に出てくる)
    bool operator==(const Outlook&) const = default;
};
// 語は空白(全角も)で区切られている。「所により」と「〜では」から後ろは、一部の場所の話なので、絵には使わない
Outlook parse_outlook(std::string_view text);

inline constexpr int kSlots = 4;  // 0〜6、6〜12、12〜18、18〜24 時

struct Day {
    Date date;
    Outlook outlook;
    std::optional<int> high, low;                   // 気温(℃)。発表にないときは空
    std::array<std::optional<int>, kSlots> chance;  // 降水確率(%)。過ぎた枠と、まだ発表のない日は空
    bool operator==(const Day&) const = default;
};

struct Forecast {
    std::chrono::sys_seconds reported;  // 発表の時刻
    std::string area;                   // "東京地方"
    std::vector<Day> days;              // 発表の日から 2〜3 日
    bool operator==(const Forecast&) const = default;
};

// 予報を見る場所。番号は気象庁のもの
struct Area {
    std::string office;  // 予報区(取りにいくファイル)。"130000"
    std::string code;    // 区域。"130010"
    std::string point;   // 気温の地点。"44132"
    bool operator==(const Area&) const = default;
};
// 桁数と、数字だけであること(取りにいく URL に入れるため)
bool valid(const Area& area);

// 予報を読む。JSON でない、区域がない、天気か降水確率が 1 つも読めないときは nullopt。気温はなくてもよい
std::optional<Forecast> parse_forecast(std::string_view json, const Area& area);

// 最後の発表から 24 時間たった予報は、画面にも知らせにも使わない
inline constexpr std::chrono::hours kExpires{24};
bool fresh(const Forecast& forecast, std::chrono::sys_seconds now);

// その日の予報。なければ nullptr
const Day* find_day(const Forecast& forecast, Date date);

// 雨を知らせる条件。hours は、当日の朝(今日の分)と、前の晩(明日の分。はじめは切)
struct RainRule {
    int percent = 50;  // この降水確率以上
    reminder::Hours hours{.evening = false};
    bool operator==(const RainRule&) const = default;
};
// percent は 30〜80 の 10 刻み。hours はゴミ出しと同じ範囲
bool valid(const RainRule& rule);

// 知らせる雨
struct Rain {
    Date date;
    bool tomorrow = false;
    bool snow = false;
    int from = 0, until = 24;  // 条件に当たる最初の枠の始まりから、最後の枠の終わりまで(時)
    int percent = 0;           // その中でいちばん高い降水確率
    bool operator==(const Rain&) const = default;
};
// 今、知らせる雨。知らせる時刻でない、条件に当たらない、古い、confirmed(確認した日)の分なら nullopt。
// 今日の分は、まだ終わっていない枠だけを見る
std::optional<Rain> rain_now(const Forecast& forecast, const RainRule& rule, std::chrono::sys_seconds now, std::optional<Date> confirmed);

std::string rain_text(const Rain& rain);        // "今日 雨 12-18時 60%"
std::string rain_short_text(const Rain& rain);  // "今日 雨 60%"

// 保存する文字列。知らない版・形の違うもの・範囲の外は nullopt
inline constexpr std::string_view kAreaKey = "weather";       // "v1 130000 130010 44132"
inline constexpr std::string_view kRainKey = "rain";          // "v1 pop=50 evening=20:00 morning=06:00-09:00 evening-off"
inline constexpr std::string_view kConfirmedKey = "rain-ok";  // "v1 2027-01-03"
std::string encode_area(const Area& area);
std::optional<Area> decode_area(std::string_view text);
std::string encode_rain(const RainRule& rule);
std::optional<RainRule> decode_rain(std::string_view text);
std::string encode_confirmed(Date date);
std::optional<Date> decode_confirmed(std::string_view text);

}  // namespace kyou::weather
