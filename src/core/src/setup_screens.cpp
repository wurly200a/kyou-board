#include "kyou/setup_screens.hpp"

#include <utility>

namespace kyou::wifi {

namespace {

const char* kind_name(SetupView::Kind kind) {
    switch (kind) {
        case SetupView::Kind::Join: return "join";
        case SetupView::Kind::Open: return "open";
        case SetupView::Kind::Connecting: return "connecting";
        case SetupView::Kind::Failed: return "failed";
    }
    return "";
}

}  // namespace

SetupScreens::SetupScreens(const Settings& settings, std::string ap_name, std::string device_password)
    : ap_name_(std::move(ap_name)),
      device_password_(std::move(device_password)),
      ssid_(settings.ssid),
      trying_(settings.state == Settings::State::Trying),
      failed_(settings.state == Settings::State::Failed),
      failure_(settings.failure) {}

void SetupScreens::light() {
    idle_ticks_ = 0;
    on_ = true;
}

void SetupScreens::set_joined(bool joined) {
    if (joined && !joined_) {
        light();  // 次に開くアドレスが見えるように
        failed_ = false;
    }
    joined_ = joined;
}

void SetupScreens::on_event(const ButtonEvent& event) {
    if (event.action != ButtonAction::Press) return;
    if (on_) failed_ = false;
    light();
}

SetupScreens::Update SetupScreens::update(bool advance) {
    Update u;
    auto add_log = [&](const std::string& line) { u.log += (u.log.empty() ? "" : "\n") + line; };

    SetupView view;
    if (trying_) view = {SetupView::Kind::Connecting, ssid_, ""};
    else if (joined_) view = {SetupView::Kind::Open, "", ""};
    else if (failed_) view = {SetupView::Kind::Failed, "", "", failure_};
    else view = {SetupView::Kind::Join, ap_name_, device_password_};

    if (shown_ != view) {
        add_log(std::string("kyou-board setup: screen ") + kind_name(view.kind));
        shown_ = view;
        u.redraw = std::move(view);
    }
    if (advance && on_ && ++idle_ticks_ >= kScreenOffSeconds * kTicksPerSecond) on_ = false;
    if (on_ != told_on_) {
        told_on_ = on_;
        u.screen_on = on_;
        add_log(on_ ? "kyou-board screen: on" : "kyou-board screen: off");
    }
    return u;
}

}  // namespace kyou::wifi
