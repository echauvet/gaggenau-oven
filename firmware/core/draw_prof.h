// Drawing time by kind of work, in LVGL's "swdraw" tasks (diagnostic
// instrumentation only).
//
// The LVGL profile (lv_prof_hooks.h) only times the loop task; the pixels
// themselves are computed by the two draw tasks (esphome_ext/lvgl_dual_core).
// instrumentation.yaml wraps LVGL's software drawing functions at link time
// (-Wl,--wrap=lv_draw_sw_fill ...): each __wrap_ below times the real
// function and adds it to its kind. Nested kinds (blending inside text,
// glyph lookups, line breaks) are counted on their own as well.
//
// diag_stats "draw": "label 31.2%@1450 | blend 20.1%@9800 | ..." = % of ONE
// core over the window since the previous call, calls per second.
#pragma once
#include "instrumentation.h"

#if FW_INSTRUMENTED
#include <atomic>
#include <cstdio>
#include "esp_timer.h"
#include "lvgl.h"
#include "lvgl_private.h"   // draw task / blend / text attribute types

namespace draw_prof {
enum Kind { FILL, BORDER, SHADOW, LABEL, IMAGE, LAYER, ARC, MASK, BLEND, GLYPH, LINEBRK, N_KIND };
static const char *const NAMES[N_KIND] = {"fill", "border", "shadow", "label", "image", "layer",
                                          "arc", "mask", "blend", "glyph", "linebreak"};
static std::atomic<uint32_t> us_[N_KIND];
static std::atomic<uint32_t> n_[N_KIND];
static int64_t t_win_ = 0;

struct Scope {
  Kind k;
  int64_t t0;
  explicit Scope(Kind kind) : k(kind), t0(esp_timer_get_time()) {}
  ~Scope() {
    us_[k].fetch_add((uint32_t) (esp_timer_get_time() - t0), std::memory_order_relaxed);
    n_[k].fetch_add(1, std::memory_order_relaxed);
  }
};

// Summary of the window since the previous call, then a new window
static inline void summary(char *b, size_t n) {
  int64_t now = esp_timer_get_time();
  float dt = t_win_ ? (float) (now - t_win_) : 0.0f;
  t_win_ = now;
  size_t len = 0;
  b[0] = 0;
  for (int k = 0; k < N_KIND; k++) {
    uint32_t us = us_[k].exchange(0), cnt = n_[k].exchange(0);
    if (dt <= 0 || us * 1000.0f / dt < 1.0f || len + 32 >= n) continue;   // < 0.1 %
    len += snprintf(b + len, n - len, "%s%s %.1f%%@%.0f", len ? " | " : "", NAMES[k], 100.0f * us / dt,
                    cnt * 1e6f / dt);
  }
}
}  // namespace draw_prof

// ---- link-time wrappers (instrumentation.yaml: -Wl,--wrap=...) -------------
extern "C" {
#define DRAW_PROF_WRAP(fn, kind, params, args) \
  void __real_##fn params;                     \
  void __wrap_##fn params {                    \
    draw_prof::Scope s(draw_prof::kind);       \
    __real_##fn args;                          \
  }
DRAW_PROF_WRAP(lv_draw_sw_fill, FILL, (lv_draw_task_t * t, lv_draw_fill_dsc_t * d, const lv_area_t *a), (t, d, a))
DRAW_PROF_WRAP(lv_draw_sw_border, BORDER, (lv_draw_task_t * t, const lv_draw_border_dsc_t *d, const lv_area_t *a),
               (t, d, a))
DRAW_PROF_WRAP(lv_draw_sw_box_shadow, SHADOW,
               (lv_draw_task_t * t, const lv_draw_box_shadow_dsc_t *d, const lv_area_t *a), (t, d, a))
DRAW_PROF_WRAP(lv_draw_sw_label, LABEL, (lv_draw_task_t * t, const lv_draw_label_dsc_t *d, const lv_area_t *a),
               (t, d, a))
DRAW_PROF_WRAP(lv_draw_sw_image, IMAGE, (lv_draw_task_t * t, const lv_draw_image_dsc_t *d, const lv_area_t *a),
               (t, d, a))
DRAW_PROF_WRAP(lv_draw_sw_layer, LAYER, (lv_draw_task_t * t, const lv_draw_image_dsc_t *d, const lv_area_t *a),
               (t, d, a))
DRAW_PROF_WRAP(lv_draw_sw_arc, ARC, (lv_draw_task_t * t, const lv_draw_arc_dsc_t *d, const lv_area_t *a), (t, d, a))
DRAW_PROF_WRAP(lv_draw_sw_mask_rect, MASK, (lv_draw_task_t * t, const lv_draw_mask_rect_dsc_t *d), (t, d))
DRAW_PROF_WRAP(lv_draw_sw_blend, BLEND, (lv_draw_task_t * t, const lv_draw_sw_blend_dsc_t *d), (t, d))
#undef DRAW_PROF_WRAP

// glyph lookups while drawing text (lv_draw_label.c)
bool __real_lv_font_get_glyph_dsc_internal(const lv_font_t *f, lv_font_glyph_dsc_t *g, uint32_t l, uint32_t n);
bool __wrap_lv_font_get_glyph_dsc_internal(const lv_font_t *f, lv_font_glyph_dsc_t *g, uint32_t l, uint32_t n) {
  draw_prof::Scope s(draw_prof::GLYPH);
  return __real_lv_font_get_glyph_dsc_internal(f, g, l, n);
}
// line breaks: every line of a text, also the ones above the visible part
uint32_t __real_lv_text_get_next_line(const char *txt, uint32_t len, const lv_font_t *font, int32_t *used_width,
                                      lv_text_attributes_t *attributes);
uint32_t __wrap_lv_text_get_next_line(const char *txt, uint32_t len, const lv_font_t *font, int32_t *used_width,
                                      lv_text_attributes_t *attributes) {
  draw_prof::Scope s(draw_prof::LINEBRK);
  return __real_lv_text_get_next_line(txt, len, font, used_width, attributes);
}
}
#endif
