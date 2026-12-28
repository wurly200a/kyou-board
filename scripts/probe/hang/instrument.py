# ファームウェアのソースの写しに、見張り(TWDT)、固まらせる UART のコマンド、ループの遅れの計測を足す(phase11c Step 0)
#   python3 -I scripts/probe/hang/instrument.py <src の写し>
# phase11c Step 1・2 の前のソース(6fcf222)に当てるもの。今のソースでは止まる(製品に見張りと "hang" が入ったため)。実機用は device.py
import pathlib, sys
main = pathlib.Path(sys.argv[1]) / "firmware/main"

def edit(name, pairs):
    p = main / name
    s = p.read_text()
    for a, b in pairs:
        assert s.count(a) == 1, (name, a, s.count(a))
        s = s.replace(a, b)
    p.write_text(s)

GAP = '''
    static int64_t last_us = 0; static int max_ms = 0;
    esp_task_wdt_reset();
    { const int64_t t = esp_timer_get_time(); const int ms = last_us ? int((t - last_us) / 1000) : 0; last_us = t;
      if (ms > max_ms) { max_ms = ms; std::printf("probe gap: %s %d ms\\n", "NAME", ms); } }
'''
edit("main.cpp", [
    ('extern "C" void app_main(void) {', 'extern "C" void app_main(void) {\n    std::printf("probe reset reason: %d\\n", int(esp_reset_reason()));'),
    ('#include "esp_app_desc.h"\n', '#include "esp_app_desc.h"\n#include "esp_system.h"\n#include "esp_task_wdt.h"\n#include "esp_timer.h"\n'),
    ('    for (;;) {\n', '    esp_task_wdt_add(nullptr);\n    for (;;) {' + GAP.replace("NAME", "app") +
     '    if (kyou::fw::g_hang == 1) { std::printf("probe: app hangs\\n"); for (;;) vTaskDelay(1000); }\n'
     '    if (kyou::fw::g_hang == 2) { std::printf("probe: app spins\\n"); for (;;) {} }\n'
     '    if (kyou::fw::g_hang == 5) { std::printf("probe: esp_restart\\n"); esp_restart(); }\n'),
])
edit("input.hpp", [("namespace kyou::fw {\n", "namespace kyou::fw {\nextern volatile int g_hang;\n")])
edit("input.cpp", [
    ('#include "driver/uart.h"\n', '#include "driver/uart.h"\n#include "esp_task_wdt.h"\n#include "esp_timer.h"\n'),
    ("    TickType_t last = xTaskGetTickCount();\n    for (;;) {\n",
     "    TickType_t last = xTaskGetTickCount();\n    esp_task_wdt_add(nullptr);\n    for (;;) {" + GAP.replace("NAME", "input") +
     '    if (g_hang == 3) { std::puts("probe: input hangs"); for (;;) vTaskDelay(1000); }\n'),
    ('                else if (!s.on_board && *line == "gohan fetch")',
     '                else if (line->starts_with("hang ")) g_hang = line->back() - \'0\';\n                else if (!s.on_board && *line == "gohan fetch")'),
])
p = main / "input.cpp"; s = p.read_text()
p.write_text(s.replace("namespace kyou::fw {\n", "namespace kyou::fw {\nvolatile int g_hang = 0;\n", 1))
edit("gohan.cpp", [("        auto result = fetch(", '        if (g_hang == 4) { std::printf("probe: gohan spins\\n"); for (;;) {} }\n        auto result = fetch('),
                   ('#include "net.hpp"\n', '#include "net.hpp"\n#include "input.hpp"\n')])
cfg = pathlib.Path(sys.argv[1]) / "firmware/sdkconfig.defaults"
cfg.write_text(cfg.read_text() + "\nCONFIG_ESP_TASK_WDT_PANIC=y\nCONFIG_ESP_TASK_WDT_TIMEOUT_S=30\n")
