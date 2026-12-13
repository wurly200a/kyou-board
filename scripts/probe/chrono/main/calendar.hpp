// phase06 Step 0 の調査用: std::chrono の暦で、曜日・第 n 曜日・隔週を計算する(ホストとファームウェアで同じソース)
#pragma once
#include <string>

namespace probe {
// 1 日分の結果を 1 行にする(例: "2026-12-17 Thu S E")
std::string describe(int y, unsigned m, unsigned d);
// 年月の第 n 曜日(0=Sun)の日(例: 2026-12 の第 2 木曜 → 10)
unsigned nth_weekday(int y, unsigned m, unsigned wd, unsigned n);
// 標準ライブラリの版などの情報
std::string info();
}
