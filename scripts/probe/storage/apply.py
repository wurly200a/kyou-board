"""写したソースに確認用の変更を当てる: apply.py <写した src の親> <base|nvs|littlefs>"""
import pathlib, shutil, sys

root, kind = pathlib.Path(sys.argv[1]), sys.argv[2]
main = root / "src/firmware/main"


def sub(path, old, new):
    s = path.read_text()
    assert s.count(old) == 1, (str(path), old)
    path.write_text(s.replace(old, new))


m = main / "main.cpp"
sub(m, "        next += period;\n", """        next += period;
        static unsigned um = 0, ui_ = 0;
        const unsigned a = CONFIG_ESP_MAIN_TASK_STACK_SIZE - uxTaskGetStackHighWaterMark(nullptr);
        const unsigned b = 3072 - uxTaskGetStackHighWaterMark(xTaskGetHandle("input"));
        if (a != um || b != ui_) std::printf("PROBE stack used main %u input %u\\n", um = a, ui_ = b);
""")
if kind != "base":
    shutil.copy(pathlib.Path(__file__).parent / "probe_store.hpp", main)
    (main / "probe_config.h").write_text(f"#define PROBE_LITTLEFS {int(kind == 'littlefs')}\n")
    sub(root / "src/core/include/kyou/app.hpp", "    const DoneState& done() const { return done_; }",
        "    const DoneState& done() const { return done_; }\n    void restore(const DoneState& d) { done_ = d; }")
    sub(m, '#include "net.hpp"', '#include "net.hpp"\n#include "probe_store.hpp"')
    sub(m, "    auto update = [](bool advance) {", """    if (probe::init()) {
        const std::string s = probe::load();
        int y; unsigned mo, d;
        std::printf("PROBE restored [%s]\\n", s.c_str());
        if (std::sscanf(s.c_str(), "%d-%u-%u", &y, &mo, &d) == 3)
            reminder.restore({std::chrono::year{y} / std::chrono::month{mo} / std::chrono::day{d}});
    }
    auto update = [](bool advance) {""")
    sub(m, "            if (!log.empty()) std::printf(", """            if (event.action == kyou::ButtonAction::Press) {
                std::string s;
                if (const auto d = reminder.done().date) {
                    char b[40];
                    std::snprintf(b, sizeof b, "%04d-%02u-%02u", int(d->year()), unsigned(d->month()), unsigned(d->day()));
                    s = b;
                }
                const int64_t t = esp_timer_get_time();
                const bool ok = probe::save(s);
                std::printf("PROBE saved [%s] ok=%d %lld us\\n", s.c_str(), ok, (long long)(esp_timer_get_time() - t));
            }
            if (!log.empty()) std::printf(""")
if kind == "littlefs":
    sub(main / "CMakeLists.txt", "    nvs_flash\n", "    nvs_flash\n    json\n    joltwallet__littlefs\n")
    (main / "idf_component.yml").write_text('dependencies:\n  joltwallet/littlefs: "^1.14.0"\n')
    p = root / "src/firmware/partitions.csv"
    p.write_text(p.read_text() + "storage,  data, littlefs, 0x210000, 0x10000\n")
