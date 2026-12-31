#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "kyou/collection.hpp"
#include "kyou/garbage_settings.hpp"
#include "kyou/notice.hpp"

// リマインダーのアプリ層(phase08。ADR は phase08a の close で設計書に書く)。
// ゴミ出しの、今の時刻・収集ルール・「済み」の状態から、画面に出す中身と知らせを決める純粋なロジック。文字列はここで作り、
// 画面(src/ui)は描くだけ(phase08a Step 0 の決めること 3)。通知と「済み」は phase08b(Step 0 の決めること 1・2)。
// 時刻は既定の値で、設定で変えられる(kyou::reminder::Hours。phase13):
//   時刻(JST)      対象の日  知らせ(対象の日に品目があり、済みでないとき)  「済み」・取り消し
//   20:00〜24:00    翌日      前の晩(Evening)                              翌日に対して
//   0:00〜6:00      当日      なし                                          当日に対して
//   6:00〜9:00      当日      当日の朝(Morning)                            当日に対して
//   9:00〜20:00     —         なし                                          何もしない
// 境目は始まりを含み、終わりを含まない。「済み」は収集日に付ける(前の晩に済みにすると翌朝も知らせない)
namespace kyou::reminder {

enum class Icon { None, Fire, Bottle, Bulb, Branch };

// ルールのデータのアイコンの名前(kyou::collection::kIconNames)から。知らない名前と空は None
Icon icon_from_name(std::string_view name);

struct ItemView {
    std::string name;  // 表示名(漢字 2 文字。ルールの short=)
    Icon icon = Icon::None;
    bool operator==(const ItemView&) const = default;
};

struct DayView {
    std::vector<ItemView> items;  // 空なら画面は「なし」
    bool done = false;            // 「済み」にした日。画面は行の右端に「済」
    bool operator==(const DayView&) const = default;
};

struct View {
    std::string header;   // 1 行目: "12/16(水) 15:00"。未同期は "--/--(-) --:--"
    bool show_days = false;  // true なら今日・明日の行を出す。false なら代わりに message(未同期、ルールの誤り、設定する前)
    std::string message;  // 今日・明日の行の代わりに出す文("時刻を合わせています" / "ルールに誤り" / "ゴミの日が未設定")。ふだんは空
    std::string message_more;  // message の続き(次の行)。なければ空
    DayView today, tomorrow;
    std::string note;  // 4 行目: "次の可燃 12/18(金)"、未同期は "Wi-Fi を確かめて"。済みの間は "右上で取り消し"、次の年の表が要るときは "4月からの分を設定"。なければ空。知らせの帯はこの行に重なる
    bool operator==(const View&) const = default;
};

// 「済み」の状態。保存は App が行う(kyou/saved_state.hpp。REQ-006)。済みにした収集日を 1 つだけ持つ(同時に対象になるのは 1 日だけ)。
// 日が過ぎたら見ないだけで、次に済みにしたときに上書きする
struct DoneState {
    std::optional<std::chrono::year_month_day> date;
    bool operator==(const DoneState&) const = default;
};

// 表に誤りがあるとき、まだ設定していないときは、品目の代わりに文を出す
View make_view(const Settings& settings, std::optional<std::chrono::sys_seconds> now,
               const DoneState& done = {});

// 今の知らせ(REQ-002): "明日 資源・枝木" / "今日 資源・枝木"。知らせのない時刻、品目のない日、「済み」の日、
// 切ってある知らせ、未同期・ルールの誤り・設定する前は nullopt
std::optional<Notice> make_notice(const Settings& settings, std::optional<std::chrono::sys_seconds> now,
                                  const DoneState& done = {});

// "2026-12-17"(ログと保存の形)
std::string iso_date(std::chrono::year_month_day d);

// Enter の押下で「済み」と取り消しを切り替える(REQ-003)。対象の日がない時刻、品目のない日、未同期では何もしない(ログだけ)。
// ログの行は "kyou-board reminder: done 2026-12-17" など
EnterResult on_enter(const Settings& settings, std::optional<std::chrono::sys_seconds> now, DoneState& done);

}  // namespace kyou::reminder
