#pragma once

#include <string>
#include <string_view>

namespace kyou {

// 起動時に出す 1 行のログ。3 ターゲットで同じ形にする(スモークテストはこの文字列で判定する)。
//   例: "kyou-board hello target=host version=0.1.0"
std::string hello_message(std::string_view target, std::string_view version);

}  // namespace kyou
