// 画面スナップショット: 各画面を描いて <出力先>/<名前>.png(4 倍、1bit)に書く(REQ-111)。
//   kyou-snapshot <出力先のディレクトリ>
// 設計書(docs/architecture/05-display-input.md)から screens/<名前>.png として参照する。
// リマインダーの画面は、架空の地域の表(sample_area.rules)と固定の時刻(JST)で描く(phase08a。知らせと「済み」は 08b。
// sim-test の時刻は 2026-12-16 20:00 で、notify-evening → done-evening → notify-evening と照合する)
#include <chrono>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "display_memory.hpp"
#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "kyou/collection.hpp"
#include "sample_area.hpp"
#include "kyou/ui/ui.hpp"
#include "png.hpp"

namespace {

std::chrono::sys_seconds jst(int y, unsigned m, unsigned d, int h, int min) {
    using namespace std::chrono;
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} - kyou::kJstOffset;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: kyou-snapshot <output-dir>\n");
        return 2;
    }
    const std::string dir = argv[1];
    constexpr int kScale = 4;

    kyou::host::MemoryDisplay mem;
    kyou::ui::Ui ui(mem);
    const auto area = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    // 3 品目の日(アイコンだけにする)を見るための例
    const auto three = kyou::collection::parse_schedule(
        "item K 可燃ごみ short=可燃 icon=fire\nitem S 資源ごみ short=資源 icon=bottle\nitem F 不燃ごみ short=不燃 icon=bulb\n"
        "K weekly mon\nS weekly mon\nF weekly mon tue\n");
    const auto yearly = kyou::collection::parse_schedule(
        "period 2026-04-01 2027-03-31\nitem K 可燃 icon=fire\nitem S 資源 icon=bottle\nK weekly mon thu\nS weekly wed\n");
    // ゴミ出しの画面と、その時刻の知らせの帯
    auto screen = [](const kyou::reminder::Settings& rules, std::optional<std::chrono::sys_seconds> now,
                     const kyou::reminder::DoneState& done = {}) {
        std::vector<kyou::Notice> notices;
        if (const auto n = kyou::reminder::make_notice(rules, now, done)) notices.push_back(*n);
        return kyou::Screen{kyou::reminder::make_view(rules, now, done), kyou::make_band(notices)};
    };
    // 12/17(木)の資源・枝木を「済み」にした状態
    const kyou::reminder::DoneState done17{std::chrono::year_month_day{std::chrono::year{2026} / 12 / 17}};

    // go-han の画面(phase11b)。予定は模擬サーバ(scripts/lib/gohan_mock.py)と同じ架空のもの。1 つ目を確認した状態から 2 つ目に変わる
    using kyou::meals::Meal;
    constexpr Meal X = Meal::None, H = Meal::Home, B = Meal::Bento;
    const auto t = jst(2026, 12, 16, 20, 0);
    const kyou::meals::Plan plan{{std::chrono::year{2026} / 12 / 16},
                                 {{1, "ちち", {{{B, H}, {B, X}, {H, H}}}},
                                  {2, "はは", {{{H, H}, {H, H}, {H, H}}}},
                                  {3, "たろう", {{{B, H}, {B, H}, {X, X}}}},
                                  {4, "ゆき", {{{B, X}, {B, H}, {H, H}}}}}};
    auto one = plan, many = plan;
    one.people[2].days[1].dinner = X;  // 模擬サーバの change
    many.people[2].days[1] = {X, X};
    many.people[0].days[1] = {H, H};
    using Fetched = kyou::meals::Fetched;
    auto meals = [&](const kyou::meals::Plan& after, bool confirm, std::chrono::sys_seconds now) {
        kyou::meals::Board board;
        for (const auto* p : {&plan, &after}) {
            board.receive({Fetched::Status::Ok, *p}, t);
            board.tick(t);
        }
        std::vector<kyou::Notice> notices;
        board.collect(now, notices);
        if (confirm) {
            board.confirm(notices.front(), now);
            notices.clear();
        }
        kyou::Screen s{{}, kyou::make_band(notices), 1};
        board.fill(s, now);
        return s;
    };

    // 天気の画面(phase14)。予報は架空で、模擬サーバ(scripts/lib/gohan_mock.py)と同じ。明日の雨を前の晩に知らせる設定
    namespace wx = kyou::weather;
    const wx::Date today{std::chrono::year{2026} / 12 / 16}, tomorrow{std::chrono::year{2026} / 12 / 17};
    const wx::Forecast forecast{jst(2026, 12, 16, 17, 0), "東京地方",
                                {{today, {wx::Sky::Sunny, wx::Link::Sometimes, wx::Sky::Cloudy}, {}, {}, {{{}, {}, {}, 10}}},
                                 {tomorrow, {wx::Sky::Cloudy, wx::Link::Then, wx::Sky::Rain}, 12, 3, {{0, 20, 60, 50}}}}};
    auto weather = [&](std::optional<wx::Area> place, std::optional<wx::Forecast> f, std::chrono::sys_seconds now, bool confirm) {
        wx::RainRule rule;
        rule.hours.evening = true;
        wx::Board board(std::move(place), rule);
        board.receive(std::move(f));
        std::vector<kyou::Notice> notices;
        board.collect(now, notices);
        if (confirm) {
            board.confirm(notices.front(), now);
            notices.clear();
        }
        kyou::Screen s{{}, kyou::make_band(notices), 1};
        board.fill(s, now);
        return s;
    };
    const wx::Area tokyo{"130000", "130010", "44132"};

    using SetupKind = kyou::wifi::SetupView::Kind;
    struct Screen {
        const char* name;
        std::function<void(kyou::ui::Ui&)> show;
    };
    const Screen screens[] = {
        // ふだん: 今日なし、明日 資源・枝木、4 行目は次の可燃(sim-test と同じ時刻)
        {"today-tomorrow", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 16, 15, 0))); }},
        // 年末年始の休み: 今日・明日ともなし
        {"no-items", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 31, 12, 0))); }},
        {"three-items", [&](kyou::ui::Ui& u) { u.show(screen(three, jst(2026, 12, 14, 12, 0))); }},  // 知らせのない時刻
        // 設定する前と、次の年の表が要るとき(phase13。表は架空)
        {"unset", [&](kyou::ui::Ui& u) { u.show(screen(kyou::collection::parse_schedule(""), jst(2026, 12, 16, 20, 0))); }},  // sim-test と同じ時刻
        {"next-table", [&](kyou::ui::Ui& u) { u.show(screen(yearly, jst(2027, 3, 18, 12, 0))); }},
        {"unsynced", [&](kyou::ui::Ui& u) { u.show(screen(area, std::nullopt)); }},
        // 前の晩の知らせ(4 行目の帯)と、「済み」にしたあと(sim-test と同じ時刻)
        {"notify-evening", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 16, 20, 0), {})); }},
        {"done-evening", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 16, 20, 0), done17)); }},
        // 当日の朝の知らせ(同じ 4 行目の帯)と、「済み」にしたあと
        {"notify-morning", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 17, 6, 30), {})); }},
        {"done-morning", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 17, 6, 45), done17)); }},
        // go-han: ゴミ出しの知らせが重なったところ(sim-test の起動のあと)、ふだん、変更の知らせ(1 件ずつ、まとめて)、確認したあと、1 時間取得できていない(meals-change と meals-confirmed は sim-test と同じ)
        {"meals-garbage", [&](kyou::ui::Ui& u) { auto s = meals(plan, false, t); s.band = screen(area, t).band; u.show(s); }},
        {"meals", [&](kyou::ui::Ui& u) { u.show(meals(plan, false, t)); }},
        {"meals-change", [&](kyou::ui::Ui& u) { u.show(meals(one, false, t)); }},
        {"meals-confirmed", [&](kyou::ui::Ui& u) { u.show(meals(one, true, t)); }},
        {"meals-many", [&](kyou::ui::Ui& u) { u.show(meals(many, false, t)); }},
        {"meals-failed", [&](kyou::ui::Ui& u) { u.show(meals(plan, false, t + std::chrono::hours{1})); }},
        // 天気: 前の晩の雨の知らせ、確認したあと、次の発表がまだ届いていない朝、取れないとき、地域を選ぶ前
        {"weather-rain", [&](kyou::ui::Ui& u) { u.show(weather(tokyo, forecast, t, false)); }},
        {"weather", [&](kyou::ui::Ui& u) { u.show(weather(tokyo, forecast, t, true)); }},
        {"weather-morning", [&](kyou::ui::Ui& u) { u.show(weather(tokyo, forecast, jst(2026, 12, 17, 7, 0), false)); }},
        {"weather-failed", [&](kyou::ui::Ui& u) { u.show(weather(tokyo, std::nullopt, t, false)); }},
        {"weather-unset", [&](kyou::ui::Ui& u) { u.show(weather(std::nullopt, std::nullopt, t, false)); }},
        // 情報の画面(REQ-014。sim-test の QEMU と同じ名前・アドレス・パスワード)と、Wi-Fi が切れているとき
        {"info-qr", [](kyou::ui::Ui& u) { kyou::Screen s; s.info = {"kyou-7f3a", "10.0.2.15", "k7m2x9pf3w", true}; u.show(s); }},
        {"info", [](kyou::ui::Ui& u) { kyou::Screen s; s.info = {"kyou-7f3a", "10.0.2.15", "k7m2x9pf3w"}; u.show(s); }},
        {"info-offline", [](kyou::ui::Ui& u) { kyou::Screen s; s.info = {"kyou-7f3a", "", "k7m2x9pf3w"}; u.show(s); }},
        // 初期設定に戻す長押しの途中(REQ-013)
        {"reset-hold", [&](kyou::ui::Ui& u) { auto s = screen(area, t); s.reset_seconds = 3; u.show(s); }},
        {"reset-done", [&](kyou::ui::Ui& u) { auto s = screen(area, t); s.reset_seconds = 0; u.show(s); }},
        // 初期設定(REQ-012。名前とパスワードは架空。sim-test の QEMU と同じ値)
        {"setup-join", [](kyou::ui::Ui& u) { u.show_setup({SetupKind::Join, "kyou-7f3a", "k7m2x9pf3w"}); }},
        {"setup-open", [](kyou::ui::Ui& u) { u.show_setup({SetupKind::Open, "", ""}); }},
        {"setup-connecting", [](kyou::ui::Ui& u) { u.show_setup({SetupKind::Connecting, "例の Wi-Fi", ""}); }},
        {"setup-failed", [](kyou::ui::Ui& u) { u.show_setup({SetupKind::Failed, "", "", kyou::wifi::Failure::Password}); }},
        {"setup-failed-notfound", [](kyou::ui::Ui& u) { u.show_setup({SetupKind::Failed, "", "", kyou::wifi::Failure::NotFound}); }},
        {"setup-failed-unknown", [](kyou::ui::Ui& u) { u.show_setup({SetupKind::Failed, "", "", kyou::wifi::Failure::Unknown}); }},
    };
    for (const auto& s : screens) {
        s.show(ui);
        ui.refresh();
        const std::string path = dir + "/" + s.name + ".png";
        if (!kyou::host::write_file(path, kyou::host::encode_png(mem.last, kScale))) {
            std::fprintf(stderr, "kyou-snapshot: cannot write %s\n", path.c_str());
            return 1;
        }
        std::printf("snapshot: %s (%dx%d, lit=%d)\n", path.c_str(), kyou::ui::kWidth * kScale,
                    kyou::ui::kHeight * kScale, mem.last.lit_count());
    }
    return 0;
}
