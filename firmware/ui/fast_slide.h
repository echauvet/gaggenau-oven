// Page transitions with a snapshot ("photo") of the page being slid to.
//
// LVGL's own slide (lv_screen_load_anim) redraws BOTH screens completely, all
// their widgets, at every frame of the 260 ms slide: more than one frame
// period here, so the screen was seen "filling up" strip by strip.
// Here, at the start of a slide, only the NEW page is rendered once into an
// image (lv_snapshot, one persistent 480x320 RGB565 buffer in PSRAM, 300 kB).
// LVGL then slides, with its own animation, from the page shown (still drawn
// live) to a light temporary screen holding just that image; once there,
// the real new page replaces it without animation (identical picture).
// Measured before (2026-12-02): photographing BOTH pages cost ~150-200 ms
// before the slide could start; one photo halves that delay.
//
// Every page change goes through lv_screen_load_anim (ESPHome's
// lvgl.page.show and our gesture_go()): the linker redirects all calls from
// the ESPHome code to __wrap_lv_screen_load_anim below (build flag
// -Wl,--wrap=lv_screen_load_anim in four.yaml). Slides (MOVE / OVER / OUT)
// are taken over; fades and instant loads go to LVGL's own function.
// Fades (FADE_IN / FADE_ON / FADE_OUT) are done with the backlight
// (bl_fade.h): backlight down, page changed at once in the dark, backlight
// back up. Switched by FAST_SLIDE_ENABLED (four.yaml, BUILD SETTINGS:
// fast_slide), like the slides.
//
// During a slide, lv_screen_active() is the temporary screen: code that
// asks "which page is shown" uses screen_shown(), which answers the page
// being slid to.
#pragma once
#include <functional>
#include "mem_guard.h"   // PSRAM reserve
#include <cstdint>
#include "lvgl.h"
#include "bl_fade.h"

#ifndef FAST_SLIDE_ENABLED
#define FAST_SLIDE_ENABLED 1
#endif

extern "C" void __real_lv_screen_load_anim(lv_obj_t *scr, lv_screen_load_anim_t anim, uint32_t time, uint32_t delay,
                                           bool auto_del);

namespace fast_slide {

static lv_obj_t *target_ = nullptr;   // page being slid / faded to (nullptr: none)
static lv_obj_t *tr_ = nullptr, *img_ = nullptr;   // temporary screen and its image (the photo)
static lv_draw_buf_t *buf_ = nullptr;              // the photo: 480x320 RGB565, created once
static lv_timer_t *fade_timer_ = nullptr;   // backlight fade: dark, page not changed yet
static float fade_level_ = 1.0f;            // backlight level to come back to
static uint32_t fade_half_ = 100;           // ms down, then ms up
// Optional: may change the page asked for (and its animation / duration)
// before anything is done; four.yaml uses it to show the time setting page
// instead of the main page while the time is unknown
static std::function<void(lv_obj_t *&, lv_screen_load_anim_t &, uint32_t &)> redirect_;

// End of the slide / fade: the real page, without animation (for a fade,
// in the dark, then the backlight back up)
static void finish_() {
  if (target_ == nullptr) return;
  lv_obj_t *t = target_;
  target_ = nullptr;
  bool fade = fade_timer_ != nullptr;
  if (fade) {
    lv_timer_delete(fade_timer_);
    fade_timer_ = nullptr;
  }
  __real_lv_screen_load_anim(t, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, false);
  if (fade) bl_fade::set_(fade_level_, fade_half_);
}

static bool is_fade_(lv_screen_load_anim_t anim) {
  return anim == LV_SCREEN_LOAD_ANIM_FADE_IN || anim == LV_SCREEN_LOAD_ANIM_FADE_ON ||
         anim == LV_SCREEN_LOAD_ANIM_FADE_OUT;
}

// Transition counter: a deferred end (lv_async_call) belongs to the
// transition it was queued for; a later one (slide cut short by another
// swipe or a fade) ignores it, instead of being ended at once.
static uint32_t gen_ = 0;

static bool setup_() {
  if (tr_ != nullptr) return true;
  // created once, kept: only when PSRAM has room (else LVGL's own slide)
  if (!mem_guard::psram_room(480 * 320 * 2, "slide image")) return false;
  buf_ = lv_draw_buf_create(480, 320, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
  if (buf_ == nullptr) return false;
  tr_ = lv_obj_create(nullptr);
  lv_obj_remove_style_all(tr_);
  lv_obj_set_style_bg_color(tr_, lv_color_black(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(tr_, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_scrollable(tr_, false);
  img_ = lv_image_create(tr_);
  lv_obj_set_pos(img_, 0, 0);
  lv_obj_set_clickable(img_, false);
  // Slide over: the real page takes over (deferred: not from inside LVGL's
  // screen-load sequence)
  lv_obj_add_event_cb(tr_, [](lv_event_t *) {
    lv_async_call([](void *g) {
      if ((uint32_t) (uintptr_t) g == gen_) finish_();
    }, (void *) (uintptr_t) gen_);
  }, LV_EVENT_SCREEN_LOADED, nullptr);
  return true;
}

static bool is_slide_(lv_screen_load_anim_t anim) {
  switch (anim) {
    case LV_SCREEN_LOAD_ANIM_MOVE_LEFT: case LV_SCREEN_LOAD_ANIM_MOVE_RIGHT:
    case LV_SCREEN_LOAD_ANIM_MOVE_TOP: case LV_SCREEN_LOAD_ANIM_MOVE_BOTTOM:
    case LV_SCREEN_LOAD_ANIM_OVER_LEFT: case LV_SCREEN_LOAD_ANIM_OVER_RIGHT:
    case LV_SCREEN_LOAD_ANIM_OVER_TOP: case LV_SCREEN_LOAD_ANIM_OVER_BOTTOM:
    case LV_SCREEN_LOAD_ANIM_OUT_LEFT: case LV_SCREEN_LOAD_ANIM_OUT_RIGHT:
    case LV_SCREEN_LOAD_ANIM_OUT_TOP: case LV_SCREEN_LOAD_ANIM_OUT_BOTTOM:
      return true;
    default:
      return false;   // fades, none: LVGL's own
  }
}

}  // namespace fast_slide

// "Which page is shown": the page being slid to during a slide
static inline lv_obj_t *screen_shown() {
  return fast_slide::target_ != nullptr ? fast_slide::target_ : lv_screen_active();
}

extern "C" void __wrap_lv_screen_load_anim(lv_obj_t *scr, lv_screen_load_anim_t anim, uint32_t time, uint32_t delay,
                                           bool auto_del) {
  using namespace fast_slide;
  if (redirect_) {
    redirect_(scr, anim, time);
    if (scr == screen_shown()) return;   // already there (or going there)
  }
  bool fading = fade_timer_ != nullptr;
  float level = fade_level_;
  finish_();   // a slide / fade still running: its real page first
  gen_++;      // its deferred end (if queued) no longer applies
  lv_obj_t *old = lv_screen_active();
  // Fade: with the backlight (dark, page changed, light back)
  if (FAST_SLIDE_ENABLED && is_fade_(anim) && time > 0 && delay == 0 && !auto_del && scr != old &&
      bl_fade::ready()) {
    fade_level_ = fading ? level : bl_fade::take_level();   // a fade cut short: its level
    fade_half_ = time / 2 < 90 ? 90 : time / 2;
    if (fade_level_ <= bl_fade::DARK * 2) {   // already dark: nothing to dim
      __real_lv_screen_load_anim(scr, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, false);
      return;
    }
    target_ = scr;
    bl_fade::set_(bl_fade::DARK, fade_half_);
    fade_timer_ = lv_timer_create([](lv_timer_t *) { fast_slide::finish_(); }, fade_half_ + 10, nullptr);
    lv_timer_set_repeat_count(fade_timer_, 1);
    lv_timer_set_auto_delete(fade_timer_, false);   // deleted by finish_()
    return;
  }
  if (!FAST_SLIDE_ENABLED || time == 0 || delay != 0 || auto_del || scr == old || old == nullptr ||
      old == tr_ || !is_slide_(anim) || !setup_()) {
    __real_lv_screen_load_anim(scr, anim, time, delay, auto_del);
    return;
  }
  // The photo of the new page (its layout up to date)
  lv_obj_update_layout(scr);
  if (lv_snapshot_take_to_draw_buf(scr, LV_COLOR_FORMAT_RGB565, buf_) != LV_RESULT_OK) {
    __real_lv_screen_load_anim(scr, anim, time, delay, auto_del);
    return;
  }
  lv_image_set_src(img_, buf_);
  lv_obj_invalidate(img_);
  target_ = scr;
  __real_lv_screen_load_anim(tr_, anim, time, 0, false);   // LVGL's slide: live old page -> photo
}
