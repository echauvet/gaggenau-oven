// Swipe gestures between the LVGL pages of four.yaml.
#pragma once
#include "lvgl.h"

// Direction of the current gesture, or LV_DIR_NONE if the finger started on a
// widget adjusted by dragging (slider, roller, arc): avoids changing page by
// accident while adjusting a value.
static inline lv_dir_t gesture_dir() {
  lv_indev_t *in = lv_indev_active();
  if (in == nullptr) return LV_DIR_NONE;
  for (lv_obj_t *o = lv_indev_get_active_obj(); o != nullptr; o = lv_obj_get_parent(o)) {
    if (lv_obj_check_type(o, &lv_slider_class) || lv_obj_check_type(o, &lv_roller_class) ||
        lv_obj_check_type(o, &lv_arc_class))
      return LV_DIR_NONE;
  }
  lv_dir_t d = lv_indev_get_gesture_dir(in);
  lv_indev_wait_release(in);  // no spurious click on release
  return d;
}

// Shows a page with an animation (fade by default, like the rest of the
// UI). "Smartphone" gestures: MOVE_LEFT / MOVE_RIGHT between tabs,
// OVER_BOTTOM (sheet sliding down) and OUT_TOP (sheet sliding back up).
static inline void gesture_go(lv_obj_t *page, lv_screen_load_anim_t anim = LV_SCREEN_LOAD_ANIM_FADE_IN) {
  uint32_t fmt_dur = anim == LV_SCREEN_LOAD_ANIM_FADE_IN ? 200 : 260;
  lv_screen_load_anim(page, anim, fmt_dur, 0, false);
}
