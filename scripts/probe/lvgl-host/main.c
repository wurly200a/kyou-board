/* phase03 Step 0 の調査: 128x64 I1 の表示に仮の画面を描き、フレームバッファを PNG に出す。PROBE_SDL なら SDL ウィンドウも */
#include "lvgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int png1_write(const char*path,const uint8_t*bits,int w,int h,int scale);
#define W 128
#define H 64
static uint8_t draw_buf[8 + W*H/8];         /* I1: 先頭 8 バイトはパレット */
static uint8_t fb[W*H/8];                   /* 1 = 点灯(白) */
static int flushes;
static void flush_cb(lv_display_t*d,const lv_area_t*a,uint8_t*px){
  (void)a; memcpy(fb,px+8,sizeof fb); flushes++; lv_display_flush_ready(d);}
static void build_screen(lv_obj_t*scr){
  lv_obj_set_style_bg_color(scr,lv_color_black(),0); lv_obj_set_style_bg_opa(scr,LV_OPA_COVER,0);
  lv_obj_t*box=lv_obj_create(scr); lv_obj_set_size(box,W,H); lv_obj_set_pos(box,0,0);
  lv_obj_set_style_bg_opa(box,LV_OPA_TRANSP,0); lv_obj_set_style_border_color(box,lv_color_white(),0);
  lv_obj_set_style_border_width(box,1,0); lv_obj_set_style_radius(box,0,0); lv_obj_set_style_pad_all(box,0,0);
  lv_obj_remove_flag(box,LV_OBJ_FLAG_SCROLLABLE);
  const char*lines[]={"kyou-board","LVGL " LVGL_VERSION_INFO "", "128x64 1bit"};
  char ver[32]; snprintf(ver,sizeof ver,"LVGL %d.%d.%d",LVGL_VERSION_MAJOR,LVGL_VERSION_MINOR,LVGL_VERSION_PATCH); lines[1]=ver;
  for(int i=0;i<3;i++){lv_obj_t*l=lv_label_create(box);lv_label_set_text(l,lines[i]);
    lv_obj_set_style_text_color(l,lv_color_white(),0);lv_obj_set_pos(l,4,4+i*12);}
}
int main(int argc,char**argv){
  const char*out=argc>1?argv[1]:"screen.png"; int sdl_secs=argc>2?atoi(argv[2]):0;
  lv_init();
  lv_display_t*d=lv_display_create(W,H);
  lv_display_set_color_format(d,LV_COLOR_FORMAT_I1);
  lv_display_set_buffers(d,draw_buf,NULL,sizeof draw_buf,LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(d,flush_cb);
  build_screen(lv_display_get_screen_active(d));
  lv_refr_now(d);
  png1_write(out,fb,W,H,4);
  int on=0; for(size_t i=0;i<sizeof fb;i++) on+=__builtin_popcount(fb[i]);
  printf("flushes=%d lit_pixels=%d png=%s\n",flushes,on,out);
#ifdef PROBE_SDL
  if(sdl_secs>0){
    lv_display_t*w=lv_sdl_window_create(W,H); lv_sdl_window_set_zoom(w,4);
    build_screen(lv_display_get_screen_active(w));
    for(int ms=0;ms<sdl_secs*1000;ms+=10){lv_tick_inc(10);lv_timer_handler();SDL_Delay(10);}
    printf("sdl window ran %d s\n",sdl_secs);
  }
#else
  (void)sdl_secs;
#endif
  return 0;
}
