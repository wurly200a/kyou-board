#pragma once

#include <string>

#include "kyou/storage.hpp"
#include "kyou/ui/ui.hpp"

namespace kyou::fw {

// Wi-Fi の初期設定(REQ-012。phase12a)。アプリのループの前に呼ぶ。戻ったときは、設定した Wi-Fi につないでいる(つなぎ直しを続ける)。
//   設定がない・つながらなかった: 周りの Wi-Fi を 1 回探してからアクセスポイントになり、案内の画面とページを出す。保存されたら再起動する
//   保存したばかり: 確認中の画面を出し、つながったら確認済みとして保存して戻る。60 秒つながらなければ、失敗を残して再起動する
//   確認済み: つなぎ始めて、すぐに戻る
// 呼ぶタスクは見張り(watch_this_task)に入れておく。ui・sink は nullptr でもよい
enum class SetupTarget {
    Board,
    // QEMU には Wi-Fi がないので、UART のコマンド("setup start"、"setup offline")で始め、open_eth で画面とページだけを確かめる。
    // 一覧と本体のパスワードは架空の決まった値
    Qemu,
    QemuOffline,  // つながらない Wi-Fi のまね。待つ時間は 4 倍の速さで進める
};
void run_setup(ui::Ui* ui, ui::DisplaySink* sink, SetupTarget target);

// 設定画面に使う値(REQ-014)。run_setup のあとに呼ぶ(実機では、Wi-Fi が動いていないと乱数が十分でない)。ログに出さない
struct HomeAccess {
    std::string password;   // 本体のパスワード。なければ作って保存する
    Storage* storage;       // 本体のパスワードを置いた領域。使えなければ nullptr
    std::string wifi_name;  // つないでいる Wi-Fi の名前
};
HomeAccess home_access(bool on_board);

}  // namespace kyou::fw
