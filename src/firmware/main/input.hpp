#pragma once

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "kyou/input.hpp"
#include "kyou/led.hpp"

namespace kyou::fw {

// 外付けの部品のピン(ADR-0020、docs/hw/breadboard.toml)
constexpr gpio_num_t kBootGpio = GPIO_NUM_0;      // ボード上の BOOT ボタン(押すと Low)
constexpr gpio_num_t kButtonGpio = GPIO_NUM_21;   // 外付けのタクトスイッチ SW1(GND へ。内蔵プルアップ、押すと Low)
constexpr gpio_num_t kButton2Gpio = GPIO_NUM_19;  // 外付けのタクトスイッチ SW2(同上。REQ-114)
constexpr gpio_num_t kLedGpio = GPIO_NUM_32;      // 外付けの LED(470 Ω を通して GND へ。High で点灯)

// LED の代わり(QEMU): 何もしない。モードの変化のログはアプリが出す(実機と同じ行。phase08b)
class NoLed : public Led {
public:
    void set(bool) override {}
};

// 外付けの LED(実機)
class GpioLed : public Led {
public:
    void open();
    void set(bool on) override;
};

// 入力のタスクを始める(phase05a Step 0 の決めること 3)。10 ms ごとに:
//   - UART0 の受信を待たずに読み、行にまとめて "btn press" / "btn2 press" などをボタンのイベントにする(ADR-0005)
//   - on_board なら BOOT ボタンと外付けのボタン 2 個を読み、それぞれチャタリングを除いてボタンのイベントにする。
//     QEMU では GPIO を読まない・動かさない
// イベントはログに 1 行出し、キューでアプリのループ(app_main)に渡す(phase08b Step 0 の決めること 4)。
// 返すのは LED(実機は GPIO、QEMU は NoLed)。LED に触るのはアプリのループだけ
Led& start_input(bool on_board);

// 入力のタスクのスタックの残りの最小(バイト)。start_input のあとで呼ぶ(U-25)
unsigned input_stack_free();

// キューからイベントを 1 つ取る。wait の間に来なければ false
bool next_event(ButtonEvent& event, TickType_t wait);

}  // namespace kyou::fw
