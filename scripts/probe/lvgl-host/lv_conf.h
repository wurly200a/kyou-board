/* phase03 Step 0 の調査用の最小の設定。書いていない項目は LVGL の既定値(lv_conf_internal.h) */
#ifndef LV_CONF_H
#define LV_CONF_H
#define LV_COLOR_DEPTH 16
#define LV_USE_OS LV_OS_NONE
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB
#define LV_DRAW_SW_SUPPORT_I1 1
#define LV_FONT_UNSCII_8 1
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_DEFAULT &lv_font_unscii_8
#define LV_USE_THEME_DEFAULT 0
#define LV_USE_THEME_SIMPLE 0
#define LV_USE_THEME_MONO 1
#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1
#ifdef PROBE_SDL
#define LV_USE_SDL 1
#endif
#endif
