#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace kyou {

// 保存先の HAL(REQ-006、ADR-0006)。短い文字列をキーで読み書きする。何をどんな形で保存するかは、使う側(kyou::reminder)が決める。
// 実装はターゲットごと。失敗しても例外は投げず、使う側は保存なしで動き続ける
class Storage {
public:
    virtual ~Storage() = default;
    // キーがない・読めないときは nullopt
    virtual std::optional<std::string> read(std::string_view key) = 0;
    // 電源を切っても残るところまで書けたら true
    virtual bool write(std::string_view key, std::string_view value) = 0;
};

}  // namespace kyou
