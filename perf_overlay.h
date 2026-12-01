// Performance overlay: CPU load of the two cores and free internal RAM
// (SRAM), shown in the bottom-left corner above every page.
// Enabled from Settings > Info (global perf_overlay, saved). The label lives
// on LVGL's top layer, so it stays in the foreground whatever the page,
// including the sleep screen and page transitions. It never takes a touch:
// neither the label nor the top layer is clickable, so LVGL's hit test passes
// every press, swipe and scroll through to the page underneath.
// Refreshed every 2 s by four.yaml, right after cpu_sample() (sysinfo.h).
#pragma once
#include <cstdio>
#include "esp_heap_caps.h"
#include "lvgl.h"
#include "i18n.h"
#include "sysinfo.h"

namespace perf_overlay {

static lv_obj_t *label_ = nullptr;

// Creates the label once (at boot), hidden
static inline void build(const lv_font_t *font) {
  if (label_ != nullptr) return;
  lv_obj_t *top = lv_layer_top();
  lv_obj_remove_flag(top, LV_OBJ_FLAG_CLICKABLE);   // already LVGL's default
  label_ = lv_label_create(top);
  lv_obj_remove_flag(label_, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(label_, LV_OBJ_FLAG_CLICK_FOCUSABLE);
  lv_obj_remove_flag(label_, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(label_, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_add_flag(label_, LV_OBJ_FLAG_IGNORE_LAYOUT);
  lv_obj_set_style_text_font(label_, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(label_, lv_color_hex(0xE8EAF0), LV_PART_MAIN);
  lv_obj_set_style_bg_color(label_, lv_color_hex(0x000000), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(label_, LV_OPA_70, LV_PART_MAIN);
  lv_obj_set_style_radius(label_, 6, LV_PART_MAIN);
  lv_obj_set_style_pad_hor(label_, 6, LV_PART_MAIN);
  lv_obj_set_style_pad_ver(label_, 2, LV_PART_MAIN);
  lv_obj_align(label_, LV_ALIGN_BOTTOM_LEFT, 2, -2);
  lv_label_set_text(label_, "");
  lv_obj_add_flag(label_, LV_OBJ_FLAG_HIDDEN);
}

// Shows or hides the overlay and refreshes its text when shown
static inline void update(bool on) {
  if (label_ == nullptr) return;
  if (!on) {
    if (!lv_obj_has_flag(label_, LV_OBJ_FLAG_HIDDEN)) lv_obj_add_flag(label_, LV_OBJ_FLAG_HIDDEN);
    return;
  }
  char ram[16], t[64];
  info_size(ram, sizeof(ram), heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  if (cpu_load[0] < 0) snprintf(t, sizeof(t), tr(S_FMT_PERF_OVERLAY), 0, 0, ram);
  else snprintf(t, sizeof(t), tr(S_FMT_PERF_OVERLAY), cpu_load[0], cpu_load[1], ram);
  lv_label_set_text(label_, t);
  if (lv_obj_has_flag(label_, LV_OBJ_FLAG_HIDDEN)) lv_obj_remove_flag(label_, LV_OBJ_FLAG_HIDDEN);
}

}  // namespace perf_overlay
