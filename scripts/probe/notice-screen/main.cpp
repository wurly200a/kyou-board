// 知らせの帯と「済み」のあとの画面の案(phase11a Step 0)。製品の Ui::show に、文を差し替えた View を渡して描く。
//   notice-screen <出力先>
#include <string>

#include "display_memory.hpp"
#include "kyou/ui/ui.hpp"
#include "png.hpp"

using namespace kyou::reminder;

int main(int, char** argv) {
    kyou::host::MemoryDisplay mem;
    kyou::ui::Ui ui(mem);
    auto save = [&](const char* name, const View& v) {
        ui.show(v);
        ui.refresh();
        kyou::host::write_file(std::string(argv[1]) + "/" + name + ".png", kyou::host::encode_png(mem.last, 4));
    };
    const ItemView s{"資源", Icon::Bottle}, e{"枝木", Icon::Branch}, k{"可燃", Icon::Fire}, f{"不燃", Icon::Bulb};
    View eve{.header = "12/16(水) 20:00", .show_days = true, .tomorrow = {{s, e}}, .note = "明日 資源・枝木", .notify = Notify::Evening};
    save("1-evening", eve);
    // 帯は Evening の描き方(4 行目)を使う。残りの件数は右端(空白 6 px で位置を合わせた)
    eve.note += "    +1";
    save("2-evening-more", eve);
    View mor{.header = "12/17(木) 6:30", .show_days = true, .today = {{s, e}}, .note = "ボタンで「済み」", .notify = Notify::Morning};
    save("3-morning-now", mor);
    mor.notify = Notify::Evening;
    mor.note = "今日 資源・枝木";
    save("4-morning-band", mor);
    View done{.header = "12/16(水) 20:00", .show_days = true, .tomorrow = {{s, e}, true}, .note = "Enterで取り消し"};
    save("5-done", done);
    View three{.header = "12/16(水) 20:00", .show_days = true, .tomorrow = {{k, s, f}}, .note = "明日 可燃ほか      +1", .notify = Notify::Evening};
    save("6-three-more", three);
}
