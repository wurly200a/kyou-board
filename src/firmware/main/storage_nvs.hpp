#pragma once

#include "kyou/storage.hpp"

namespace kyou::fw {

// 保存先の実装: NVS(名前空間 "kyou"。パーティションは partitions.csv の nvs(既定)か wifi_cfg。REQ-006、phase09)。
// QEMU でも実機でも同じ。QEMU ではフラッシュイメージのファイルに書かれる
class NvsStorage : public Storage {
public:
    explicit NvsStorage(const char* partition = "nvs") : partition_(partition) {}
    std::optional<std::string> read(std::string_view key) override;
    bool write(std::string_view key, std::string_view value) override;

private:
    const char* partition_;
};

// NVS を初期化する。Wi-Fi も NVS を使うので、ネットワークより前に 1 回だけ呼ぶ。
// 空きページがない・版が新しいときは、消して初期化し直す(失うのは「済み」・予定の記録・画面の設定。ログに出す)。
// それでも使えなければ false。アプリは保存なしで動き続ける(Wi-Fi を使うなら、その開始で止まる)
bool init_nvs();
// 「済み」・予定・画面の設定を、中身が残らないように、領域ごと消す(設定画面の「すべて消す」)。このあとは再起動する
bool erase_nvs();

// Wi-Fi の設定と本体のパスワードの保存場所(phase12a)。初期設定に戻すときに、ほかの保存を残してここだけを消す
inline constexpr const char* kWifiPartition = "wifi_cfg";
// 初期化する。壊れているときは消して初期化し直す(初期設定からやり直しになる。ログに出す)。使えなければ false
bool init_wifi_nvs();
// 中身が残らないように、領域を丸ごと消す。このあとは再起動する
bool erase_wifi_nvs();

}  // namespace kyou::fw
