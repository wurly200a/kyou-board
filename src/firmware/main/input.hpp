#pragma once

#include "driver/gpio.h"
#include "kyou/led.hpp"

namespace kyou::fw {

// 外付けの部品のピン(ADR-0020、docs/hw/breadboard.toml)
constexpr gpio_num_t kBootGpio = GPIO_NUM_0;      // ボード上の BOOT ボタン(押すと Low)
constexpr gpio_num_t kButtonGpio = GPIO_NUM_21;   // 外付けのタクトスイッチ SW1(GND へ。内蔵プルアップ、押すと Low)
constexpr gpio_num_t kButton2Gpio = GPIO_NUM_19;  // 外付けのタクトスイッチ SW2(同上。REQ-114)
constexpr gpio_num_t kLedGpio = GPIO_NUM_32;      // 外付けの LED(470 Ω を通して GND へ。High で点灯)

// LED の代わり: ログに 1 行出す(QEMU。phase05a)
class LogLed : public Led {
public:
    void set(bool on) override;
};

// 外付けの LED(実機)。GPIO を動かし、ログの行も出す(実機のモニタと QEMU で同じ行を見られる。phase05b Step 0 の決めること 4)
class GpioLed : public LogLed {
public:
    void open();
    void set(bool on) override;
};

// 入力のタスクを始める(phase05a Step 0 の決めること 3)。10 ms ごとに:
//   - UART0 の受信を待たずに読み、行にまとめて "btn press" / "btn release" をボタンのイベントにする(ADR-0005)
//   - on_board なら BOOT ボタンと外付けのボタン 2 個を読み、それぞれチャタリングを除いてボタンのイベントにする。
//     QEMU では GPIO を読まない・動かさない(LED はログだけ)
// イベントはログに 1 行出し、押下のたびに LED を反転する
void start_input(bool on_board);

}  // namespace kyou::fw
