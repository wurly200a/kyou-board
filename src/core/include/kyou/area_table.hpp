#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "kyou/collection.hpp"

// 使う人が入れる、1 年分のゴミの日の表(REQ-015、phase13)。中身はルールのテキスト(kyou/collection.hpp)。
// 保存する前の検査、1 年の一覧、次の年の表への切り替え
namespace kyou::collection {

inline constexpr std::size_t kMaxTableBytes = 3900;  // NVS の文字列 1 つに入る大きさ(phase12、phase13 Step 0 で確認)
inline constexpr std::size_t kMaxItems = 12;
inline constexpr int kMaxPeriodDays = 500;  // 調べた中でいちばん長い表は 15 か月(455 日)
inline constexpr int kRemindDays = 30;      // 終わりの何日前から、次の表を促すか

// 保存を止めずに気づかせること
struct Warning {
    enum class Kind {
        NoCollection,       // 期間の中に 1 日も収集日がない品目
        OutsidePeriod,      // 期間の外の例外
    };
    Kind kind;
    std::string item;          // NoCollection のとき Item::code
    std::optional<Date> date;  // OutsidePeriod のとき
};

// 一覧の 1 日。収集があるか、いつもと違う日だけを並べる
struct ListedDay {
    Date date;
    std::uint16_t items;  // ビット i が Schedule::items[i]。500 日分を本体のメモリに持つので、記号の文字列にはしない
    bool changed;         // 例外で、いつもの曜日と変わった日
};

struct TableCheck {
    Schedule schedule;
    std::vector<ParseError> errors;  // 1 つでもあれば保存しない。行のない誤り(大きさ、品目の数、期間)は line = 0
    std::vector<Warning> warnings;   // errors がないときだけ調べる
    std::vector<ListedDay> days;     // 1 年の一覧(list_days)。errors がないときだけ
    bool ok() const { return errors.empty(); }
};

// 保存してよい表か。ルールの誤りに加えて、大きさ、品目の数、期間があるかを見る
TableCheck check_table(std::string_view text);

// 表の期間の一覧(日付の順)。期間がなければ空。品目は 16 個まで(check_table は kMaxItems まで)
std::vector<ListedDay> list_days(const Schedule& schedule);

// 今の表と、次の表。日付ごとに、どちらを使うかを決める
class Tables {
public:
    explicit Tables(Schedule current, std::optional<Schedule> next = std::nullopt);

    // 次の表の始まりの日からは次の表。今の表の期間を過ぎても、次の表が始まるまでは今の表を使い続ける
    const Schedule& on(Date date) const;
    // この日に次の表へ移っているか(今の表を片づけてよい)
    bool moved_to_next(Date today) const;
    // 終わりが近い(または過ぎた)のに次の表がないとき、次の表の始まりの日
    std::optional<Date> next_needed(Date today) const;

private:
    Schedule current_;
    std::optional<Schedule> next_;
};

}  // namespace kyou::collection
