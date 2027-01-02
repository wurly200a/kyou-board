#pragma once

#include <optional>

#include "kyou/meals_board.hpp"
#include "kyou/weather_board.hpp"

namespace kyou::fw {

// 外から取ってくるもの。1 つの専用のタスクが順番に取るので、HTTPS を同時に 2 本張らない(メモリの山が重ならない。phase14 Step 0)。
//   go-han の予定(REQ-010): 5 分ごと(失敗したら 1 分後)と、日付が変わったとき
//     実機: ビルド時に .env.local から渡した接続先(https だけ)。なければ取らない
//   天気予報(REQ-017): 1 時間ごと(失敗したら 10 分後)。気象庁の予報 JSON
//   QEMU: どちらも、コンテナの中の模擬サーバ(http://10.0.2.2:8080)に固定。.env.local の値は使わない
// ログ: "kyou-board gohan: off"、"kyou-board gohan: fetched in 812 ms (heap min 180000)"、"kyou-board gohan: failed (...)"。
// 天気は "kyou-board weather: ..." で同じ形。接続先・トークン・名前・予定・地域は出さない

// go-han の接続先があるか(QEMU ではいつもある)。なければ、この版では go-han を使えない
bool gohan_available(bool on_qemu);

// 何を取るか
struct FetchPlan {
    bool gohan = false;
    std::optional<weather::Area> weather;
};
// 取れるもの。両方ないと、タスクを作らない。時刻が合ってから取り始める(証明書の期限を確かめるため)
struct Fetching {
    bool gohan = false;
    bool weather = false;
};
Fetching start_fetch(bool on_qemu, const FetchPlan& plan);

// 前に呼んだあとに届いた、いちばん新しい結果。なければ nullopt。待たない
std::optional<meals::Fetched> take_gohan_result();
struct WeatherResult {
    std::optional<weather::Forecast> forecast;  // 取れなければ nullopt
};
std::optional<WeatherResult> take_weather_result();

// 次の時刻を待たずに取る(QEMU の UART のコマンド "gohan fetch"、"weather fetch")。有効でなければ何もしない
void fetch_gohan_now();
void fetch_weather_now();

// 取得のタスクのスタックの残りの最小(バイト)。タスクがなければ 0
unsigned fetch_stack_free();

}  // namespace kyou::fw
