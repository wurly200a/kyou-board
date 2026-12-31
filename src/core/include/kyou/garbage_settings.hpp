#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "kyou/area_table.hpp"
#include "kyou/collection.hpp"
#include "kyou/storage.hpp"

// ゴミ出しの設定(REQ-015、phase13): 今と次の年の表、知らせる時刻。保存の形と、起動時の読み込み
namespace kyou::reminder {

// 知らせる時刻(JST の 0:00 からの分)。前の晩は evening_from〜24:00、当日の朝は morning_from〜morning_until(終わりを含まない)。
// evening・morning を切ると、その知らせだけを出さない。「済み」の対象の日は、切っていても同じ時刻で決まる
struct Hours {
    int evening_from = 20 * 60;
    int morning_from = 6 * 60;
    int morning_until = 9 * 60;
    bool evening = true;
    bool morning = true;
    bool operator==(const Hours&) const = default;
};

// 30 分刻みで、前の晩は 17:00〜23:30、当日の朝は 4:00〜12:00 の中
bool valid(const Hours& hours);

// 保存する文字列: "v1 evening=20:00 morning=06:00-09:00"。切った知らせは後ろに " evening-off" " morning-off"
inline constexpr std::string_view kHoursKey = "hours";
std::string encode_hours(const Hours& hours);
// 知らない版・形の違うもの・範囲の外は nullopt
std::optional<Hours> decode_hours(std::string_view text);

// 保存する表: 1 行目が "v1"、2 行目からルールのテキスト(kyou/collection.hpp)
inline constexpr std::string_view kTableKey = "table";
inline constexpr std::string_view kNextTableKey = "table-next";
std::string encode_table(std::string_view rules);
// 知らない版は nullopt
std::optional<std::string_view> decode_table(std::string_view text);

// 保存してある表のルールのテキスト。なければ空
struct SavedTables {
    std::string current;
    std::string next;
    bool operator==(const SavedTables&) const = default;
};
// today に次の表が始まっていれば、それを current にして返す(保存した中身は変えない)
SavedTables read_tables(Storage* storage, std::optional<collection::Date> today);
Hours read_hours(Storage* storage);  // 保存していない・読めないときは既定

// 設定画面からの変更。ないものは今のまま。表は 2 つを組で置き換えるので、
// ページを開いている間に次の表が始まっても、保存で新しい表が古い表に戻ることはない
struct Change {
    std::optional<SavedTables> tables;
    std::optional<Hours> hours;
};
enum class SaveError {
    None,
    Table,    // 今の表が check_table を通らない
    Next,     // 次の表が通らない
    Order,    // 次の表が、今の表より後に始まらない
    Storage,  // 書けなかった
};
// 全部を検査してから書く。効くのは次の起動から
SaveError save(Storage* storage, const Change& change);

struct Settings {
    enum class State {
        Ready,
        Unset,  // 品目が 1 つもない(まだ設定していない)
        Error,  // 表を読めない
    };
    // 1 つの表を読んだ結果から。時刻は既定のまま
    Settings(const collection::ParseResult& table);

    State state;
    collection::Tables tables;
    Hours hours;
};

struct LoadedSettings {
    Settings settings;
    std::vector<std::string> log;
};

// 保存した表と時刻を読む。表を保存していなければ initial。本体では空で、Unset になる(PC 版は見本の表を渡す)。
// 保存した表が読めないときは、違う地域の日を知らせないように、initial には戻さず Error にする
LoadedSettings load_settings(Storage* storage, const collection::ParseResult& initial = {});

}  // namespace kyou::reminder
