// Remote order window: shows that someone took control of the oven from
// Home Assistant, a voice assistant or the MCP server (any ESPHome API client).
// A card on the top layer (over any page, the sleep screen included): a title,
// the latest order in large type and up to two previous ones below, dimmer.
// Each order restarts its display time; a touch on the card closes it.
#pragma once

#include <cstdio>
#include <cstring>
#include "lvgl.h"
#include "anim_step.h"   // label_set(), utf8_copy()

namespace order_toast {

static constexpr uint32_t SHOW_MS = 8000;   // display time after the latest order
static constexpr int LINES = 3;             // latest + 2 previous orders
static constexpr size_t LEN = 64;

static lv_obj_t *card_ = nullptr;
static lv_obj_t *lines_[LINES] = {};
static lv_timer_t *timer_ = nullptr;
static char text_[LINES][LEN] = {};   // newest first

static inline void close() {
  if (timer_ != nullptr) {
    lv_timer_delete(timer_);
    timer_ = nullptr;
  }
  if (card_ != nullptr) {
    lv_obj_delete_async(card_);   // may be called from its own click event
    card_ = nullptr;
  }
  for (auto &t : text_) t[0] = '\0';
}

static inline bool shown() { return card_ != nullptr; }

// Builds the card once per appearance (fonts and accent color of the moment).
static inline void build_(const char *title, const lv_font_t *f_title, const lv_font_t *f_line,
                          const lv_font_t *f_old, const lv_font_t *f_icon, lv_color_t accent) {
  lv_obj_t *c = lv_obj_create(lv_layer_top());
  card_ = c;
  lv_obj_remove_style_all(c);
  lv_obj_set_size(c, 440, LV_SIZE_CONTENT);
  lv_obj_align(c, LV_ALIGN_TOP_MID, 0, 46);   // under the top bar
  lv_obj_set_style_radius(c, 18, 0);
  lv_obj_set_style_bg_color(c, lv_color_hex(0x14171C), 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(c, 2, 0);
  lv_obj_set_style_border_color(c, accent, 0);
  lv_obj_set_style_pad_all(c, 14, 0);
  lv_obj_set_style_pad_row(c, 4, 0);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scrollable(c, false);
  lv_obj_set_clickable(c, true);
  lv_obj_add_event_cb(c, [](lv_event_t *) { close(); }, LV_EVENT_CLICKED, nullptr);

  // Header: remote icon + title, in the accent color
  lv_obj_t *head = lv_obj_create(c);
  lv_obj_remove_style_all(head);
  lv_obj_set_size(head, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(head, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(head, 10, 0);
  lv_obj_set_clickable(head, false);   // a touch on it reaches the card
  lv_obj_t *ic = lv_label_create(head);
  label_set(ic, LV_SYMBOL_WIFI);
  lv_obj_set_style_text_font(ic, f_icon, 0);
  lv_obj_set_style_text_color(ic, accent, 0);
  lv_obj_t *t = lv_label_create(head);
  label_set(t, title);
  lv_obj_set_style_text_font(t, f_title, 0);
  lv_obj_set_style_text_color(t, accent, 0);
  lv_obj_set_style_text_letter_space(t, 1, 0);

  for (int i = 0; i < LINES; i++) {
    lv_obj_t *l = lv_label_create(c);
    lines_[i] = l;
    lv_obj_set_width(l, lv_pct(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_font(l, i == 0 ? f_line : f_old, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(i == 0 ? 0xFFFFFF : 0x8A909C), 0);
  }
}

// Shows one order (already translated). Older orders move down.
static inline void show(const char *order, const char *title, const lv_font_t *f_title,
                        const lv_font_t *f_line, const lv_font_t *f_old, const lv_font_t *f_icon,
                        lv_color_t accent) {
  if (card_ == nullptr) build_(title, f_title, f_line, f_old, f_icon, accent);
  for (int i = LINES - 1; i > 0; i--) memcpy(text_[i], text_[i - 1], LEN);
  utf8_copy(text_[0], LEN, order);   // may hold a reminder text sent through the API
  for (int i = 0; i < LINES; i++) {
    label_set(lines_[i], text_[i]);
    lv_obj_set_hidden(lines_[i], text_[i][0] == '\0');   // no-op when unchanged
  }
  if (timer_ == nullptr) {
    timer_ = lv_timer_create([](lv_timer_t *) {
      timer_ = nullptr;   // a one-shot timer deletes itself after this call
      close();
    }, SHOW_MS, nullptr);
    lv_timer_set_repeat_count(timer_, 1);
  } else {
    lv_timer_reset(timer_);
  }
}

}  // namespace order_toast
