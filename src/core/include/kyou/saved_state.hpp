#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "kyou/reminder.hpp"

// 「済み」の状態を保存する文字列(phase09 Step 0 の決めること 3)。先頭は形式の版。
//   "v1 done=2026-12-17"   済みにした収集日
//   "v1 done="             済みなし(取り消したあと)
namespace kyou::reminder {

inline constexpr std::string_view kStateKey = "state";

std::string encode_state(const DoneState& state);
// 知らない版・形の違うもの・ない日付(2026-02-30 など)は nullopt
std::optional<DoneState> decode_state(std::string_view text);

}  // namespace kyou::reminder
