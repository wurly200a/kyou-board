#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "kyou/collection.hpp"

// リマインダーのアプリ層(phase08。ADR は phase08a の close で設計書に書く)。
// 今の時刻・収集ルール・「済み」の状態から、画面に出す中身と LED を決める純粋なロジック。文字列はここで作り、
// 画面(src/ui)は描くだけ(phase08a Step 0 の決めること 3)。通知と「済み」は phase08b(Step 0 の決めること 1・2):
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

// 今の知らせ。Evening = 4 行目を反転の帯、Morning = 「今日」の行を反転の帯
enum class Notify { None, Evening, Morning };
// LED。点滅の点灯・消灯の切り替えは各ターゲットのループが行う(0.5 秒点灯・0.5 秒消灯)
enum class LedMode { Off, Blink };

struct View {
    std::string header;   // 1 行目: "12/16(水) 15:00"。未同期は "--/--(-) --:--"
    bool show_days = false;  // true なら今日・明日の行を出す。false なら代わりに message(未同期、ルールの誤り)
    std::string message;  // 今日・明日の行の代わりに出す文("時刻を合わせています" / "ルールに誤り")。ふだんは空
    DayView today, tomorrow;
    std::string note;  // 4 行目: "次の可燃 12/18(金)"、未同期は "Wi-Fi を確かめて"。知らせ・済みの文。なければ空
    Notify notify = Notify::None;
    LedMode led = LedMode::Off;
    bool operator==(const View&) const = default;
};

// 「済み」の状態(RAM に持つ。保存は phase09)。済みにした収集日を 1 つだけ持つ(同時に対象になるのは 1 日だけ)。
// 日が過ぎたら見ないだけで、次に済みにしたときに上書きする
struct DoneState {
    std::optional<std::chrono::year_month_day> date;
    bool operator==(const DoneState&) const = default;
};

// rules: 埋め込んだルールを読んだ結果。誤りがあれば品目を出さない。未同期・ルールの誤りのときは知らせない
View make_view(const collection::ParseResult& rules, std::optional<std::chrono::sys_seconds> now,
               const DoneState& done);
// 08a の表示だけ(知らせ・「済」なし)。phase08b Step 3 で各ターゲットを上の形に移したら消す
View make_view(const collection::ParseResult& rules, std::optional<std::chrono::sys_seconds> now);

// ボタンの意味(どの物理ボタンをどれにするかは各ターゲットのループで決める)
enum class Button { Done, Undo };

struct ButtonResult {
    bool changed = false;  // 「済み」の状態を変えたか
    std::string log;       // ログの 1 行: "kyou-board reminder: done 2026-12-17" など
};

// ボタンの押下で「済み」の状態を変える。対象の日がない時刻、品目のない日、未同期では何もしない(ログだけ)
ButtonResult on_button(const collection::ParseResult& rules, std::optional<std::chrono::sys_seconds> now, Button button,
                       DoneState& done);

}  // namespace kyou::reminder
