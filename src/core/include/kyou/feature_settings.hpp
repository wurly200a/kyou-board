#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "kyou/storage.hpp"

// 機能の有効・無効と、画面の並びの設定(REQ-008。phase12b Step 0 の決めること 2〜4)。
// 並びのいちばん上の、有効な機能がふだんの画面になる。情報の画面はここに入れず、いつも最後に出す
namespace kyou::features {

struct Item {
    std::string id;  // "garbage"、"meals" など。英小文字・数字・ハイフンで 16 字まで
    bool on = true;
    bool operator==(const Item&) const = default;
};
using Items = std::vector<Item>;

// 保存する文字列: "v1 meals=on garbage=off"。並びがそのまま画面の順。
// 読めない項目は無視する。知らない版は nullopt(何も設定していないものとして扱う)
inline constexpr std::string_view kKey = "features";
std::string encode(const Items& items);
std::optional<Items> decode(std::string_view text);

// known: この版で使える機能を、既定の順と既定の有効・無効で並べたもの。
// 保存した並びから使える機能だけを取り出し、保存した中にない機能は最後に足す。何も保存していなければ known のまま
Items arrange(const std::optional<Items>& saved, const Items& known);

enum class Error {
    None,
    Mismatch,  // known と同じ機能がちょうど 1 つずつ入っていない
    AllOff,    // 全部が無効
};
Error check(const Items& chosen, const Items& known);

// 保存する並びを作る。この版では使えない機能(go-han を入れずにビルドしたときなど)の設定は、最後に残す
Items merge(const Items& chosen, const std::optional<Items>& saved);

// storage が nullptr・読めないときは nullopt
std::optional<Items> load(Storage* storage);

}  // namespace kyou::features
