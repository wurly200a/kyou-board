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
    auto save = [&](const char* name, const kyou::Screen& v) {
        ui.show(v);
        ui.refresh();
        kyou::host::write_file(std::string(argv[1]) + "/" + name + ".png", kyou::host::encode_png(mem.last, 4));
    };
    const ItemView s{"資源", Icon::Bottle}, e{"枝木", Icon::Branch}, k{"可燃", Icon::Fire}, f{"不燃", Icon::Bulb};
    const View eve{.header = "12/16(水) 20:00", .show_days = true, .tomorrow = {{s, e}}};
    const View mor{.header = "12/17(木) 6:30", .show_days = true, .today = {{s, e}}};
    save("1-evening", {eve, kyou::Band{"明日 資源・枝木", ""}});
    save("2-evening-more", {eve, kyou::Band{"明日 資源・枝木", "+1"}});
    // 3-morning-now(「今日」の行を反転する前の形)は、phase11a Step 2 で描画のコードがなくなったので描かない
    save("4-morning-band", {mor, kyou::Band{"今日 資源・枝木", ""}});
    save("5-done", {View{.header = "12/16(水) 20:00", .show_days = true, .tomorrow = {{s, e}, true}, .note = "Enterで取り消し"}, {}});
    save("6-three-more", {View{.header = "12/16(水) 20:00", .show_days = true, .tomorrow = {{k, s, f}}}, kyou::Band{"明日 可燃ほか", "+1"}});
}
