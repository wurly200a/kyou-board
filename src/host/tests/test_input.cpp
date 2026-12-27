#include <gtest/gtest.h>

#include <vector>

#include "kyou/input.hpp"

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
    EXPECT_EQ(feed(b, "btn enter press\r\n\r\nbtn enter rel"), (std::vector<std::string>{"btn enter press"}));
    EXPECT_EQ(feed(b, "ease\n"), (std::vector<std::string>{"btn enter release"}));
}

TEST(Req003_UartCommand, DropsBytesBeyondTheMaximumLine) {
    kyou::LineBuffer b;
    const auto lines = feed(b, std::string(100, 'x') + "\n");
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0].size(), kyou::LineBuffer::kMaxLine);
}

// REQ-007: UART で 3 つのボタンを区別する
TEST(Req007_UartCommand, ParsesThreeButtons) {
    using kyou::ButtonId;
    const std::pair<const char*, ButtonId> names[] = {
        {"minus", ButtonId::Minus}, {"plus", ButtonId::Plus}, {"enter", ButtonId::Enter}};
    for (const auto& [name, id] : names) {
        const auto press = kyou::parse_uart_command(" btn " + std::string(name) + " press\t");
        ASSERT_TRUE(press) << name;
        EXPECT_EQ(press->action, ButtonAction::Press);
        EXPECT_EQ(press->source, InputSource::Uart);
        EXPECT_EQ(press->id, id);
        const auto release = kyou::parse_uart_command("btn " + std::string(name) + " release");
        ASSERT_TRUE(release) << name;
        EXPECT_EQ(release->action, ButtonAction::Release);
        EXPECT_EQ(release->id, id);
    }
    // 前の形("btn press"、"btn2 press")も含めて、ほかは受けない
    for (const char* bad : {"btn", "btn press", "btn2 press", "btn enter", "btn enter  press", "BTN ENTER PRESS", "btn up press"})
        EXPECT_EQ(kyou::parse_uart_command(bad), std::nullopt) << bad;
}

TEST(Req007_InputMessage, SameFormatForEverySource) {
    using kyou::ButtonId;
    EXPECT_EQ(kyou::input_message({ButtonAction::Press, InputSource::Uart, ButtonId::Enter}), "kyou-board input: enter press (uart)");
    EXPECT_EQ(kyou::input_message({ButtonAction::Release, InputSource::Key, ButtonId::Minus}), "kyou-board input: minus release (key)");
    EXPECT_EQ(kyou::input_message({ButtonAction::Press, InputSource::Gpio, ButtonId::Plus}), "kyou-board input: plus press (gpio)");
    EXPECT_EQ(kyou::unknown_command_message("hello"), "kyou-board uart: unknown command 'hello'");
}
