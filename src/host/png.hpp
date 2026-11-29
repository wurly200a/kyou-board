#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "kyou/ui/display.hpp"

namespace kyou::host {

// 1bit のフレームを、scale 倍(最近傍)の 1bit グレースケール PNG にする。
// 圧縮は zlib の無圧縮ブロック(外部ライブラリなし)。同じ入力からは同じバイト列
std::vector<uint8_t> encode_png(const ui::Frame& frame, int scale);

bool write_file(const std::string& path, const std::vector<uint8_t>& bytes);

}  // namespace kyou::host
