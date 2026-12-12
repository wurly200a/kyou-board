#pragma once

#include "kyou/led.hpp"

namespace kyou::fw {

// LED の代わり: ログに 1 行出す(QEMU と、外付けの LED のない実機。phase05a)
class LogLed : public Led {
public:
    void set(bool on) override;
};

// 入力のタスクを始める(phase05a Step 0 の決めること 3)。10 ms ごとに:
//   - UART0 の受信を待たずに読み、行にまとめて "btn press" / "btn release" をボタンのイベントにする(ADR-0005)
//   - read_boot なら BOOT ボタン(GPIO0、押すと Low)を読み、チャタリングを除いてボタンのイベントにする。QEMU では読まない
// イベントはログに 1 行出し、押下のたびに LED を反転する
void start_input(bool read_boot);

}  // namespace kyou::fw
