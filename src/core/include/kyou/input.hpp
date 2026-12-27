#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace kyou {

// ボタンのイベント(ADR-0005)。3 ターゲットで同じ型にする:
//   ホスト = キー、QEMU = UART のコマンド、実機 = GPIO のボタン(外付けの 2 個と BOOT)と UART のコマンド
enum class ButtonAction { Press, Release };
enum class InputSource { Key, Uart, Gpio };

// どのボタンか(REQ-007)。どの画面でも同じ意味を持つ。出どころとは別に持つ
//   Minus = 左(SW2)・ホストの ←、Plus = 右(SW1)・ホストの →、Enter = 右上(BOOT)・ホストの Enter
enum class ButtonId { Minus, Plus, Enter };

struct ButtonEvent {
    ButtonAction action;
    InputSource source;
    ButtonId id;
};

// GPIO の読み値のチャタリングを除く。kSamplePeriodMs ごとに読み値を渡し、
// 今と違う値が kStableSamples 回続いたら変化とみなす(phase05 Step 0 の推奨 2)
class Debouncer {
public:
    static constexpr int kSamplePeriodMs = 10;
    static constexpr int kStableSamples = 3;

    explicit Debouncer(bool pressed = false) : stable_(pressed) {}

    // 読み値(押されていれば true)を渡す。変化が決まったときだけ、押下か解放を返す
    std::optional<ButtonAction> sample(bool pressed);
    bool pressed() const { return stable_; }

private:
    bool stable_;
    int count_ = 0;  // stable_ と違う値が続いた回数
};

// UART から届いたバイトを 1 行ずつにまとめる。CR は無視し、LF で行を返す。
// 空の行は返さない。kMaxLine を超えた分は捨てる
class LineBuffer {
public:
    static constexpr std::size_t kMaxLine = 64;
    std::optional<std::string> push(char c);

private:
    std::string line_;
};

// UART のコマンドの 1 行を、出どころ Uart のイベントにする: "btn <minus|plus|enter> <press|release>"
// (前後の空白は無視)。それ以外は nullopt
std::optional<ButtonEvent> parse_uart_command(std::string_view line);

// ログの行(3 ターゲットで同じ形。sim-test はこの文字列で判定する。phase05a Step 0 の決めること 2)
//   "kyou-board input: enter press (uart)"
std::string input_message(const ButtonEvent& event);
//   "kyou-board uart: unknown command 'xyz'"
std::string unknown_command_message(std::string_view line);

}  // namespace kyou
