#pragma once

#include <string_view>

namespace kyou::host {

// 架空の地域の表(sample_area.rules の中身。src/host/CMakeLists.txt がソースに埋め込む)。テスト、画面の画像、PC 版で使う
std::string_view sample_area_text();

}  // namespace kyou::host
