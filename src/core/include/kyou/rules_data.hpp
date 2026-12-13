#pragma once

#include <string_view>

namespace kyou {

// ビルド時に埋め込んだ収集ルールのデータ(src/rules/default.rules の中身。ADR-0026)。
// 実装はターゲットごと: ホスト = CMake が生成するソース(src/host/CMakeLists.txt)、ファームウェア = EMBED_TXTFILES(src/firmware/main/rules_data.cpp)
std::string_view default_rules_text();

}  // namespace kyou
