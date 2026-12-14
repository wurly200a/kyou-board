#include "kyou/input.hpp"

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

std::optional<ButtonAction> parse_button_command(std::string_view line) {
    const std::string_view cmd = trim(line);
    if (cmd == "btn press") return ButtonAction::Press;
    if (cmd == "btn release") return ButtonAction::Release;
    return std::nullopt;
}

std::optional<ButtonEvent> parse_uart_command(std::string_view line) {
    const std::string_view cmd = trim(line);
    for (const auto& [text, id] : {std::pair{std::string_view("btn "), ButtonId::First},
                                   std::pair{std::string_view("btn2 "), ButtonId::Second}}) {
        if (!cmd.starts_with(text)) continue;
        const std::string_view rest = cmd.substr(text.size());
        if (rest == "press") return ButtonEvent{ButtonAction::Press, InputSource::Uart, id};
        if (rest == "release") return ButtonEvent{ButtonAction::Release, InputSource::Uart, id};
    }
    return std::nullopt;
}

static const char* source_name(InputSource s) {
    switch (s) {
        case InputSource::Key: return "key";
        case InputSource::Uart: return "uart";
        case InputSource::Boot: return "boot";
        case InputSource::Button: return "button";
        case InputSource::Button2: return "button2";
    }
    return "?";
}

std::string input_message(const ButtonEvent& event) {
    return std::string("kyou-board input: ") + (event.id == ButtonId::Second ? "button2 " : "button ") + (event.action == ButtonAction::Press ? "press" : "release") +
           " (" + source_name(event.source) + ")";
}

std::string unknown_command_message(std::string_view line) {
    return "kyou-board uart: unknown command '" + std::string(line) + "'";
}

}  // namespace kyou
