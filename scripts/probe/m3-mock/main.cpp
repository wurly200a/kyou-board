// M3 の画面とボタン操作の試作(task-20261227-m3-plan)。データはすべて架空で、製品のコードではない。
//   m3-mock                SDL のウィンドウで操作する(キーは README.md)
//   m3-mock --png <出力先>  主な画面を PNG に書く
#include <SDL.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "display_memory.hpp"
#include "display_sdl.hpp"
#include "icons.hpp"
#include "kyou/ui/ui.hpp"
#include "lvgl.h"
#include "png.hpp"

extern "C" {
extern const lv_font_t mock_font_12;
}

namespace {

using kyou::reminder::Icon;

enum class Page { Gomi, Gohan, Tenki, Summary, Info };
enum class Notice { Gomi, Rain, Gohan };

struct State {
    Page page = Page::Gomi;
    std::vector<Notice> notices;  // 先頭ほど優先(ゴミ > 雨 > 予定の変更)
    bool done = false;
    bool setup = false;     // Wi-Fi 未設定(アクセスポイント)
    bool offline = false;   // 取得できない
    bool night = false;     // 夜の消灯
    bool variant = false;   // 案 A / 案 B
    int reset_left = 0;     // 0 以外 = − と + の長押し中(残りの秒)
    bool reset_done = false;
};

constexpr int kRow[3] = {16, 31, 49};
constexpr int kW = kyou::ui::kWidth;

void bar(lv_obj_t* p, int x, int y, int w, int h) {
    lv_obj_t* r = lv_obj_create(p);
    lv_obj_remove_style_all(r);
    lv_obj_set_style_bg_color(r, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, x, y);
    lv_obj_set_size(r, w, h);
}

void text(lv_obj_t* p, const std::string& s, int x, int y, bool inv = false) {
    lv_obj_t* l = lv_label_create(p);
    lv_obj_set_style_text_font(l, &mock_font_12, 0);
    lv_obj_set_style_text_color(l, inv ? lv_color_black() : lv_color_white(), 0);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_width(l, kW - x);
    lv_label_set_text(l, s.c_str());
    lv_obj_set_pos(l, x, y);
}

void right(lv_obj_t* p, const std::string& s, int y, bool inv = false) {
    lv_point_t size;
    lv_text_get_size(&size, s.c_str(), &mock_font_12, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    text(p, s, kW - size.x, y, inv);
}

void icon(lv_obj_t* p, Icon which, int x, int y) {
    lv_obj_t* im = lv_image_create(p);
    lv_image_set_src(im, kyou::ui::icon_image(which, false));
    lv_obj_set_pos(im, x, y + 1);
}

void header(lv_obj_t* s, const std::string& left, const std::string& name) {
    text(s, left, 0, 0);
    right(s, name, 0);
    bar(s, 0, 14, kW, 1);
}

const char* kNow = "12/27(日) 18:00";

void page_gomi(lv_obj_t* s, const State& st) {
    header(s, kNow, "ゴミ");
    text(s, "今日", 0, kRow[0]);
    text(s, "なし", 30, kRow[0]);
    text(s, "明日", 0, kRow[1]);
    icon(s, Icon::Bottle, 30, kRow[1]);
    text(s, "資源", 44, kRow[1]);
    if (st.done) right(s, "済", kRow[1]);
    text(s, st.done ? "Enterで取り消し" : "次の可燃 12/29(火)", 0, kRow[2]);
}

void page_gohan(lv_obj_t* s, const State& st) {
    header(s, kNow, "ごはん");
    if (st.offline) {
        text(s, "取得できません", 0, kRow[0]);
        text(s, "最後の取得 15:00", 0, kRow[1]);
        return;
    }
    // 案 A: 人ごとの ○×。案 B: 献立と人数。go-han のデータの形は未確認(仮)
    const char* a[3] = {"父○ 母○ 子×", "父× 母○ 子○", "父○ 母○ 子○"};
    const char* b[3] = {"カレー   2人", "焼き魚   2人", "未定     3人"};
    const char* day[3] = {"今日", "明日", "明後"};
    for (int i = 0; i < 3; i++) {
        text(s, day[i], 0, kRow[i]);
        text(s, st.variant ? b[i] : a[i], 30, kRow[i]);
    }
}

void page_tenki(lv_obj_t* s, const State& st) {
    header(s, kNow, "天気");
    if (st.offline) {
        text(s, "取得できません", 0, kRow[0]);
        text(s, "最後の取得 15:00", 0, kRow[1]);
        return;
    }
    text(s, "今日 晴  12/4度", 0, kRow[0]);
    text(s, "明日 雨   9/6度", 0, kRow[1]);
    text(s, "降水 今日10 明日80%", 0, kRow[2]);
}

void page_summary(lv_obj_t* s, const State& st) {
    header(s, kNow, "一覧");
    text(s, st.done ? "明日 資源  済" : "明日 資源", 0, kRow[0]);
    text(s, st.offline ? "天気 --" : "明日 雨 80%", 0, kRow[1]);
    text(s, st.offline ? "ごはん --" : "夕食 父○母○子×", 0, kRow[2]);
}

void page_info(lv_obj_t* s) {
    header(s, "設定画面", "情報");
    text(s, "kyou-3f2a.local", 0, kRow[0]);
    text(s, "192.168.1.23", 0, kRow[1]);
    text(s, "合言葉 4820 v0.3", 0, kRow[2]);
}

// 知らせの本文(2 行)
void notice_lines(Notice n, std::string& a, std::string& b) {
    switch (n) {
        case Notice::Gomi: a = "明日は 資源ごみ"; b = "出したら Enter"; break;
        case Notice::Rain: a = "明日は雨 80%"; b = "傘を忘れずに"; break;
        case Notice::Gohan: a = "今日の予定が変更"; b = "父 夕食 ○→×"; break;
    }
}

void draw(const State& st) {
    lv_obj_t* s = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(s, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    if (st.reset_done || st.setup) {
        header(s, "Wi-Fiの設定", "");
        text(s, "SSID kyou-3F2A", 0, kRow[0]);
        text(s, "PASS 48207315", 0, kRow[1]);
        text(s, "開く 192.168.4.1", 0, kRow[2]);
    } else if (st.reset_left) {
        header(s, "初期設定に戻す", "");
        text(s, "そのまま押し続ける", 0, kRow[0]);
        text(s, "あと " + std::to_string(st.reset_left) + " 秒", 0, kRow[1]);
        text(s, "離すと中止", 0, kRow[2]);
    } else if (st.night && st.notices.empty()) {
        // 消灯
    } else if (!st.notices.empty() && st.variant) {
        // 案 B: 知らせは全画面
        std::string a, b;
        notice_lines(st.notices.front(), a, b);
        bar(s, 0, 0, kW, 14);
        text(s, "お知らせ", 2, 0, true);
        right(s, "残り" + std::to_string(st.notices.size()), 0, true);
        text(s, a, 0, kRow[0] + 2);
        text(s, b, 0, kRow[1] + 2);
        right(s, "Enterで確認", kRow[2]);
    } else {
        switch (st.page) {
            case Page::Gomi: page_gomi(s, st); break;
            case Page::Gohan: page_gohan(s, st); break;
            case Page::Tenki: page_tenki(s, st); break;
            case Page::Summary: page_summary(s, st); break;
            case Page::Info: page_info(s); break;
        }
        if (!st.notices.empty()) {
            // 案 A: 今の画面の 4 行目を帯にする
            std::string a, b;
            notice_lines(st.notices.front(), a, b);
            bar(s, 0, kRow[2] - 1, kW, 64 - kRow[2] + 1);
            text(s, a, 2, kRow[2], true);
        }
    }
    lv_obj_t* old = lv_screen_active();
    lv_screen_load(s);
    if (old) lv_obj_delete(old);
}

void add_notice(State& st, Notice n) {
    for (auto x : st.notices)
        if (x == n) return;
    auto it = st.notices.begin();
    while (it != st.notices.end() && *it < n) ++it;
    st.notices.insert(it, n);
}

int write_pngs(const std::string& dir) {
    kyou::host::MemoryDisplay mem;
    kyou::ui::Ui ui(mem);
    auto save = [&](const char* name, const State& st) {
        draw(st);
        ui.refresh();
        kyou::host::write_file(dir + "/" + name + ".png", kyou::host::encode_png(mem.last, 4));
        std::printf("m3-mock: %s/%s.png\n", dir.c_str(), name);
    };
    State st;
    save("01-gomi", st);
    st.page = Page::Gohan;
    save("02-gohan-a", st);
    st.variant = true;
    save("03-gohan-b", st);
    st.variant = false;
    st.page = Page::Tenki;
    save("04-tenki", st);
    st.page = Page::Summary;
    save("05-summary", st);
    st.page = Page::Info;
    save("06-info", st);
    st.page = Page::Gomi;
    st.notices = {Notice::Gomi, Notice::Gohan};
    save("07-notice-a", st);
    st.variant = true;
    save("08-notice-b", st);
    st = State{};
    st.setup = true;
    save("09-setup", st);
    st = State{};
    st.reset_left = 3;
    save("10-reset", st);
    st = State{};
    st.page = Page::Tenki;
    st.offline = true;
    save("11-offline", st);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::strcmp(argv[1], "--png") == 0) return write_pngs(argv[2]);
    kyou::host::SdlDisplay sdl(6, "kyou-board M3 mock");
    if (!sdl.error().empty()) {
        std::printf("m3-mock: no window (%s)\n", sdl.error().c_str());
        return 0;
    }
    kyou::ui::Ui ui(sdl);
    State st;
    Uint32 both_since = 0, last_input = SDL_GetTicks();
    constexpr Uint32 kHoldMs = 5000, kHomeMs = 30000;
    constexpr int kPages = 5;
    bool dirty = true, left = false, rightk = false, combo = false, quit = false;
    std::puts("m3-mock: Left = -, Right = +, Enter。1 ゴミ / 2 雨 / 3 予定変更の知らせ、v 案の切り替え、s 未設定、o 取得できない、n 消灯、Esc 終了");
    std::fflush(stdout);
    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) quit = true;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_EXPOSED) dirty = true;
            if ((e.type != SDL_KEYDOWN && e.type != SDL_KEYUP) || e.key.repeat) continue;
            const bool down = e.type == SDL_KEYDOWN;
            const auto k = e.key.keysym.sym;
            last_input = SDL_GetTicks();
            dirty = true;
            if (k == SDLK_LEFT || k == SDLK_RIGHT) {
                (k == SDLK_LEFT ? left : rightk) = down;
                if (left && rightk) {
                    combo = true;
                    both_since = SDL_GetTicks();
                } else {
                    both_since = 0;
                    st.reset_left = 0;
                }
                // 画面の移動は離したときにする(同時押しと区別するため)
                if (!down && !combo) {
                    if (st.night) st.night = false;
                    else st.page = Page((int(st.page) + (k == SDLK_LEFT ? kPages - 1 : 1)) % kPages);
                }
                if (!left && !rightk) combo = false;
                continue;
            }
            if (!down) continue;
            switch (k) {
                case SDLK_ESCAPE: quit = true; break;
                case SDLK_RETURN:
                case SDLK_KP_ENTER:
                    if (st.setup || st.reset_done) st.setup = st.reset_done = false;  // 設定が終わったことにする
                    else if (!st.notices.empty()) {
                        if (st.notices.front() == Notice::Gomi) st.done = true;
                        st.notices.erase(st.notices.begin());
                    } else if (st.night) st.night = false;
                    else if (st.page == Page::Gomi) st.done = !st.done;
                    break;
                case SDLK_1: st.done = false; add_notice(st, Notice::Gomi); break;
                case SDLK_2: add_notice(st, Notice::Rain); break;
                case SDLK_3: add_notice(st, Notice::Gohan); break;
                case SDLK_v: st.variant = !st.variant; break;
                case SDLK_s: st.setup = !st.setup; break;
                case SDLK_o: st.offline = !st.offline; break;
                case SDLK_n: st.night = !st.night; break;
                default: break;
            }
        }
        const Uint32 t = SDL_GetTicks();
        if (both_since && !st.reset_done) {
            const int remain = int((kHoldMs - std::min<Uint32>(t - both_since, kHoldMs) + 999) / 1000);
            if (remain == 0) st.reset_done = true, st.reset_left = 0, dirty = true;
            else if (remain != st.reset_left) st.reset_left = remain, dirty = true;
        }
        // 何もしなければ、優先の画面(ここではゴミ)に戻る
        if (st.page != Page::Gomi && t - last_input > kHomeMs) st.page = Page::Gomi, dirty = true;
        if (dirty) {
            draw(st);
            lv_obj_invalidate(lv_screen_active());
            ui.refresh();
            dirty = false;
        }
        SDL_Delay(16);
    }
    return 0;
}
