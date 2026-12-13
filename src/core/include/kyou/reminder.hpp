#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "kyou/collection.hpp"

// リマインダーのアプリ層(phase08。ADR は phase08a の close で設計書に書く)。
// 今の時刻・収集ルールから、画面に出す中身を決める純粋なロジック。文字列はここで作り、画面(src/ui)は描くだけ
// (phase08a Step 0 の決めること 3)。08b で通知と「済み」を足す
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
    bool operator==(const DayView&) const = default;
};

struct View {
    std::string header;   // 1 行目: "12/16(水) 15:00"。未同期は "--/--(-) --:--"
    bool show_days = false;  // true なら今日・明日の行を出す。false なら代わりに message(未同期、ルールの誤り)
    std::string message;  // 今日・明日の行の代わりに出す文("時刻を合わせています" / "ルールに誤り")。ふだんは空
    DayView today, tomorrow;
    std::string note;  // 4 行目: "次の可燃 12/18(金)"、未同期は "Wi-Fi を確かめて"。なければ空
    bool operator==(const View&) const = default;
};

// rules: 埋め込んだルールを読んだ結果。誤りがあれば品目を出さない
View make_view(const collection::ParseResult& rules, std::optional<std::chrono::sys_seconds> now);

}  // namespace kyou::reminder
