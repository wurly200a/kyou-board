#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "kyou/clock.hpp"

// go-han の食事の予定(REQ-010、REQ-011。phase11b Step 0 の決めること 6・7)。
// 応答の解析、前に確認した予定との比較、保存する文字列。ネットワーク・画面・保存先には触らない
namespace kyou::meals {

// 値は go-han の応答と同じ。Unknown は、データがない・知らない値
enum class Meal : std::uint8_t { Unknown = 0, None = 1, Home = 2, Bento = 3 };

struct DayMeals {
    Meal lunch = Meal::Unknown;
    Meal dinner = Meal::Unknown;
    bool operator==(const DayMeals&) const = default;
};

inline constexpr int kDays = 3;              // 今日・明日・明後日
inline constexpr std::size_t kMaxPeople = 16;  // これより多い分は読まない

struct Person {
    int id = 0;  // go-han の利用者の ID。名前は変わることがあるので、比べるときはこちらを使う
    std::string name;
    std::array<DayMeals, kDays> days;
    bool operator==(const Person&) const = default;
};

struct Plan {
    std::chrono::year_month_day first;  // days[0] の日
    std::vector<Person> people;         // go-han が返した順
    bool operator==(const Plan&) const = default;
};

// GET /api/meals?date=<first>&days=3 の応答を読む。JSON でない・first の日がないときは nullopt。
// 値が 0 なら、その人の曜日ごとの既定(defaultLunch・defaultDinner)を使う
std::optional<Plan> parse_plan(std::string_view json, std::chrono::year_month_day first);

// today から始まる形にずらす(日付が変わってから次の取得まで)。取っていない日は Unknown。1 日も残らなければ nullopt
std::optional<Plan> starting_at(const Plan& plan, std::chrono::year_month_day today);

// 確認した予定。変更を知らせるのは今日と明日だけなので、2 日分を持つ。名前は持たない
struct Confirmed {
    struct Entry {
        int id = 0;
        std::array<DayMeals, 2> days;
        bool operator==(const Entry&) const = default;
    };
    std::chrono::year_month_day first;
    std::vector<Entry> people;
    bool operator==(const Confirmed&) const = default;
};

struct Change {
    int id = 0;
    std::string name;
    int day = 0;  // 0 = 今日、1 = 明日
    bool dinner = false;
    Meal from = Meal::Unknown;
    Meal to = Meal::Unknown;
    bool operator==(const Change&) const = default;
};

// これらの時刻(JST の時)を過ぎた今日の食事は、変わっても知らせない
inline constexpr int kLunchPassedHour = 13;
inline constexpr int kDinnerPassedHour = 20;

struct Review {
    Confirmed confirmed;          // 知らせずに受け入れた分を反映したもの。前と違えば保存する
    std::vector<Change> changes;  // 知らせる変更。食事の時刻が近い順、同じ食事の中では plan の人の順
};

// plan(starting_at で今日から始めたもの)を、前に確認した予定と比べる。
// 初めて見る日・初めて見る人・過ぎた食事は、知らせずに受け入れる。元に戻った変更は残らない
Review review(const std::optional<Confirmed>& before, const Plan& plan, const JstDateTime& now);

// changes を確認した(Enter)。confirmed に反映する
void confirm(Confirmed& confirmed, const std::vector<Change>& changes);

// 保存する文字列: "v1 2026-12-27 1:3212 2:2200"(ID : 今日の昼・夕、明日の昼・夕)
inline constexpr std::string_view kConfirmedKey = "meals";
std::string encode_confirmed(const Confirmed& confirmed);
// 知らない版・形の違うものは nullopt(初めての取得と同じ扱いになり、何も知らせない)
std::optional<Confirmed> decode_confirmed(std::string_view text);

}  // namespace kyou::meals
