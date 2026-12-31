#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "kyou/feature_settings.hpp"
#include "kyou/garbage_settings.hpp"

// 設定のファイル(REQ-018、phase13 Step 5)。設定画面から書き出し、同じ本体に戻したり、同じ地域の人に渡したりする。
//   {"kind":"kyou-board-settings","version":1,"table":"period ...","next":"...","hours":{...},"features":[{"id":"garbage","on":true}]}
// 項目の形は kyou/garbage_page.hpp と kyou/settings_page.hpp と同じ。ないものは、読み込んだときに今のまま。表がなければ table と next を書かない。
// Wi-Fi、本体のパスワード、go-han の接続先とトークン、「済み」、食事の予定は入れない(人に渡せるように)。
//   GET  /api/export → ファイルの中身
//   POST /api/import ← ファイルの中身 → {"ok":true}(このあと再起動)
//                      / 400 {"error":"file"|"version"|"table"|"next"|"order"} / 500 {"error":"storage"}
namespace kyou::settings_file {

inline constexpr int kVersion = 1;

std::string export_json(const reminder::SavedTables& tables, const reminder::Hours& hours, const features::Items& items);

struct Import {
    enum class Error {
        None,
        File,     // このファイルではない、壊れている、読み込めるものが 1 つもない
        Version,  // 新しい版で書き出したもの
    };
    Error error = Error::None;
    reminder::Change garbage;
    std::optional<features::Items> items;
};
// 知らない項目は無視する
Import parse(std::string_view json);

// 全部を検査してから書く。エラーの名前を返す。保存できたら空。
// ファイルの並びのうち、この版にない機能は残しておき、ファイルにない機能は最後に足す。使える機能が全部切れてしまうなら、並びは変えない
std::string_view save(Storage* storage, const Import& file, const features::Items& known);

}  // namespace kyou::settings_file
