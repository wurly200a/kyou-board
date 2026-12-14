#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace kyou {

// ボタンのイベント(ADR-0005)。3 ターゲットで同じ型にする:
//   ホスト = キー、QEMU = UART のコマンド、実機 = GPIO のボタン(BOOT と外付けの 2 個)と UART のコマンド
enum class ButtonAction { Press, Release };
// Button = 外付けの 1 個目(SW1)、Button2 = 外付けの 2 個目(SW2。REQ-114)
enum class InputSource { Key, Uart, Boot, Button, Button2 };

// どのボタンか(phase08b Step 0 の決めること 3)。出どころとは別に持つ(UART とホストのキーでも 2 つを区別する)
//   First = SW1・BOOT・ホストの Space・UART の "btn"、Second = SW2・ホストの Backspace・UART の "btn2"
enum class ButtonId { First, Second };

struct ButtonEvent {
    ButtonAction action;
    InputSource source;
    ButtonId id = ButtonId::First;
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

// UART のコマンドの 1 行を解釈する: "btn press" / "btn release"(前後の空白は無視)。それ以外は nullopt
std::optional<ButtonAction> parse_button_command(std::string_view line);

// UART のコマンドの 1 行を、出どころ Uart のイベントにする: "btn press" / "btn release" / "btn2 press" / "btn2 release"
// (前後の空白は無視)。それ以外は nullopt(phase08b)
std::optional<ButtonEvent> parse_uart_command(std::string_view line);

// ログの行(3 ターゲットで同じ形。sim-test はこの文字列で判定する。phase05a Step 0 の決めること 2)
//   "kyou-board input: button press (uart)"。2 つ目のボタンは "kyou-board input: button2 press (uart)"
std::string input_message(const ButtonEvent& event);
//   "kyou-board uart: unknown command 'xyz'"
std::string unknown_command_message(std::string_view line);

}  // namespace kyou
