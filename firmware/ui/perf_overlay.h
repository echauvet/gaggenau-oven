// Performance overlay: CPU load of the two cores and free internal RAM
// (SRAM), shown in the bottom-left corner above every page.
// Enabled from Settings > Info (global perf_overlay_on, saved). The label lives
// on LVGL's top layer, so it stays in the foreground whatever the page,
// including the sleep screen and page transitions. It never takes a touch:
// neither the label nor the top layer is clickable, so LVGL's hit test passes
// every press, swipe and scroll through to the page underneath.
// Refreshed every 2 s by four.yaml, right after cpu_sample() (sysinfo.h).
#pragma once
#include <cstdio>
#include "esp_heap_caps.h"
#include "lvgl.h"
#include "anim_step.h"   // label_set()
#include "i18n.h"
#include "sysinfo.h"

namespace perf_overlay {

static lv_obj_t *label_ = nullptr;

// Creates the label once (at boot), hidden
static inline void build(const lv_font_t *font) {
  if (label_ != nullptr) return;
  lv_obj_t *top = lv_layer_top();
  lv_obj_set_clickable(top, false);   // already LVGL's default
  label_ = lv_label_create(top);
  lv_obj_set_clickable(label_, false);
  lv_obj_set_click_focusable(label_, false);
  lv_obj_set_scrollable(label_, false);
  lv_obj_set_gesture_bubble(label_, false);
  lv_obj_set_ignore_layout(label_, true);
  lv_obj_set_style_text_font(label_, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(label_, lv_color_hex(0xE8EAF0), LV_PART_MAIN);
  lv_obj_set_style_bg_color(label_, lv_color_hex(0x000000), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(label_, LV_OPA_70, LV_PART_MAIN);
  lv_obj_set_style_radius(label_, 6, LV_PART_MAIN);
  lv_obj_set_style_pad_hor(label_, 6, LV_PART_MAIN);
  lv_obj_set_style_pad_ver(label_, 2, LV_PART_MAIN);
  lv_obj_align(label_, LV_ALIGN_BOTTOM_LEFT, 2, -2);
  label_set(label_, "");
  lv_obj_set_hidden(label_, true);
}

// Shows or hides the overlay and refreshes its text when shown
static inline void update(bool on) {
  if (label_ == nullptr) return;
  if (!on) {
    if (!lv_obj_is_hidden(label_)) lv_obj_set_hidden(label_, true);
    return;
  }
  char ram[16], t[64];
  info_size(ram, sizeof(ram), heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  if (cpu_load[0] < 0) snprintf(t, sizeof(t), tr(S_FMT_PERF_OVERLAY), 0, 0, ram);
  else snprintf(t, sizeof(t), tr(S_FMT_PERF_OVERLAY), cpu_load[0], cpu_load[1], ram);
  label_set(label_, t);
  if (lv_obj_is_hidden(label_)) lv_obj_set_hidden(label_, false);
}

}  // namespace perf_overlay
