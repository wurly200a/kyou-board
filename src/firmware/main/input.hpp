#pragma once

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "kyou/input.hpp"
#include "kyou/led.hpp"

namespace kyou::fw {

// ボタンと LED のピン(ADR-0020、docs/hw/breadboard.toml)。ボタンは内蔵プルアップで、押すと Low
constexpr gpio_num_t kMinusGpio = GPIO_NUM_19;  // 左。外付けのタクトスイッチ SW2(GND へ。REQ-114)
constexpr gpio_num_t kPlusGpio = GPIO_NUM_21;   // 右。外付けのタクトスイッチ SW1(同上)
constexpr gpio_num_t kEnterGpio = GPIO_NUM_0;   // 右上。ボード上の BOOT ボタン
constexpr gpio_num_t kLedGpio = GPIO_NUM_32;    // 外付けの LED(470 Ω を通して GND へ。High で点灯)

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
//   - UART0 の受信を待たずに読み、行にまとめて "btn enter press" などをボタンのイベントにする(ADR-0005)
//     QEMU では "gohan fetch"(go-han の予定をすぐ取る)と "weather fetch"(天気予報をすぐ取る)も受ける。
//     "screen off"(1 分たったのと同じにして画面を消す)と、
//     "hang"(画面のループを固まらせて、見張りを確かめる)も同じ(phase11c)
//   - on_board なら 3 個のボタン(− / + / Enter)を読み、それぞれチャタリングを除いてボタンのイベントにする。
//     QEMU では GPIO を読まない・動かさない
// イベントはログに 1 行出し、キューでアプリのループ(app_main)に渡す(phase08b Step 0 の決めること 4)。
// 返すのは LED(実機は GPIO、QEMU は NoLed)。LED に触るのはアプリのループだけ
Led& start_input(bool on_board);

// 入力のタスクのスタックの残りの最小(バイト)。start_input のあとで呼ぶ(U-25)
unsigned input_stack_free();

// キューからイベントを 1 つ取る。wait の間に来なければ false
bool next_event(ButtonEvent& event, TickType_t wait);

// 前に呼んだあとに、QEMU の UART のコマンド "screen off" が来ていれば true
bool take_screen_off_request();
// QEMU の UART のコマンド "hang" が来ていれば true
bool hang_requested();
// 初期設定(phase12a)を確かめる、QEMU の UART のコマンド。前に呼んだあとに来たもの
enum class SetupCommand {
    None,
    Start,    // "setup start": 初期設定か、保存した Wi-Fi の確認を始める
    Offline,  // "setup offline": 同じ。ただし、Wi-Fi につながらないことにする
    Joined,   // "setup joined": スマートフォンが本体につながったことにする
};
SetupCommand take_setup_command();

}  // namespace kyou::fw
