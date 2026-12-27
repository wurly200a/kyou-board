/* 生成物(scripts/run.sh font)。手で書き換えない。元のフォントとライセンスは src/ui/fonts/README.md */
/*******************************************************************************
 * Size: 12 px
 * Bpp: 1
 * Opts: --no-compress --bpp 1 --size 12 --font build/font/PixelMplus12-Regular.ttf -r 0x20-0x7e --symbols 「」いかしすせてでなにのまみめりわをタボルン・ー上不今刻取可右合土日明時月木枝次水消済源火燃確誤資金 --format lvgl --lv-font-name kyou_font_12 -o src/ui/fonts/kyou_font_12.c
 ******************************************************************************/

#include "lvgl.h"

#ifndef KYOU_FONT_12
#define KYOU_FONT_12 1
#endif

#if KYOU_FONT_12

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0020 " " */
    0x0,

    /* U+0021 "!" */
    0xfc, 0x80,

    /* U+0022 "\"" */
    0xb6, 0xd0,

    /* U+0023 "#" */
    0x52, 0xbe, 0xa5, 0x2b, 0xea, 0x50,

    /* U+0024 "$" */
    0x7d, 0x29, 0x47, 0x14, 0xbe, 0x20,

    /* U+0025 "%" */
    0xe4, 0x12, 0x22, 0x22, 0x45, 0x10,

    /* U+0026 "&" */
    0x64, 0xa4, 0xc4, 0xd6, 0x52, 0x68,

    /* U+0027 "'" */
    0xf0,

    /* U+0028 "(" */
    0x21, 0x29, 0x24, 0x89, 0x10,

    /* U+0029 ")" */
    0x91, 0x22, 0x49, 0x29, 0x40,

    /* U+002A "*" */
    0x25, 0x5c, 0x47, 0x54, 0x80,

    /* U+002B "+" */
    0x21, 0x3e, 0x42, 0x0,

    /* U+002C "," */
    0x5d, 0x40,

    /* U+002D "-" */
    0xf8,

    /* U+002E "." */
    0x5d, 0x0,

    /* U+002F "/" */
    0x8, 0x44, 0x22, 0x11, 0x8, 0x84, 0x0,

    /* U+0030 "0" */
    0x74, 0x63, 0x3a, 0xe6, 0x31, 0x70,

    /* U+0031 "1" */
    0x66, 0x92, 0x49, 0x20,

    /* U+0032 "2" */
    0x74, 0x62, 0x11, 0x11, 0x10, 0xf8,

    /* U+0033 "3" */
    0xf8, 0x44, 0x47, 0x4, 0x31, 0x70,

    /* U+0034 "4" */
    0x31, 0x94, 0xa9, 0x4b, 0xe2, 0x10,

    /* U+0035 "5" */
    0xfc, 0x21, 0xe0, 0x86, 0x31, 0x70,

    /* U+0036 "6" */
    0x70, 0x21, 0xe8, 0xc6, 0x31, 0x70,

    /* U+0037 "7" */
    0xf8, 0x44, 0x22, 0x11, 0x8, 0x40,

    /* U+0038 "8" */
    0x74, 0x62, 0xa2, 0x2a, 0x31, 0x70,

    /* U+0039 "9" */
    0x74, 0x63, 0x18, 0xbc, 0x22, 0x60,

    /* U+003A ":" */
    0x5d, 0x5, 0xd0,

    /* U+003B ";" */
    0x5d, 0x5, 0xd4,

    /* U+003C "<" */
    0x18, 0x8, 0x88, 0x20, 0x82, 0x8,

    /* U+003D "=" */
    0xf8, 0x3e,

    /* U+003E ">" */
    0xc2, 0x8, 0x20, 0x88, 0x88, 0x80,

    /* U+003F "?" */
    0x74, 0x62, 0x11, 0x10, 0x80, 0x20,

    /* U+0040 "@" */
    0x74, 0x6f, 0x5a, 0xd6, 0xf0, 0x70,

    /* U+0041 "A" */
    0x21, 0x14, 0xa5, 0x7e, 0x31, 0x88,

    /* U+0042 "B" */
    0xf4, 0x63, 0x1f, 0x46, 0x31, 0xf0,

    /* U+0043 "C" */
    0xfc, 0x21, 0x8, 0x42, 0x11, 0x70,

    /* U+0044 "D" */
    0xf4, 0xa3, 0x18, 0xc6, 0x32, 0xe0,

    /* U+0045 "E" */
    0xfc, 0x21, 0xf, 0x42, 0x10, 0xf8,

    /* U+0046 "F" */
    0xfc, 0x21, 0xf, 0x42, 0x10, 0x80,

    /* U+0047 "G" */
    0x74, 0x61, 0xb, 0xc6, 0x31, 0x78,

    /* U+0048 "H" */
    0x8c, 0x63, 0x1f, 0xc6, 0x31, 0x88,

    /* U+0049 "I" */
    0xe9, 0x24, 0x92, 0xe0,

    /* U+004A "J" */
    0x8, 0x42, 0x10, 0xc6, 0x31, 0x70,

    /* U+004B "K" */
    0x9c, 0x29, 0x8c, 0x52, 0x51, 0x88,

    /* U+004C "L" */
    0x84, 0x21, 0x8, 0x42, 0x10, 0xf8,

    /* U+004D "M" */
    0xdd, 0x6b, 0x18, 0xc6, 0x31, 0x88,

    /* U+004E "N" */
    0xce, 0x6b, 0x38, 0xc6, 0x31, 0x88,

    /* U+004F "O" */
    0x74, 0x63, 0x18, 0xc6, 0x31, 0x70,

    /* U+0050 "P" */
    0xf4, 0x63, 0x1f, 0x42, 0x10, 0x80,

    /* U+0051 "Q" */
    0x70, 0x8, 0xa2, 0x8a, 0x28, 0xa2, 0x70, 0x40,
    0x3,

    /* U+0052 "R" */
    0xf4, 0x63, 0x1f, 0x52, 0x51, 0x88,

    /* U+0053 "S" */
    0x74, 0x61, 0x7, 0x4, 0x31, 0x70,

    /* U+0054 "T" */
    0xf9, 0x8, 0x42, 0x10, 0x84, 0x20,

    /* U+0055 "U" */
    0x8c, 0x63, 0x18, 0xc6, 0x31, 0x70,

    /* U+0056 "V" */
    0x8c, 0x63, 0x15, 0x29, 0x44, 0x20,

    /* U+0057 "W" */
    0xad, 0x6b, 0x5a, 0xd5, 0x4a, 0x50,

    /* U+0058 "X" */
    0x8c, 0x54, 0xa2, 0x29, 0x51, 0x88,

    /* U+0059 "Y" */
    0x8c, 0x54, 0xa2, 0x10, 0x84, 0x20,

    /* U+005A "Z" */
    0xf8, 0x44, 0x22, 0x21, 0x10, 0xf8,

    /* U+005B "[" */
    0xf2, 0x49, 0x24, 0x92, 0x70,

    /* U+005C "\\" */
    0x84, 0x10, 0x82, 0x10, 0x42, 0x8, 0x40,

    /* U+005D "]" */
    0xe4, 0x92, 0x49, 0x24, 0xf0,

    /* U+005E "^" */
    0x22, 0xa2,

    /* U+005F "_" */
    0xf8,

    /* U+0060 "`" */
    0xa5,

    /* U+0061 "a" */
    0x70, 0x5f, 0x18, 0xbc,

    /* U+0062 "b" */
    0x84, 0x21, 0xe8, 0xc6, 0x31, 0xf0,

    /* U+0063 "c" */
    0x74, 0x61, 0x8, 0xb8,

    /* U+0064 "d" */
    0x8, 0x42, 0xf8, 0xc6, 0x31, 0x78,

    /* U+0065 "e" */
    0x74, 0x7f, 0x8, 0xb8,

    /* U+0066 "f" */
    0x19, 0x8, 0x4f, 0x90, 0x84, 0x20,

    /* U+0067 "g" */
    0x7c, 0x63, 0x18, 0xbc, 0x31, 0x70,

    /* U+0068 "h" */
    0x84, 0x21, 0x6c, 0xc6, 0x31, 0x88,

    /* U+0069 "i" */
    0x40, 0x1, 0x92, 0x4b, 0x80,

    /* U+006A "j" */
    0x10, 0x0, 0x31, 0x11, 0x11, 0x11, 0xe0,

    /* U+006B "k" */
    0x84, 0x21, 0x2a, 0x62, 0x92, 0x88,

    /* U+006C "l" */
    0xc9, 0x24, 0x92, 0x60,

    /* U+006D "m" */
    0xf5, 0x6b, 0x5a, 0xd4,

    /* U+006E "n" */
    0xb6, 0x63, 0x18, 0xc4,

    /* U+006F "o" */
    0x74, 0x63, 0x18, 0xb8,

    /* U+0070 "p" */
    0xf4, 0xa3, 0x18, 0xfa, 0x10, 0x80,

    /* U+0071 "q" */
    0x7c, 0x63, 0x18, 0xbc, 0x21, 0x8,

    /* U+0072 "r" */
    0xb6, 0x61, 0x8, 0x40,

    /* U+0073 "s" */
    0x74, 0x5c, 0x18, 0xb8,

    /* U+0074 "t" */
    0x42, 0x11, 0xe4, 0x21, 0x9, 0x30,

    /* U+0075 "u" */
    0x8c, 0x63, 0x19, 0xb4,

    /* U+0076 "v" */
    0x8c, 0x54, 0xa2, 0x10,

    /* U+0077 "w" */
    0xad, 0x6b, 0x55, 0x28,

    /* U+0078 "x" */
    0x8a, 0x88, 0x45, 0x44,

    /* U+0079 "y" */
    0x8c, 0x63, 0x10, 0xbc, 0x31, 0x70,

    /* U+007A "z" */
    0xf8, 0x88, 0x88, 0x7c,

    /* U+007B "{" */
    0x18, 0x8, 0x42, 0x13, 0x4, 0x21, 0x8, 0x30,

    /* U+007C "|" */
    0xff, 0xf0,

    /* U+007D "}" */
    0xc2, 0x8, 0x42, 0x10, 0x64, 0x21, 0x9, 0x80,

    /* U+007E "~" */
    0x6d, 0x80,

    /* U+300C "「" */
    0xf8, 0x88, 0x88, 0x88,

    /* U+300D "」" */
    0x11, 0x11, 0x11, 0x1f,

    /* U+3044 "い" */
    0x40, 0x10, 0x48, 0xa, 0x2, 0x80, 0x61, 0x14,
    0x80, 0xc0,

    /* U+304B "か" */
    0x20, 0x8, 0x42, 0x13, 0xe2, 0x24, 0x89, 0x14,
    0x45, 0x10, 0x84, 0x21, 0x3, 0x80,

    /* U+3057 "し" */
    0x40, 0x81, 0x4, 0x8, 0x10, 0x20, 0xc1, 0x44,
    0x70,

    /* U+3059 "す" */
    0x2, 0x0, 0x43, 0xff, 0x81, 0x0, 0xe0, 0x24,
    0x4, 0x80, 0x70, 0x2, 0x0, 0x80, 0x60, 0x0,

    /* U+305B "せ" */
    0x1, 0x8, 0x42, 0x10, 0x9f, 0xf9, 0x8, 0x42,
    0x10, 0x9c, 0x20, 0x8, 0x1, 0xf8,

    /* U+3066 "て" */
    0xf, 0xfc, 0x80, 0x40, 0x20, 0x8, 0x2, 0x0,
    0x80, 0x10, 0x3, 0x80,

    /* U+3067 "で" */
    0xf, 0xde, 0x40, 0x11, 0x4, 0x90, 0x88, 0x10,
    0x2, 0x0, 0x20, 0x3, 0x80,

    /* U+306A "な" */
    0x8, 0x1, 0x1b, 0xf8, 0x88, 0x1, 0x8, 0x41,
    0x8, 0x22, 0x3c, 0x48, 0xc1, 0x14, 0x1c, 0x0,

    /* U+306B "に" */
    0x40, 0x11, 0xe8, 0x2, 0x0, 0x80, 0x21, 0x8,
    0x82, 0x20, 0x47, 0xd0, 0x0,

    /* U+306E "の" */
    0x1f, 0xa, 0x24, 0x86, 0x21, 0x90, 0x64, 0x16,
    0x8, 0xc,

    /* U+307E "ま" */
    0x4, 0x2, 0x3f, 0xe0, 0x87, 0xf8, 0x20, 0x10,
    0x78, 0x47, 0x22, 0x4e, 0x0,

    /* U+307F "み" */
    0x7c, 0x0, 0x90, 0x12, 0x2, 0x43, 0xf8, 0x91,
    0xa2, 0x2c, 0x84, 0x61, 0x0, 0xc0,

    /* U+3081 "め" */
    0x4, 0x1, 0x4, 0x41, 0x7c, 0x24, 0x99, 0x1a,
    0x86, 0x61, 0x90, 0x58, 0x20, 0x30,

    /* U+308A "り" */
    0x86, 0x18, 0x61, 0x86, 0x94, 0x41, 0x8, 0xc0,

    /* U+308F "わ" */
    0x20, 0x8, 0x2, 0x3, 0x9c, 0x28, 0x8c, 0x12,
    0x5, 0x81, 0xa0, 0x48, 0x22, 0x30,

    /* U+3092 "を" */
    0x10, 0x8, 0x3f, 0xc4, 0x3, 0x82, 0x2e, 0x39,
    0x28, 0x24, 0x10, 0x7, 0xc0,

    /* U+30BF "タ" */
    0x10, 0x10, 0x1f, 0x21, 0x41, 0x99, 0x6, 0x2,
    0x4, 0x18, 0xe0,

    /* U+30DC "ボ" */
    0x0, 0x40, 0xa4, 0x12, 0x2, 0xf, 0xfe, 0x8,
    0x1, 0x1, 0x24, 0x44, 0x50, 0x84, 0x10, 0x6,
    0x0,

    /* U+30EB "ル" */
    0x4, 0x9, 0x2, 0x40, 0x90, 0x24, 0x9, 0x12,
    0x45, 0x12, 0x44, 0xa1, 0x48, 0x60,

    /* U+30F3 "ン" */
    0xc0, 0x18, 0x0, 0x20, 0x10, 0x10, 0x8, 0x8,
    0x8, 0x18, 0x70, 0x0,

    /* U+30FB "・" */
    0xf0,

    /* U+30FC "ー" */
    0x80, 0x3f, 0xc0,

    /* U+4E0A "上" */
    0x4, 0x0, 0x80, 0x10, 0x2, 0x0, 0x7c, 0x8,
    0x1, 0x0, 0x20, 0x4, 0x0, 0x80, 0x10, 0x7f,
    0xf0,

    /* U+4E0D "不" */
    0xff, 0xe0, 0x20, 0x8, 0x2, 0x0, 0xd0, 0x69,
    0x31, 0x10, 0x21, 0x4, 0x0, 0x80, 0x10, 0x0,

    /* U+4ECA "今" */
    0xf, 0x2, 0x10, 0x81, 0x2f, 0xd8, 0x0, 0x0,
    0xf, 0xf0, 0x2, 0x0, 0x40, 0x30, 0x38, 0x0,

    /* U+523B "刻" */
    0x10, 0x2, 0x7, 0xf4, 0x88, 0x92, 0x12, 0x8a,
    0x4a, 0x48, 0x89, 0x65, 0x21, 0x4, 0xd0, 0xe1,
    0x30,

    /* U+53D6 "取" */
    0xfc, 0x9, 0x7d, 0xe0, 0xa5, 0x14, 0xa2, 0xf2,
    0x92, 0x52, 0x44, 0x79, 0x99, 0x48, 0x30, 0x80,

    /* U+53EF "可" */
    0xff, 0xe0, 0x10, 0x2, 0x3c, 0x44, 0x88, 0x91,
    0x12, 0x23, 0xc4, 0x0, 0x80, 0x10, 0xe, 0x0,

    /* U+53F3 "右" */
    0x4, 0x0, 0x83, 0xff, 0x82, 0x0, 0x40, 0x10,
    0x7, 0xf1, 0x82, 0xd0, 0x42, 0x8, 0x41, 0xf,
    0xe0,

    /* U+5408 "合" */
    0xe, 0x2, 0x20, 0x82, 0x20, 0x2b, 0xfa, 0x0,
    0x0, 0x1, 0xfc, 0x20, 0x84, 0x10, 0xfe, 0x0,

    /* U+571F "土" */
    0x4, 0x0, 0x80, 0x10, 0x2, 0x7, 0xfc, 0x8,
    0x1, 0x0, 0x20, 0x4, 0x0, 0x80, 0x10, 0x7f,
    0xf0,

    /* U+65E5 "日" */
    0xff, 0x81, 0x81, 0x81, 0x81, 0xff, 0x81, 0x81,
    0x81, 0x81, 0xff,

    /* U+660E "明" */
    0x7, 0xfe, 0x86, 0x50, 0xcb, 0xff, 0x43, 0x28,
    0x65, 0xff, 0xa1, 0x4, 0x21, 0x4, 0xc3, 0x80,

    /* U+6642 "時" */
    0x1, 0x0, 0x23, 0xdf, 0xc8, 0x89, 0x11, 0x3f,
    0xfc, 0x14, 0xff, 0x90, 0x52, 0x8b, 0xc9, 0x0,
    0x60,

    /* U+6708 "月" */
    0x7f, 0xa0, 0x50, 0x2f, 0xf4, 0xa, 0x5, 0xfe,
    0x81, 0x40, 0xc0, 0x60, 0xe0,

    /* U+6728 "木" */
    0x4, 0x0, 0x80, 0x10, 0x7f, 0xf0, 0x40, 0x1c,
    0x5, 0x41, 0x24, 0x44, 0x50, 0x84, 0x10, 0x2,
    0x0,

    /* U+679D "枝" */
    0x1, 0x4, 0x20, 0xff, 0xf0, 0x82, 0x10, 0x5f,
    0x98, 0x13, 0x22, 0xa4, 0x54, 0x50, 0x8e, 0x1e,
    0x30,

    /* U+6B21 "次" */
    0x4, 0x0, 0x82, 0x1f, 0xa2, 0x90, 0x92, 0x12,
    0x80, 0x40, 0x8, 0x42, 0x88, 0x52, 0x11, 0x4c,
    0x10,

    /* U+6C34 "水" */
    0x4, 0x0, 0x80, 0x11, 0x7a, 0x41, 0x50, 0x2c,
    0x9, 0x41, 0x24, 0x44, 0x50, 0x84, 0x10, 0xe,
    0x0,

    /* U+6D88 "消" */
    0x1, 0x0, 0x22, 0x24, 0xa2, 0xa0, 0x11, 0x1f,
    0xd2, 0x8, 0x7f, 0x8, 0x25, 0xfd, 0x20, 0xc4,
    0x30,

    /* U+6E08 "済" */
    0x2, 0x0, 0x42, 0x7f, 0xa4, 0x20, 0x49, 0xf,
    0x16, 0x18, 0x7e, 0x48, 0x49, 0xfa, 0x41, 0x48,
    0x20,

    /* U+6E90 "源" */
    0xf, 0xf1, 0x11, 0x2f, 0x85, 0x18, 0xbe, 0x94,
    0x42, 0x8a, 0x9f, 0x50, 0x90, 0x96, 0x26, 0x80,

    /* U+706B "火" */
    0x4, 0x0, 0x80, 0x10, 0x12, 0x22, 0x44, 0x89,
    0x11, 0x20, 0x50, 0xa, 0x2, 0x20, 0x82, 0x60,
    0x30,

    /* U+71C3 "燃" */
    0x0, 0x85, 0xd4, 0xaa, 0xd5, 0xfb, 0x29, 0x55,
    0x9, 0x21, 0x4a, 0x52, 0x28, 0x2, 0x29, 0x48,
    0x90,

    /* U+78BA "確" */
    0x1, 0x0, 0x23, 0xff, 0x95, 0x12, 0x28, 0x4f,
    0xdf, 0x26, 0xa4, 0x57, 0xea, 0x91, 0x52, 0x3b,
    0xf0,

    /* U+8AA4 "誤" */
    0xe3, 0xc1, 0x4b, 0xa9, 0x5, 0xee, 0x80, 0x1f,
    0xc0, 0xf, 0x7f, 0xa0, 0x14, 0x8b, 0xa0, 0x80,

    /* U+8CC7 "資" */
    0x4, 0x8, 0x80, 0x9f, 0x84, 0x91, 0x28, 0x88,
    0xaf, 0xe9, 0x4, 0x3f, 0x84, 0x10, 0xfe, 0x60,
    0x30,

    /* U+91D1 "金" */
    0xe, 0x2, 0x20, 0x82, 0x2f, 0xa8, 0x42, 0x8,
    0x1f, 0xf0, 0x20, 0x44, 0x44, 0x93, 0xff, 0x80
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 96, .box_w = 1, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1, .adv_w = 96, .box_w = 1, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 3, .adv_w = 96, .box_w = 3, .box_h = 4, .ofs_x = 1, .ofs_y = 6},
    {.bitmap_index = 5, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 11, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 17, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 23, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 29, .adv_w = 96, .box_w = 1, .box_h = 4, .ofs_x = 2, .ofs_y = 6},
    {.bitmap_index = 30, .adv_w = 96, .box_w = 3, .box_h = 12, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 35, .adv_w = 96, .box_w = 3, .box_h = 12, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 40, .adv_w = 96, .box_w = 5, .box_h = 7, .ofs_x = 0, .ofs_y = 1},
    {.bitmap_index = 45, .adv_w = 96, .box_w = 5, .box_h = 5, .ofs_x = 0, .ofs_y = 2},
    {.bitmap_index = 49, .adv_w = 96, .box_w = 3, .box_h = 4, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 51, .adv_w = 96, .box_w = 5, .box_h = 1, .ofs_x = 0, .ofs_y = 4},
    {.bitmap_index = 52, .adv_w = 96, .box_w = 3, .box_h = 3, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 54, .adv_w = 96, .box_w = 5, .box_h = 10, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 61, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 67, .adv_w = 96, .box_w = 3, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 71, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 77, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 83, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 89, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 95, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 101, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 107, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 113, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 119, .adv_w = 96, .box_w = 3, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 122, .adv_w = 96, .box_w = 3, .box_h = 8, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 125, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 131, .adv_w = 96, .box_w = 5, .box_h = 3, .ofs_x = 0, .ofs_y = 3},
    {.bitmap_index = 133, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 139, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 145, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 151, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 157, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 163, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 169, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 175, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 181, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 187, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 193, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 199, .adv_w = 96, .box_w = 3, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 203, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 209, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 215, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 221, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 227, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 233, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 239, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 245, .adv_w = 96, .box_w = 6, .box_h = 12, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 254, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 260, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 266, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 272, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 278, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 284, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 290, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 296, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 302, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 308, .adv_w = 96, .box_w = 3, .box_h = 12, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 313, .adv_w = 96, .box_w = 5, .box_h = 10, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 320, .adv_w = 96, .box_w = 3, .box_h = 12, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 325, .adv_w = 96, .box_w = 5, .box_h = 3, .ofs_x = 0, .ofs_y = 7},
    {.bitmap_index = 327, .adv_w = 96, .box_w = 5, .box_h = 1, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 328, .adv_w = 96, .box_w = 2, .box_h = 4, .ofs_x = 1, .ofs_y = 6},
    {.bitmap_index = 329, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 333, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 339, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 343, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 349, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 353, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 359, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 365, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 371, .adv_w = 96, .box_w = 3, .box_h = 11, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 376, .adv_w = 96, .box_w = 4, .box_h = 13, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 383, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 389, .adv_w = 96, .box_w = 3, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 393, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 397, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 401, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 405, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 411, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 417, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 421, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 425, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 431, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 435, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 439, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 443, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 447, .adv_w = 96, .box_w = 5, .box_h = 9, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 453, .adv_w = 96, .box_w = 5, .box_h = 6, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 457, .adv_w = 96, .box_w = 5, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 465, .adv_w = 96, .box_w = 1, .box_h = 12, .ofs_x = 2, .ofs_y = -1},
    {.bitmap_index = 467, .adv_w = 96, .box_w = 5, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 475, .adv_w = 96, .box_w = 5, .box_h = 2, .ofs_x = 0, .ofs_y = 7},
    {.bitmap_index = 477, .adv_w = 192, .box_w = 4, .box_h = 8, .ofs_x = 6, .ofs_y = 3},
    {.bitmap_index = 481, .adv_w = 192, .box_w = 4, .box_h = 8, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 485, .adv_w = 192, .box_w = 10, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 495, .adv_w = 192, .box_w = 10, .box_h = 11, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 509, .adv_w = 192, .box_w = 7, .box_h = 10, .ofs_x = 3, .ofs_y = -1},
    {.bitmap_index = 518, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 534, .adv_w = 192, .box_w = 10, .box_h = 11, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 548, .adv_w = 192, .box_w = 10, .box_h = 9, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 560, .adv_w = 192, .box_w = 11, .box_h = 9, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 573, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 589, .adv_w = 192, .box_w = 10, .box_h = 10, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 602, .adv_w = 192, .box_w = 10, .box_h = 8, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 612, .adv_w = 192, .box_w = 9, .box_h = 11, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 625, .adv_w = 192, .box_w = 11, .box_h = 10, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 639, .adv_w = 192, .box_w = 10, .box_h = 11, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 653, .adv_w = 192, .box_w = 6, .box_h = 10, .ofs_x = 3, .ofs_y = -1},
    {.bitmap_index = 661, .adv_w = 192, .box_w = 10, .box_h = 11, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 675, .adv_w = 192, .box_w = 9, .box_h = 11, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 688, .adv_w = 192, .box_w = 8, .box_h = 11, .ofs_x = 2, .ofs_y = -1},
    {.bitmap_index = 699, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 716, .adv_w = 192, .box_w = 10, .box_h = 11, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 730, .adv_w = 192, .box_w = 9, .box_h = 10, .ofs_x = 2, .ofs_y = -1},
    {.bitmap_index = 742, .adv_w = 192, .box_w = 2, .box_h = 2, .ofs_x = 4, .ofs_y = 3},
    {.bitmap_index = 743, .adv_w = 192, .box_w = 9, .box_h = 2, .ofs_x = 1, .ofs_y = 4},
    {.bitmap_index = 746, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 763, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 779, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 795, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 812, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 828, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 844, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 861, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 877, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 894, .adv_w = 192, .box_w = 8, .box_h = 11, .ofs_x = 2, .ofs_y = -1},
    {.bitmap_index = 905, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 921, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 938, .adv_w = 192, .box_w = 9, .box_h = 11, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 951, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 968, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 985, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1002, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1019, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1036, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1053, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1069, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1086, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1103, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1120, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1136, .adv_w = 192, .box_w = 11, .box_h = 12, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 1153, .adv_w = 192, .box_w = 11, .box_h = 11, .ofs_x = 0, .ofs_y = -1}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/

static const uint16_t unicode_list_1[] = {
    0x0, 0x1, 0x38, 0x3f, 0x4b, 0x4d, 0x4f, 0x5a,
    0x5b, 0x5e, 0x5f, 0x62, 0x72, 0x73, 0x75, 0x7e,
    0x83, 0x86, 0xb3, 0xd0, 0xdf, 0xe7, 0xef, 0xf0,
    0x1dfe, 0x1e01, 0x1ebe, 0x222f, 0x23ca, 0x23e3, 0x23e7, 0x23fc,
    0x2713, 0x35d9, 0x3602, 0x3636, 0x36fc, 0x371c, 0x3791, 0x3b15,
    0x3c28, 0x3d7c, 0x3dfc, 0x3e84, 0x405f, 0x41b7, 0x48ae, 0x5a98,
    0x5cbb, 0x61c5
};

/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 32, .range_length = 95, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 12300, .range_length = 25030, .glyph_id_start = 96,
        .unicode_list = unicode_list_1, .glyph_id_ofs_list = NULL, .list_length = 50, .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 2,
    .bpp = 1,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
};



/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t kyou_font_12 = {
#else
lv_font_t kyou_font_12 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 14,          /*The maximum line height required by the font*/
    .base_line = 3,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -1,
    .underline_thickness = 1,
#endif
    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
};



#endif /*#if KYOU_FONT_12*/

