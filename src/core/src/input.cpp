#include "kyou/input.hpp"

#include <utility>

namespace kyou {

std::optional<ButtonAction> Debouncer::sample(bool pressed) {
    if (pressed == stable_) {
        count_ = 0;
        return std::nullopt;
    }
    if (++count_ < kStableSamples) return std::nullopt;
    stable_ = pressed;
    count_ = 0;
    return pressed ? ButtonAction::Press : ButtonAction::Release;
}

std::optional<std::string> LineBuffer::push(char c) {
    if (c == '\r') return std::nullopt;
    if (c == '\n') {
        std::string line;
        line.swap(line_);
        if (line.empty()) return std::nullopt;
        return line;
    }
    if (line_.size() < kMaxLine) line_.push_back(c);
    return std::nullopt;
}

static std::string_view trim(std::string_view s) {
    const auto first = s.find_first_not_of(" \t");
    if (first == std::string_view::npos) return {};
    const auto last = s.find_last_not_of(" \t");
    return s.substr(first, last - first + 1);
}

static constexpr std::pair<ButtonId, std::string_view> kButtonNames[] = {
    {ButtonId::Minus, "minus"}, {ButtonId::Plus, "plus"}, {ButtonId::Enter, "enter"}};
static constexpr std::pair<ButtonAction, std::string_view> kActionNames[] = {
    {ButtonAction::Press, "press"}, {ButtonAction::Release, "release"}};
static constexpr std::pair<InputSource, std::string_view> kSourceNames[] = {
    {InputSource::Key, "key"}, {InputSource::Uart, "uart"}, {InputSource::Gpio, "gpio"}};

template <class T, std::size_t N>
static std::string name_of(const std::pair<T, std::string_view> (&names)[N], T value) {
    for (const auto& [v, name] : names)
        if (v == value) return std::string(name);
    return "?";
}

std::optional<ButtonEvent> parse_uart_command(std::string_view line) {
    const std::string_view cmd = trim(line);
    for (const auto& [id, button] : kButtonNames)
        for (const auto& [action, verb] : kActionNames)
            if (cmd == "btn " + std::string(button) + " " + std::string(verb))
                return ButtonEvent{action, InputSource::Uart, id};
    return std::nullopt;
}

std::string input_message(const ButtonEvent& event) {
    return "kyou-board input: " + name_of(kButtonNames, event.id) + " " + name_of(kActionNames, event.action) + " (" +
           name_of(kSourceNames, event.source) + ")";
}

std::string unknown_command_message(std::string_view line) {
    return "kyou-board uart: unknown command '" + std::string(line) + "'";
}

}  // namespace kyou
