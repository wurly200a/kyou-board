#pragma once

#include <optional>

#include "kyou/meals.hpp"

namespace kyou::fw {

// go-han の予定の取得(REQ-010。phase11b Step 4)。専用のタスクが 5 分ごと(失敗したら 1 分後)と、日付が変わったときに取る。
//   実機: ビルド時に .env.local から渡した接続先(https だけ)。なければ何もしない
//   QEMU: コンテナの中の模擬サーバ(http://10.0.2.2:8080)に固定。.env.local の値は使わない
// ログ: "kyou-board gohan: off"、"kyou-board gohan: fetched in 812 ms (heap min 180000)"、"kyou-board gohan: failed (...)"。
// 接続先・トークン・名前・予定は出さない
struct GohanResult {
    enum class Status { Ok, Failed, Denied };  // Denied = トークンが違う(401・403)
    Status status = Status::Failed;
    std::optional<meals::Plan> plan;  // Ok のときだけ
};

// 時刻が合ってから取り始める(証明書の期限を確かめるため)。有効なら true
bool start_gohan(bool on_qemu);

// 前に呼んだあとに届いた、いちばん新しい結果。なければ nullopt。待たない
std::optional<GohanResult> take_gohan_result();

// 次の時刻を待たずに取る(QEMU の UART のコマンド "gohan fetch")。有効でなければ何もしない
void fetch_gohan_now();

// 取得のタスクのスタックの残りの最小(バイト)。有効でなければ 0
unsigned gohan_stack_free();

}  // namespace kyou::fw
