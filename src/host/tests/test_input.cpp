#include <gtest/gtest.h>

#include <vector>

#include "kyou/input.hpp"
#include "kyou/led.hpp"

using kyou::ButtonAction;
using kyou::ButtonEvent;
using kyou::InputSource;

// REQ-003(入力の土台): チャタリングで二重に反応しない。今と違う値が 3 回続いたら変化とみなす
TEST(Req003_Debouncer, ChangesAfterThreeEqualSamples) {
    kyou::Debouncer d;
    EXPECT_EQ(d.sample(true), std::nullopt);
    EXPECT_EQ(d.sample(true), std::nullopt);
    EXPECT_EQ(d.sample(true), ButtonAction::Press);
    EXPECT_TRUE(d.pressed());
    EXPECT_EQ(d.sample(true), std::nullopt);  // 押したままでは何も起きない
    EXPECT_EQ(d.sample(false), std::nullopt);
    EXPECT_EQ(d.sample(false), std::nullopt);
    EXPECT_EQ(d.sample(false), ButtonAction::Release);
    EXPECT_FALSE(d.pressed());
}

TEST(Req003_Debouncer, IgnoresBounces) {
    kyou::Debouncer d;
    // 押した直後の揺れ: 2 回続く前に戻ると数え直す
    for (bool v : {true, false, true, true, false, true, false}) EXPECT_EQ(d.sample(v), std::nullopt);
    EXPECT_FALSE(d.pressed());
    // 揺れのあとで落ち着けば 1 回だけ押下になる
    int presses = 0;
    for (bool v : {true, false, true, true, true, true, true}) presses += d.sample(v) == ButtonAction::Press;
    EXPECT_EQ(presses, 1);
}

TEST(Req003_Debouncer, StartsFromTheGivenState) {
    kyou::Debouncer d(true);  // 起動時に押されていた
    EXPECT_EQ(d.sample(true), std::nullopt);
    for (int i = 0; i < 2; i++) EXPECT_EQ(d.sample(false), std::nullopt);
    EXPECT_EQ(d.sample(false), ButtonAction::Release);
}

static std::vector<std::string> feed(kyou::LineBuffer& b, std::string_view bytes) {
    std::vector<std::string> lines;
    for (char c : bytes)
        if (auto l = b.push(c)) lines.push_back(*l);
    return lines;
}

// REQ-003(入力の土台): QEMU では UART のコマンドで同じ操作ができる
TEST(Req003_UartCommand, SplitsLinesAndIgnoresCrAndEmptyLines) {
    kyou::LineBuffer b;
    EXPECT_EQ(feed(b, "btn press\r\n\r\nbtn rel"), (std::vector<std::string>{"btn press"}));
    EXPECT_EQ(feed(b, "ease\n"), (std::vector<std::string>{"btn release"}));
}

TEST(Req003_UartCommand, DropsBytesBeyondTheMaximumLine) {
    kyou::LineBuffer b;
    const auto lines = feed(b, std::string(100, 'x') + "\n");
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0].size(), kyou::LineBuffer::kMaxLine);
}

TEST(Req003_UartCommand, ParsesButtonCommands) {
    EXPECT_EQ(kyou::parse_button_command("btn press"), ButtonAction::Press);
    EXPECT_EQ(kyou::parse_button_command("  btn release\t"), ButtonAction::Release);
    EXPECT_EQ(kyou::parse_button_command("btn"), std::nullopt);
    EXPECT_EQ(kyou::parse_button_command("BTN PRESS"), std::nullopt);
    EXPECT_EQ(kyou::parse_button_command("btn  press"), std::nullopt);
}

// phase08b: UART で 2 つのボタンを区別する("btn" = 1 つ目、"btn2" = 2 つ目)
TEST(Req003_UartCommand, ParsesBothButtons) {
    using kyou::ButtonId;
    const auto first = kyou::parse_uart_command(" btn press ");
    ASSERT_TRUE(first);
    EXPECT_EQ(first->action, ButtonAction::Press);
    EXPECT_EQ(first->source, InputSource::Uart);
    EXPECT_EQ(first->id, ButtonId::First);
    const auto second = kyou::parse_uart_command("btn2 release");
    ASSERT_TRUE(second);
    EXPECT_EQ(second->action, ButtonAction::Release);
    EXPECT_EQ(second->id, ButtonId::Second);
    EXPECT_EQ(kyou::parse_uart_command("btn2"), std::nullopt);
    EXPECT_EQ(kyou::parse_uart_command("btn3 press"), std::nullopt);
    EXPECT_EQ(kyou::parse_uart_command("btn2  press"), std::nullopt);
    EXPECT_EQ(kyou::parse_uart_command("btnpress"), std::nullopt);
}

TEST(Req003_InputMessage, SecondButtonIsNamedButton2) {
    using kyou::ButtonId;
    EXPECT_EQ(kyou::input_message({ButtonAction::Press, InputSource::Uart, ButtonId::Second}),
              "kyou-board input: button2 press (uart)");
    EXPECT_EQ(kyou::input_message({ButtonAction::Release, InputSource::Key, ButtonId::Second}),
              "kyou-board input: button2 release (key)");
    EXPECT_EQ(kyou::input_message({ButtonAction::Press, InputSource::Button2, ButtonId::Second}),
              "kyou-board input: button2 press (button2)");
}

TEST(Req003_InputMessage, SameFormatForEverySource) {
    EXPECT_EQ(kyou::input_message({ButtonAction::Press, InputSource::Uart}), "kyou-board input: button press (uart)");
    EXPECT_EQ(kyou::input_message({ButtonAction::Release, InputSource::Key}), "kyou-board input: button release (key)");
    EXPECT_EQ(kyou::input_message({ButtonAction::Press, InputSource::Boot}), "kyou-board input: button press (boot)");
    EXPECT_EQ(kyou::input_message({ButtonAction::Release, InputSource::Button}),
              "kyou-board input: button release (button)");
    EXPECT_EQ(kyou::unknown_command_message("hello"), "kyou-board uart: unknown command 'hello'");
}

TEST(Req114_InputMessage, SecondButtonHasItsOwnSource) {
    EXPECT_EQ(kyou::input_message({ButtonAction::Press, InputSource::Button2}),
              "kyou-board input: button press (button2)");
    EXPECT_NE(kyou::input_message({ButtonAction::Press, InputSource::Button2}),
              kyou::input_message({ButtonAction::Press, InputSource::Button}));
}

namespace {
struct FakeLed : kyou::Led {
    std::vector<bool> calls;
    void set(bool on) override { calls.push_back(on); }
};
}  // namespace

TEST(Req003_LedToggle, TogglesOnPressOnly) {
    FakeLed led;
    kyou::LedToggle toggle(led);
    toggle.on_event({ButtonAction::Press, InputSource::Key});
    toggle.on_event({ButtonAction::Release, InputSource::Key});
    toggle.on_event({ButtonAction::Press, InputSource::Uart});
    EXPECT_EQ(led.calls, (std::vector<bool>{true, false}));
    EXPECT_FALSE(toggle.on());
    EXPECT_EQ(kyou::led_message(true), "kyou-board led: on");
    EXPECT_EQ(kyou::led_message(false), "kyou-board led: off");
}
