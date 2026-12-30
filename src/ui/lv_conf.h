/* LVGL の設定(ホストとファームウェアで共有する。ADR-0013)。
 * 書いていない項目は LVGL の既定値(lv_conf_internal.h)。
 * 画面は 128x64 の 1bit(I1)で描く(ADR-0003)。 */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565
#define LV_DRAW_SW_SUPPORT_I1 1

#define LV_USE_OS LV_OS_NONE
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

/* フォント: 仮の画面は 8px の等幅(日本語フォントは phase08) */
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_UNSCII_8 1
#define LV_FONT_DEFAULT &lv_font_unscii_8

/* テーマは使わず、色・枠は画面のコードで指定する */
#define LV_USE_THEME_DEFAULT 0
#define LV_USE_THEME_SIMPLE 0

/* 初期設定の QR コード(REQ-012) */
#define LV_USE_QRCODE 1

#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1

#endif
