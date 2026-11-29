// 画面スナップショット: 各画面を描いて <出力先>/<名前>.png(4 倍、1bit)に書く(REQ-111)。
//   kyou-snapshot <出力先のディレクトリ>
// 設計書(docs/architecture/05-display-input.md)から screens/<名前>.png として参照する
#include <cstdio>
#include <string>

#include "display_memory.hpp"
#include "kyou/ui/ui.hpp"
#include "png.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: kyou-snapshot <output-dir>\n");
        return 2;
    }
    const std::string dir = argv[1];
    constexpr int kScale = 4;

    kyou::host::MemoryDisplay mem;
    kyou::ui::Ui ui(mem);

    struct Screen {
        const char* name;
        void (*show)(kyou::ui::Ui&);
    };
    const Screen screens[] = {
        {"placeholder", [](kyou::ui::Ui& u) { u.show_placeholder(KYOU_VERSION); }},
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
