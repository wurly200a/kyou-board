#pragma once

#include <string_view>

namespace kyou {

// JSON の入れ子が max 段までか(文字列の中のかっこは数えない)。
// cJSON は入れ子を再帰で読むので、深いものを渡すとタスクのスタックがあふれて再起動する。Web から受けた本文は、読む前にこれで確かめる
constexpr bool shallow_json(std::string_view json, int max = 8) {
    int depth = 0;
    bool in_string = false;
    for (std::size_t i = 0; i < json.size(); i++) {
        const char c = json[i];
        if (in_string && c == '\\') i++;
        else if (c == '"') in_string = !in_string;
        else if (in_string) continue;
        else if (c == '[' || c == '{') {
            if (++depth > max) return false;
        } else if (c == ']' || c == '}') depth--;
    }
    return true;
}

}  // namespace kyou
