// 画面スナップショット: 各画面を描いて <出力先>/<名前>.png(4 倍、1bit)に書く(REQ-111)。
//   kyou-snapshot <出力先のディレクトリ>
// 設計書(docs/architecture/05-display-input.md)から screens/<名前>.png として参照する。
// リマインダーの画面は、埋め込んだルールと固定の時刻(JST)で描く(phase08a。知らせと「済み」は 08b。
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
#include "kyou/rules_data.hpp"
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
    const auto area = kyou::collection::parse_schedule(kyou::default_rules_text());
    // 3 品目の日(アイコンだけにする)を見るための例
    const auto three = kyou::collection::parse_schedule(
        "item K 可燃ごみ short=可燃 icon=fire\nitem S 資源ごみ short=資源 icon=bottle\nitem F 不燃ごみ short=不燃 icon=bulb\n"
        "K weekly mon\nS weekly mon\nF weekly mon tue\n");
    // ゴミ出しの画面と、その時刻の知らせの帯
    auto screen = [](const kyou::collection::ParseResult& rules, std::optional<std::chrono::sys_seconds> now,
                     const kyou::reminder::DoneState& done = {}) {
        std::vector<kyou::Notice> notices;
        if (const auto n = kyou::reminder::make_notice(rules, now, done)) notices.push_back(*n);
        return kyou::Screen{kyou::reminder::make_view(rules, now, done), kyou::make_band(notices)};
    };
    // 12/17(木)の資源・枝木を「済み」にした状態
    const kyou::reminder::DoneState done17{std::chrono::year_month_day{std::chrono::year{2026} / 12 / 17}};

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
        {"unsynced", [&](kyou::ui::Ui& u) { u.show(screen(area, std::nullopt)); }},
        // 前の晩の知らせ(4 行目の帯)と、「済み」にしたあと(sim-test と同じ時刻)
        {"notify-evening", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 16, 20, 0), {})); }},
        {"done-evening", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 16, 20, 0), done17)); }},
        // 当日の朝の知らせ(同じ 4 行目の帯)と、「済み」にしたあと
        {"notify-morning", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 17, 6, 30), {})); }},
        {"done-morning", [&](kyou::ui::Ui& u) { u.show(screen(area, jst(2026, 12, 17, 6, 45), done17)); }},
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
