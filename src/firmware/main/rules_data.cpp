// 収集ルールのデータ(src/rules/default.rules を EMBED_TXTFILES で埋め込んだもの。ADR-0026)
#include "kyou/rules_data.hpp"

extern "C" {
extern const char default_rules_start[] asm("_binary_default_rules_start");
extern const char default_rules_end[] asm("_binary_default_rules_end");
}

namespace kyou {

// EMBED_TXTFILES は末尾に NUL を 1 つ足すので、その分を除く
std::string_view default_rules_text() { return {default_rules_start, std::size_t(default_rules_end - default_rules_start - 1)}; }

}  // namespace kyou
