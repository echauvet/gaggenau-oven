// Cheap but smooth blinking. A continuous LVGL fade restyles (redraws) its
// object at every frame; with object opacity (one layer per frame) the paused
// timer and the blinking setpoint took ~35 % of core 1 (2026-12-02).
// Now: text / image opacity (no layer) and opa_step(): at most 25 updates/s
// per object (40 ms grid shared by all), opacity steps of 8 (smooth; 5 coarse
// levels were visibly stepped).
#pragma once
#include <cstdint>
#include <cstring>
#include "esphome/core/hal.h"
#include "lvgl.h"

static constexpr uint32_t OPA_STEP_MS = 40;   // max 25 updates/s per object

// Sets a label's text only when it changes. lv_label_set_text() always
// re-measures the text, invalidates the label and marks the layout dirty,
// even with the same text: on pages refreshed every second (Info, probe,
// main screen) that was a full relayout of the page each time, for nothing.
static inline void label_set(lv_obj_t *label, const char *text) {
  const char *cur = lv_label_get_text(label);
  if (cur != nullptr && strcmp(cur, text) == 0) return;
  lv_label_set_text(label, text);
}

// Copies a UTF-8 text into out[n], cut on a character boundary when too long
// (a cut inside a multi-byte character would draw a broken glyph).
static inline void utf8_copy(char *out, size_t n, const char *src) {
  if (n == 0) return;
  size_t len = strlen(src);
  if (len >= n) {
    len = n - 1;
    while (len > 0 && (src[len] & 0xC0) == 0x80) len--;   // back to a character start
  }
  memcpy(out, src, len);
  out[len] = '\0';
}

// LVGL frame period (refresh + animation timers), set at boot (four.yaml,
// on_boot 370): 33 ms = 30 frames/s instead of ESPHome's 16 ms (60/s).
// All animations then fall into the same frames (one refresh for all);
// measured page transitions and scrolling already ran at ~20-25 frames/s.
// Set in four.yaml, BUILD SETTINGS at the top (lvgl_frame_ms; 16 = 60/s).
#ifndef LVGL_FRAME_MS
#define LVGL_FRAME_MS 33
#endif

// Text blinking by COLOR (text_blink): the text's own color is mixed with
// the screen background instead of making the text transparent. The glyphs
// stay opaque, so what is behind them (the Christmas snow) stays hidden:
// with text_opa, the snow showed through the dimmed text, as if on top.
// The text's color is taken at the first call and again whenever someone
// else changed it (theme, state color) while blinking.
struct TextBlink { void *o; lv_color_t base, last; lv_opa_t q; };
static TextBlink text_blink_[4] = {};   // o == nullptr: free slot

static inline TextBlink *text_blink_slot_(void *o) {
  for (auto &t : text_blink_)
    if (t.o == o) return &t;
  for (auto &t : text_blink_)
    if (t.o == nullptr) {
      t.o = o;
      t.base = t.last = lv_obj_get_style_text_color((lv_obj_t *) o, LV_PART_MAIN);
      t.q = LV_OPA_COVER;
      return &t;
    }
  return nullptr;
}

static inline lv_opa_t opa_step(void *obj, int32_t v, lv_opa_t cur);

// Animation callback body: v = opacity-like value from the animation
static inline void text_blink(void *o, int32_t v) {
  TextBlink *t = text_blink_slot_(o);
  if (t == nullptr) return;
  lv_obj_t *obj = (lv_obj_t *) o;
  lv_color_t cur = lv_obj_get_style_text_color(obj, LV_PART_MAIN);
  if (!lv_color_eq(cur, t->last)) t->base = cur;   // recolored meanwhile
  lv_opa_t q = opa_step(o, v, t->q);
  if (q == t->q && lv_color_eq(cur, t->last)) return;
  t->q = q;
  lv_color_t bg = lv_obj_get_style_bg_color(lv_obj_get_screen(obj), LV_PART_MAIN);
  t->last = lv_color_mix(t->base, bg, q);
  lv_obj_set_style_text_color(obj, t->last, LV_PART_MAIN);
}

// Blinking over: the text's own color back
static inline void text_blink_stop(lv_obj_t *o) {
  for (auto &t : text_blink_)
    if (t.o == o) {
      if (lv_color_eq(lv_obj_get_style_text_color(o, LV_PART_MAIN), t.last))
        lv_obj_set_style_text_color(o, t.base, LV_PART_MAIN);
      t.o = nullptr;
    }
}

// New opacity for an animated object: `v` from the animation, `cur` the
// current one. Returns `cur` (nothing to redraw) when the last update of
// this object is less than OPA_STEP_MS old, except at the ends of the fade.
// All objects share the same 40 ms time grid: those blinking together (the
// setpoint and the paused timer) change in the SAME LVGL frame, so one
// refresh (fixed cost ~0.4 ms in the loop task) redraws both.
static inline lv_opa_t opa_step(void *obj, int32_t v, lv_opa_t cur) {
  // Last update slot of each animated object (8 at most: the oldest is reused)
  static struct { void *o; uint32_t tick; } last[8] = {};
  int32_t q = (v + 4) / 8 * 8;   // opacity rounded to a multiple of 8
  if (v >= 252) q = 255;
  q = q > 255 ? 255 : (q < 0 ? 0 : q);
  if (q == cur) return cur;
  uint32_t tick = esphome::millis() / OPA_STEP_MS;   // shared time slot
  int slot = -1, free_slot = 0;
  for (int i = 0; i < 8; i++) {
    if (last[i].o == obj) { slot = i; break; }
    if (last[i].tick < last[free_slot].tick) free_slot = i;   // oldest
  }
  // Near either end of the fade (52 = just above LV_OPA_20, the lowest end
  // used in four.yaml): never skipped, so the fade really reaches its ends
  bool end = (v >= 252 || v <= 52);
  if (slot >= 0 && !end && last[slot].tick == tick) return cur;   // already updated in this slot
  if (slot < 0) { slot = free_slot; last[slot].o = obj; }
  last[slot].tick = tick;
  return (lv_opa_t) q;
}
