// Page transitions with snapshots ("photos") instead of live rendering.
//
// LVGL's own slide (lv_screen_load_anim) redraws BOTH screens completely, all
// their widgets, at every frame of the 260 ms slide: more than one frame
// period here, so the screen was seen "filling up" strip by strip.
// Here, at the start of a slide, each screen is rendered ONCE into an image
// (lv_snapshot, two persistent 480x320 RGB565 buffers in PSRAM, 300 kB each),
// a temporary screen holding just these two images is shown and the images
// slide; at the end the real new screen is loaded without animation.
//
// Every page change goes through lv_screen_load_anim (ESPHome's
// lvgl.page.show and our gesture_go()): the linker redirects all calls from
// the ESPHome code to __wrap_lv_screen_load_anim below (build flag
// -Wl,--wrap=lv_screen_load_anim in four.yaml). Slides (MOVE / OVER / OUT)
// are taken over; fades and instant loads go to LVGL's own function.
// Switched by FAST_SLIDE_ENABLED (four.yaml, BUILD SETTINGS: fast_slide).
//
// During a slide, lv_screen_active() is the temporary screen: code that
// asks "which page is shown" uses screen_shown(), which answers the page
// being slid to.
#pragma once
#include <cstdint>
#include "lvgl.h"

#ifndef FAST_SLIDE_ENABLED
#define FAST_SLIDE_ENABLED 1
#endif

extern "C" void __real_lv_screen_load_anim(lv_obj_t *scr, lv_screen_load_anim_t anim, uint32_t time, uint32_t delay,
                                           bool auto_del);

namespace fast_slide {

static lv_obj_t *target_ = nullptr;   // page being slid to (nullptr: no slide)
static lv_obj_t *tr_ = nullptr, *img_old_ = nullptr, *img_new_ = nullptr;
static lv_draw_buf_t *buf_old_ = nullptr, *buf_new_ = nullptr;
static int32_t dx_old_, dy_old_, dx_new_, dy_new_;   // move of each image over the slide

// End of the slide: the real page, without animation. from_anim: called by
// the slide's own completion (its animation is being removed by LVGL)
static void finish_(bool from_anim = false) {
  if (target_ == nullptr) return;
  lv_obj_t *t = target_;
  target_ = nullptr;
  if (!from_anim) lv_anim_delete(tr_, nullptr);
  __real_lv_screen_load_anim(t, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, false);
}

static void anim_cb_(void *, int32_t v) {   // v: 0..1000
  lv_obj_set_pos(img_old_, dx_old_ * v / 1000, dy_old_ * v / 1000);
  lv_obj_set_pos(img_new_, dx_new_ - dx_new_ * v / 1000, dy_new_ - dy_new_ * v / 1000);
}

static bool setup_() {
  if (tr_ != nullptr) return true;
  buf_old_ = lv_draw_buf_create(480, 320, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
  buf_new_ = lv_draw_buf_create(480, 320, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
  if (buf_old_ == nullptr || buf_new_ == nullptr) return false;
  tr_ = lv_obj_create(nullptr);
  lv_obj_remove_style_all(tr_);
  lv_obj_set_style_bg_color(tr_, lv_color_black(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(tr_, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_remove_flag(tr_, LV_OBJ_FLAG_SCROLLABLE);
  img_old_ = lv_image_create(tr_);
  img_new_ = lv_image_create(tr_);
  for (lv_obj_t *i : {img_old_, img_new_}) lv_obj_remove_flag(i, LV_OBJ_FLAG_CLICKABLE);
  return true;
}

// Slide offsets (pixels the new image starts away, the old one goes away)
static bool offsets_(lv_screen_load_anim_t anim) {
  const int32_t W = 480, H = 320;
  dx_old_ = dy_old_ = dx_new_ = dy_new_ = 0;
  bool new_on_top = true;
  switch (anim) {
    case LV_SCREEN_LOAD_ANIM_MOVE_LEFT: dx_new_ = W; dx_old_ = -W; break;
    case LV_SCREEN_LOAD_ANIM_MOVE_RIGHT: dx_new_ = -W; dx_old_ = W; break;
    case LV_SCREEN_LOAD_ANIM_MOVE_TOP: dy_new_ = H; dy_old_ = -H; break;
    case LV_SCREEN_LOAD_ANIM_MOVE_BOTTOM: dy_new_ = -H; dy_old_ = H; break;
    case LV_SCREEN_LOAD_ANIM_OVER_LEFT: dx_new_ = W; break;
    case LV_SCREEN_LOAD_ANIM_OVER_RIGHT: dx_new_ = -W; break;
    case LV_SCREEN_LOAD_ANIM_OVER_TOP: dy_new_ = H; break;
    case LV_SCREEN_LOAD_ANIM_OVER_BOTTOM: dy_new_ = -H; break;
    case LV_SCREEN_LOAD_ANIM_OUT_LEFT: dx_old_ = -W; new_on_top = false; break;
    case LV_SCREEN_LOAD_ANIM_OUT_RIGHT: dx_old_ = W; new_on_top = false; break;
    case LV_SCREEN_LOAD_ANIM_OUT_TOP: dy_old_ = -H; new_on_top = false; break;
    case LV_SCREEN_LOAD_ANIM_OUT_BOTTOM: dy_old_ = H; new_on_top = false; break;
    default: return false;   // fades, none: LVGL's own
  }
  if (new_on_top) lv_obj_move_foreground(img_new_);
  else lv_obj_move_foreground(img_old_);
  return true;
}

}  // namespace fast_slide

// "Which page is shown": the page being slid to during a slide
static inline lv_obj_t *screen_shown() {
  return fast_slide::target_ != nullptr ? fast_slide::target_ : lv_screen_active();
}

extern "C" void __wrap_lv_screen_load_anim(lv_obj_t *scr, lv_screen_load_anim_t anim, uint32_t time, uint32_t delay,
                                           bool auto_del) {
  using namespace fast_slide;
  finish_();   // a slide still running ends at once
  lv_obj_t *old = lv_screen_active();
  if (!FAST_SLIDE_ENABLED || time == 0 || delay != 0 || auto_del || scr == old || old == nullptr ||
      !setup_() || !offsets_(anim)) {
    __real_lv_screen_load_anim(scr, anim, time, delay, auto_del);
    return;
  }
  // The two photos (the new page with its layout up to date)
  lv_obj_update_layout(scr);
  if (lv_snapshot_take_to_draw_buf(old, LV_COLOR_FORMAT_RGB565, buf_old_) != LV_RESULT_OK ||
      lv_snapshot_take_to_draw_buf(scr, LV_COLOR_FORMAT_RGB565, buf_new_) != LV_RESULT_OK) {
    __real_lv_screen_load_anim(scr, anim, time, delay, auto_del);
    return;
  }
  lv_image_cache_drop(buf_old_);
  lv_image_cache_drop(buf_new_);
  lv_image_set_src(img_old_, buf_old_);
  lv_image_set_src(img_new_, buf_new_);
  lv_obj_invalidate(img_old_);
  lv_obj_invalidate(img_new_);
  anim_cb_(nullptr, 0);
  target_ = scr;
  __real_lv_screen_load_anim(tr_, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, false);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, tr_);
  lv_anim_set_exec_cb(&a, anim_cb_);
  lv_anim_set_values(&a, 0, 1000);
  lv_anim_set_duration(&a, time);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_completed_cb(&a, [](lv_anim_t *) { fast_slide::finish_(true); });
  lv_anim_start(&a);
}
