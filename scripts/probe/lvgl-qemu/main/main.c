/* phase03 Step 0 の調査: I1 128x64 に描き、RGB565 の 4 倍に変換して QEMU の仮想パネルへ */
#include <stdio.h>
#include <string.h>
#include "esp_timer.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_qemu_rgb.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#define W 128
#define H 64
#define Z 4
static uint8_t draw_buf[8 + W * H / 8];
static esp_lcd_panel_handle_t panel;
static int flushes;
static uint16_t *qfb;  /* 仮想パネルのフレームバッファ(W*Z x H*Z、RGB565) */
static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
  (void)a; const uint8_t *bits = px + 8;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      uint16_t c = (bits[y * (W / 8) + x / 8] >> (7 - x % 8)) & 1 ? 0xFFFF : 0x0000;
      for (int j = 0; j < Z; j++) for (int k = 0; k < Z; k++) qfb[(y * Z + j) * W * Z + x * Z + k] = c;
    }
#ifndef PROBE_QEMU_NO_REFRESH
  esp_lcd_rgb_qemu_refresh(panel);  /* -display none では QEMU が更新しないため戻らない(調査で確認)。-display sdl(offscreen)なら戻る */
#endif
  flushes++; lv_display_flush_ready(d);
}
void app_main(void) {
  esp_lcd_rgb_qemu_config_t cfg = { .width = W * Z, .height = H * Z, .bpp = RGB_QEMU_BPP_16 };
  esp_err_t err = esp_lcd_new_rgb_qemu(&cfg, &panel);
  printf("probe: esp_lcd_new_rgb_qemu=%s\n", esp_err_to_name(err));
  if (err != ESP_OK) return;
  esp_lcd_rgb_qemu_get_frame_buffer(panel, (void **)&qfb);
  lv_init();
  lv_display_t *d = lv_display_create(W, H);
  lv_display_set_color_format(d, LV_COLOR_FORMAT_I1);
  lv_display_set_buffers(d, draw_buf, NULL, sizeof draw_buf, LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(d, flush_cb);
  lv_obj_t *scr = lv_display_get_screen_active(d);
  lv_obj_set_style_bg_color(scr, lv_color_black(), 0); lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(scr, lv_color_white(), 0); lv_obj_set_style_border_width(scr, 1, 0);
  char ver[32]; snprintf(ver, sizeof ver, "LVGL %d.%d.%d", LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH);
  const char *lines[] = {"kyou-board", ver, "QEMU RGB565 x4"};
  for (int i = 0; i < 3; i++) { lv_obj_t *l = lv_label_create(scr); lv_label_set_text(l, lines[i]);
    lv_obj_set_style_text_color(l, lv_color_white(), 0); lv_obj_set_pos(l, 4, 4 + i * 12); }
  int64_t t0 = esp_timer_get_time();
  lv_refr_now(d);
  printf("probe: flushes=%d render+flush=%lld us\n", flushes, (long long)(esp_timer_get_time() - t0));
  printf("probe: screen ready\n");
  while (1) vTaskDelay(pdMS_TO_TICKS(1000));
}
