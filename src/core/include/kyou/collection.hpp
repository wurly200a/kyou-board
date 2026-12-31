#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// ゴミの収集ルールとスケジューラ(REQ-004、ADR-0021)。
// 日付は std::chrono の暦(year_month_day)。タイムゾーンは扱わない(今日の日付は呼ぶ側が渡す)
namespace kyou::collection {

using Date = std::chrono::year_month_day;

// 曜日の集合。ビット i が weekday の c_encoding() == i(0 = 日曜)
using WeekdayMask = std::uint8_t;
constexpr WeekdayMask weekday_bit(std::chrono::weekday wd) { return WeekdayMask(1u << wd.c_encoding()); }

// 毎週: 曜日の集合
struct Weekly {
    WeekdayMask weekdays;
};

// 第 n 曜日: 曜日の集合と n の集合(ビット n、n = 1〜5)。第 n は「その月の (日 - 1) / 7 + 1 番目」
struct NthWeekday {
    WeekdayMask weekdays;
    std::uint8_t nths;
};

// n 週ごと: 基準日(その曜日)から weeks 週ごと。基準日より前にも同じ間隔で続く
struct EveryNWeeks {
    Date anchor;
    int weeks;
};

using Rule = std::variant<Weekly, NthWeekday, EveryNWeeks>;

struct Item {
    std::string code;        // 記号(例: "K")
    std::string name;        // 名前(UTF-8。例: "可燃ごみ")
    std::string short_name;  // 画面に出す名前(例: "可燃")。省けば名前の先頭 2 文字(ADR-0026)
    std::string icon;        // アイコンの名前(kIconNames のどれか。省けば空 = アイコンなし)
};

// ルールのデータで使えるアイコンの名前(画面の側に同じ名前の絵がある。phase08 の Addendum)
inline constexpr std::string_view kIconNames[] = {"fire", "bottle", "bulb", "branch"};

struct ItemRule {
    std::string item;  // Item::code
    Rule rule;
    std::uint16_t months = 0;           // 特定の月だけ。月の集合(ビット m、m = 1〜12)。0 なら全部の月
    std::optional<Date> from = {};      // この日から(その日を含む)
    std::optional<Date> until = {};     // この日まで(その日を含む)
};

// 表の期間(両端を含む)。自治体の表が決めている範囲
struct Period {
    Date from;
    Date until;
};

// 日付の例外。Skip で items が空なら、その日の全品目を取り消す
struct Exception {
    enum class Kind { Skip, Add };
    Kind kind;
    Date date;
    std::vector<std::string> items;
};

struct Schedule {
    std::vector<Item> items;  // この順で品目を返す
    std::vector<ItemRule> rules;
    std::vector<Exception> exceptions;
    std::optional<Period> period = {};  // なければ期限なし
};

// ルールが日付に当たるか(例外は見ない)
bool matches(const Rule& rule, Date date);
// 月と期間の条件も見る
bool matches(const ItemRule& rule, Date date);

// 日付の品目の記号の一覧(Schedule::items の順)。ルールに当たる品目から Skip を除き、Add を足す
std::vector<std::string> items_on(const Schedule& schedule, Date date);

// from(その日を含む)から max_days 日のうちで、item が収集される最初の日。なければ nullopt
std::optional<Date> next_collection(const Schedule& schedule, std::string_view item, Date from, int max_days = 366);

// ルールのテキスト(1 行 1 ルール。書式は src/core/src/collection_parse.cpp の先頭と ADR-0022、ADR-0026)を読む。
// 誤りがあれば、行番号(1 から)と理由を kMaxErrors 個まで返す(そこで読むのをやめる)。誤りが 1 つでもあれば schedule は使わない
inline constexpr std::size_t kMaxErrors = 20;  // 誤りだらけの表で、本体のメモリを使い切らないように
struct ParseError {
    int line;
    std::string message;
};

struct ParseResult {
    Schedule schedule;
    std::vector<ParseError> errors;
    bool ok() const { return errors.empty(); }
};

ParseResult parse_schedule(std::string_view text);

// ルールを読んだ結果のログの行(3 ターゲットで同じ形。phase08a Step 0 の決めること 5):
//   "kyou-board rules: 4 items, 4 rules, 2 exceptions"
//   誤りがあれば 1 つごとに "kyou-board rules: error line 2: unknown weekday 'tueday' ..."
std::vector<std::string> rules_log_lines(const ParseResult& result);

}  // namespace kyou::collection
