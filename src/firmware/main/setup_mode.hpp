#pragma once

#include "kyou/ui/ui.hpp"

namespace kyou::fw {

// 初期設定と、保存した Wi-Fi の確認(REQ-012。phase12a Step 3)。アプリのループの代わりに回る。
//   設定がない・つながらなかった: 案内の画面とページを出す。ページで保存されたら再起動する
//   保存したばかり: 確認中の画面を出し、つながったら確認済みとして保存して戻る。60 秒つながらなければ、失敗を残して再起動する
//   確認済み: 何もせずに戻る
// まだ QEMU の UART のコマンド("setup start"、"setup offline")でだけ動く。実機のアクセスポイントは phase12a Step 4 でつなぐ。
// offline = つながらない Wi-Fi のまね。待つ時間は 4 倍の速さで進める。ui・sink は nullptr でもよい
void run_setup_on_qemu(ui::Ui* ui, ui::DisplaySink* sink, bool offline);

}  // namespace kyou::fw
