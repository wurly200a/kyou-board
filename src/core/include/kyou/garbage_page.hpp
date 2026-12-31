#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "kyou/garbage_settings.hpp"

// 設定画面で、ゴミの日の表と知らせる時刻をやり取りする JSON(REQ-015、phase13 Step 3)。どれも、ログインしていなければ 401 {"error":"login"}。
//   GET  /api/garbage       → {"today":"2027-03-10","table":"period ...","next":"","hours":{...}}
//                             表はルールのテキスト(kyou/collection.hpp)。なければ空。次の表が始まっていれば、それを table に入れて返す。
//                             today は、時刻が合っていなければ空
//   POST /api/garbage/check ← {"table":"..."}
//                           → {"errors":[{"line":2,"message":"..."}],"warnings":[{"kind":"no-collection","item":"A"}],
//                              "days":[["2027-04-02",5,false]]}   days は [日付, 品目, いつもと違う日か]。
//                             品目は item の行の順のビット(1 つめが 1、2 つめが 2、3 つめが 4)
//                             warnings の kind: no-collection(item)、outside-period(date)、no-glyph(item。画面に出ない字がある)
//   POST /api/garbage       ← {"table":"...","next":"...","hours":{...}}  → {"ok":true}(このあと再起動)
//                             / 400 {"error":"json"|"table"|"next"|"order"} / 500 {"error":"storage"}
//                             table と next は組で置き換える(next が空なら、次の表はなくなる)。table を送らなければ表は、hours を送らなければ時刻は、今のまま
//   hours: {"evening":{"on":true,"from":"20:00"},"morning":{"on":true,"from":"06:00","until":"09:00"}}
namespace kyou::garbage_page {

inline constexpr std::size_t kMaxBody = 10240;  // 3,900 バイトの表 2 つと、JSON にしたときに増える分(改行など)

std::string state_json(const reminder::SavedTables& tables, const reminder::Hours& hours, std::optional<collection::Date> today);

// JSON でない、項目がない、型が違う、UTF-8 でないときは nullopt
std::optional<std::string> parse_check(std::string_view json);
std::optional<reminder::Change> parse_change(std::string_view json);

// shows: その文字列の字が、全部画面に出せるか
std::string check_json(const collection::TableCheck& check, const std::function<bool(const std::string&)>& shows);

// "table"、"next"、"order"、"storage"。None は空
std::string_view error_code(reminder::SaveError error);

}  // namespace kyou::garbage_page
