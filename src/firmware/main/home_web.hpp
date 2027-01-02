#pragma once

#include <string>

#include "kyou/feature_settings.hpp"
#include "kyou/storage.hpp"

namespace kyou::fw {

// 家のネットワークから開く設定画面の Web サーバ(REQ-008、REQ-014。phase12b Step 4)。ページのほかは、必ずログインを通す。
// ここで動くのは Web サーバのタスク。保存した設定は次の起動で読むので、動いているアプリのデータには触らない。
// 消す・再起動するのは app_main に頼む(take_web_request)。本体のパスワード、ログインの印、Wi-Fi の名前はログに出さない
struct HomeWeb {
    Storage* storage = nullptr;  // nullptr なら、保存は失敗する
    Storage* logins = nullptr;   // ログインしている端末。本体のパスワードと同じ領域。nullptr なら、再起動すると切れる
    features::Items known;       // この版で使える機能(既定の順)
    std::string password;        // 本体のパスワード
    std::string wifi_name;
};
bool start_home_web(HomeWeb config);  // 始められなければ false
void stop_home_web();                 // QEMU で初期設定のページに替えるとき(同じポートを使うため)

enum class WebRequest { None, Restart, EraseAll };
WebRequest take_web_request();  // 前に呼んだあとに頼まれたこと。応答が届くのを少し待ってから行う

}  // namespace kyou::fw
