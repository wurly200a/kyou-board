# 実機で確かめるために、ファームウェアのソースの写しに UART のコマンドと計測を足す(phase11c Step 3)
#   python3 -I scripts/probe/hang/device.py <src の写し>
# 足すもの: 実機でも "hang" と "gohan fetch" を受ける / "gohan bad"・"gohan good" = 存在しない接続先と本来の接続先の切り替え /
#   ループの遅れの最大("probe gap: app 260 ms")
import pathlib, sys
main = pathlib.Path(sys.argv[1]) / "firmware/main"

def edit(name, pairs):
    p = main / name
    s = p.read_text()
    for a, b in pairs:
        assert s.count(a) == 1, (name, a, s.count(a))
        s = s.replace(a, b)
    p.write_text(s)

GAP = '''        kyou::fw::feed_watchdog();
        { static int64_t last = 0; static int worst = 0; const int64_t t = esp_timer_get_time();
          const int ms = last ? int((t - last) / 1000) : 0; last = t;
          if (ms > worst) { worst = ms; std::printf("probe gap: %s %d ms\\n", "NAME", ms); } }
'''
edit("main.cpp", [('#include "esp_log.h"\n', '#include "esp_log.h"\n#include "esp_timer.h"\n'),
                  ("        kyou::fw::feed_watchdog();\n", GAP.replace("NAME", "app"))])
edit("input.cpp", [('#include "driver/uart.h"\n', '#include "driver/uart.h"\n#include "esp_timer.h"\n'),
                   ("        feed_watchdog();\n", GAP.replace("NAME", "input")),
                   ('!s.on_board && *line == "hang"', '*line == "hang"'),
                   ('                else if (!s.on_board && *line == "gohan fetch")',
                    '                else if (*line == "gohan bad" || *line == "gohan good") {\n'
                    '                    g_bad_host = *line == "gohan bad";\n                    std::puts(g_bad_host ? "probe: bad host" : "probe: good host");\n'
                    '                } else if (*line == "gohan fetch")')])
edit("gohan.hpp", [("void fetch_gohan_now();", "void fetch_gohan_now();\nextern volatile bool g_bad_host;")])
edit("gohan.cpp", [("namespace kyou::fw {\n", "namespace kyou::fw {\nvolatile bool g_bad_host = false;\n"),
                   ("get(s_target.url + ", 'get((g_bad_host ? std::string("https://gohan.invalid") : s_target.url) + ')])
