#pragma once

#include "kyou/storage.hpp"

namespace kyou::fw {

// 保存先の実装: NVS(名前空間 "kyou"。パーティションは partitions.csv の nvs。REQ-006、phase09)。
// QEMU でも実機でも同じ。QEMU ではフラッシュイメージのファイルに書かれる
class NvsStorage : public Storage {
public:
    std::optional<std::string> read(std::string_view key) override;
    bool write(std::string_view key, std::string_view value) override;
};

// NVS を初期化する。Wi-Fi も NVS を使うので、ネットワークより前に 1 回だけ呼ぶ。
// 空きページがない・版が新しいときは、消して初期化し直す(失うのは「済み」だけ。ログに出す)。
// それでも使えなければ false。アプリは保存なしで動き続ける(Wi-Fi を使うなら、その開始で止まる)
bool init_nvs();

}  // namespace kyou::fw
