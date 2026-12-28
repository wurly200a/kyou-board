#pragma once

namespace kyou::fw {

// 固まったときの自動の再起動(REQ-021。phase11c)。時間(30 秒)と、時間切れで再起動することは sdkconfig.defaults

// 前に再起動した理由をログに出す: "kyou-board reset: power on" / "watchdog" / "restart" など。起動のときに 1 回呼ぶ
void log_reset_reason();

// 呼んだタスクを見張る。このあとは、30 秒以内ごとに feed_watchdog を呼ぶ
void watch_this_task();
void feed_watchdog();

}  // namespace kyou::fw
