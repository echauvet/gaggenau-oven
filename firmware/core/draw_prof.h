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
#include <cstring>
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

// Blending split by case: the SIMD routines (components/lvgl_simd_esp32s3)
// only take FILL and IMG565; every other case is LVGL's C code. Pixels are the
// blend area (before clipping): ns per pixel compares the cases.
enum Blend { B_FILL, B_FILL_OPA, B_FILL_MASK, B_IMG565, B_IMG565_MIX, B_IMG_ALPHA, B_OTHER, N_BLEND };
static const char *const BLEND_NAMES[N_BLEND] = {"fill", "fill_opa", "fill_mask", "img565", "img565_mix",
                                                 "img_alpha", "other"};
static std::atomic<uint32_t> b_us_[N_BLEND];
static std::atomic<uint32_t> b_n_[N_BLEND];
static std::atomic<uint32_t> b_px_[N_BLEND];
static int64_t b_win_ = 0;
// Off by default (diag_ui blendprof 1): timing every blend call costs ~1 us,
// which the boot splash (many small blends) feels
static bool blend_detail_ = false;

static inline Blend blend_kind(const lv_draw_sw_blend_dsc_t *d) {
  if (d->blend_mode != LV_BLEND_MODE_NORMAL || d->mask_res == LV_DRAW_SW_MASK_RES_TRANSP) return B_OTHER;
  const bool masked = d->mask_buf != nullptr && d->mask_res != LV_DRAW_SW_MASK_RES_FULL_COVER;
  const bool full = d->opa >= LV_OPA_MAX;
  if (d->src_buf == nullptr) return masked ? B_FILL_MASK : full ? B_FILL : B_FILL_OPA;
  if (d->src_color_format == LV_COLOR_FORMAT_RGB565) return !masked && full ? B_IMG565 : B_IMG565_MIX;
  return B_IMG_ALPHA;
}

// Blend cases of the window since the previous call: % of one core, calls/s,
// ns per pixel
static inline void blend_summary(char *b, size_t n) {
  int64_t now = esp_timer_get_time();
  float dt = b_win_ ? (float) (now - b_win_) : 0.0f;
  b_win_ = now;
  size_t len = 0;
  b[0] = 0;
  for (int k = 0; k < N_BLEND; k++) {
    uint32_t us = b_us_[k].exchange(0), cnt = b_n_[k].exchange(0), px = b_px_[k].exchange(0);
    if (dt <= 0 || us * 1000.0f / dt < 1.0f || len + 40 >= n) continue;   // < 0.1 %
    len += snprintf(b + len, n - len, "%s%s %.1f%%@%.0f %.0fns/px", len ? " | " : "", BLEND_NAMES[k],
                    100.0f * us / dt, cnt * 1e6f / dt, px ? us * 1000.0f / px : 0.0f);
  }
}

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
#undef DRAW_PROF_WRAP

// blending: total (BLEND) and by case (blend_summary)
void __real_lv_draw_sw_blend(lv_draw_task_t *t, const lv_draw_sw_blend_dsc_t *d);
void __wrap_lv_draw_sw_blend(lv_draw_task_t *t, const lv_draw_sw_blend_dsc_t *d) {
  if (!draw_prof::blend_detail_) {
    draw_prof::Scope s(draw_prof::BLEND);
    __real_lv_draw_sw_blend(t, d);
    return;
  }
  const draw_prof::Blend k = draw_prof::blend_kind(d);
  const int64_t t0 = esp_timer_get_time();
  {
    draw_prof::Scope s(draw_prof::BLEND);
    __real_lv_draw_sw_blend(t, d);
  }
  draw_prof::b_us_[k].fetch_add((uint32_t) (esp_timer_get_time() - t0), std::memory_order_relaxed);
  draw_prof::b_n_[k].fetch_add(1, std::memory_order_relaxed);
  draw_prof::b_px_[k].fetch_add((uint32_t) lv_area_get_size(d->blend_area), std::memory_order_relaxed);
}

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

// ---- Loop blocking (> 50 ms) by component ------------------------------------
// ESPHome's "X took a long time" warning raises its threshold after each one,
// so later, shorter blocks go unseen. Every block over the base threshold
// goes through LoopBlockingGuard::warn_blocking (wrapped, instrumentation.yaml):
// the last 8 intervals and 8 others are kept with the component, its address and, for a polling
// component (interval), its period. The address names the interval: nm of
// four-g.elf, interval__interval_intervaltrigger_id_N__pstorage.
// diag_stats "blocks": "uptime s: name ms (period, @address) | ..."
namespace block_log {
struct Ev {
  uint32_t at_ms, ms, period;
  const void *comp;
  const char *name;
};
// Two rings: intervals (rare, the ones looked for) and everything else (API
// calls and LVGL frames, many while tests run)
struct Ring {
  static constexpr int N = 8;
  Ev ev[N];
  uint32_t n = 0;   // events ever recorded (index = n % N)
  void add(const Ev &e) { ev[n++ % N] = e; }
  size_t print(char *b, size_t len, size_t n_max) const {
    for (uint32_t i = n > N ? n - N : 0; i < n && len + 64 < n_max; i++) {
      const Ev &e = ev[i % N];
      len += snprintf(b + len, n_max - len, "%s%u: %s %u ms", len ? " | " : "", (unsigned) (e.at_ms / 1000), e.name,
                      (unsigned) e.ms);
      if (e.period) len += snprintf(b + len, n_max - len, " (%u ms, @%p)", (unsigned) e.period, e.comp);
    }
    return len;
  }
};
static Ring intervals_, others_;
static inline void summary(char *b, size_t n) {
  b[0] = 0;
  others_.print(b, intervals_.print(b, 0, n), n);
}
}  // namespace block_log

extern "C" void __real__ZN7esphome17LoopBlockingGuard13warn_blockingEm(uint32_t blocking_time);
extern "C" void __wrap__ZN7esphome17LoopBlockingGuard13warn_blockingEm(uint32_t blocking_time) {
  esphome::Component *c = esphome::App.get_current_component();
  const esphome::LogString *src = esphome::App.get_current_source();
  block_log::Ev e;
  e.at_ms = esphome::millis();
  e.ms = blocking_time;
  e.comp = c;
  e.name = c != nullptr ? LOG_STR_ARG(c->get_component_log_str()) : src != nullptr ? LOG_STR_ARG(src) : "task";
  // no RTTI: an "interval" component is an IntervalTrigger, a PollingComponent
  e.period = c != nullptr && strcmp(e.name, "interval") == 0
                 ? static_cast<esphome::PollingComponent *>(c)->get_update_interval()
                 : 0;
  (e.period ? block_log::intervals_ : block_log::others_).add(e);
  __real__ZN7esphome17LoopBlockingGuard13warn_blockingEm(blocking_time);
}
#endif
