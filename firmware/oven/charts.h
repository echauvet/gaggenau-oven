// History and charts for the Settings > Info page (four.yaml).
// 120 points, one every 5 s = 10 minutes.
// Drawn into a canvas (an image) per chart, only when the data changes:
// with "line" widgets, LVGL rebuilt ~250 line segments at EVERY frame while
// the Info page scrolled (measured 2026-12-02: 50-68 % CPU while scrolling).
// The hidden "line" widgets of four.yaml are kept as style holders (color,
// width, rounded ends) only.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "esp_attr.h"
#include "lvgl.h"
#include "anim_step.h"   // label_set()
#include "chart_raster.h"
#include "esp_timer.h"
#include "instrumentation.h"

#define G_N 120

// In PSRAM (EXT_RAM_BSS_ATTR): frees SRAM, read a few times per second at most
EXT_RAM_BSS_ATTR static float g_temp[G_N], g_sp[G_N], g_demand[G_N];
EXT_RAM_BSS_ATTR static float g_relay[G_N];            // fraction of time the relay was ON during the point's 5 s (0..1)
static int g_n = 0, g_head = 0;
static int g_relay_on = 0, g_relay_total = 0;   // relay ON seconds / seconds counted since the last point

// Power switched to the heating elements, one value per second (W), 10 min.
// The relays are ON/OFF: drawn as a square wave (steps), not as a curve.
#define G_SEC 600
EXT_RAM_BSS_ATTR static uint16_t g_pw[G_SEC];   // in PSRAM
static int g_pw_n = 0, g_pw_head = 0;

// Called every second with the heating relay state
static inline void charts_relay(bool on) {
  g_relay_total++;
  if (on) g_relay_on++;
}

// Called every second with the power switched on by the relays (W)
static inline void charts_power(float w) {
  g_pw[g_pw_head] = (uint16_t) std::fmax(0.0f, std::fmin(65535.0f, w));
  g_pw_head = (g_pw_head + 1) % G_SEC;
  if (g_pw_n < G_SEC) g_pw_n++;
}

// Square wave of the switched power: one vertical step at each change
static inline int g_plot_steps(lv_point_precise_t *pts, int w, int h, float vmax) {
  auto px = [&](int k) { return (lv_value_precise_t) ((G_SEC - g_pw_n + k) * (w - 1) / (float) (G_SEC - 1)); };
  auto py = [&](uint16_t v) {
    float y = h - 1 - v * (h - 1) / vmax;
    return (lv_value_precise_t) std::fmax(0.0f, std::fmin((float) (h - 1), y));
  };
  int cnt = 0;
  if (g_pw_n >= 2) {
    uint16_t prev = g_pw[(g_pw_head - g_pw_n + G_SEC) % G_SEC];
    pts[cnt++] = {px(0), py(prev)};
    for (int k = 1; k < g_pw_n; k++) {
      uint16_t v = g_pw[(g_pw_head - g_pw_n + k + G_SEC) % G_SEC];
      if (v != prev) {
        pts[cnt++] = {px(k), py(prev)};   // horizontal up to the change...
        pts[cnt++] = {px(k), py(v)};      // ...then vertical
        prev = v;
      }
    }
    pts[cnt++] = {px(g_pw_n - 1), py(prev)};
  } else {
    pts[0] = {0, (lv_value_precise_t) (h - 1)};
    pts[1] = {0, (lv_value_precise_t) (h - 1)};
    cnt = 2;
  }
  return cnt;
}

// t: temperature, c: setpoint (NAN if the oven is off), d: requested power (W)
static inline void charts_add(float t, float c, float d) {
  g_temp[g_head] = t;
  g_sp[g_head] = c;
  g_demand[g_head] = d;
  g_relay[g_head] = g_relay_total > 0 ? (float) g_relay_on / g_relay_total : 0.0f;
  g_relay_on = g_relay_total = 0;
  g_head = (g_head + 1) % G_N;
  if (g_n < G_N) g_n++;
}

// Value k (0 = oldest) of a circular series
static inline float g_val(const float *series, int k) { return series[(g_head - g_n + k + G_N) % G_N]; }

// Plots a series in a w x h frame (most recent on the right).
// NAN values break the curve: only the last continuous segment is drawn.
static inline int g_plot(lv_point_precise_t *pts, const float *series, int w, int h, float vmin,
                         float vmax) {
  int start = 0;
  for (int k = 0; k < g_n; k++)
    if (std::isnan(g_val(series, k))) start = k + 1;
  int cnt = 0;
  for (int k = start; k < g_n; k++) {
    float v = g_val(series, k);
    float y = h - 1 - (v - vmin) * (h - 1) / (vmax - vmin);
    pts[cnt].x = (lv_value_precise_t) ((G_N - g_n + k) * (w - 1) / (float) (G_N - 1));
    pts[cnt].y = (lv_value_precise_t) std::fmax(0.0f, std::fmin((float) (h - 1), y));
    cnt++;
  }
  if (cnt < 2) {  // nothing to draw: empty curve
    pts[0].x = 0; pts[0].y = h - 1;
    pts[1].x = 0; pts[1].y = h - 1;
    cnt = 2;
  }
  return cnt;
}

// Set when the line colors change (theme): the canvases hold the old colors
// until they are drawn again, so the next charts_update() redraws both.
static bool g_restyled = false;
static inline void charts_restyle() { g_restyled = true; }

// Drops the points that lie on the segment joining their neighbors (within a
// third of a pixel): same picture, far fewer line segments (a steady setpoint
// is one segment instead of 119).
static inline int g_simplify(lv_point_precise_t *pts, int cnt) {
  if (cnt <= 2) return cnt;
  int out = 1;   // pts[0] kept; pts[out - 1] = last point kept
  for (int i = 1; i + 1 < cnt; i++) {
    const lv_point_precise_t &a = pts[out - 1], &b = pts[i], &c = pts[i + 1];
    const float dx = (float) (c.x - a.x);
    const float y_on = dx != 0.0f ? a.y + (c.y - a.y) * (float) (b.x - a.x) / dx : (float) b.y;
    const bool between = dx != 0.0f || (b.y - a.y) * (c.y - b.y) >= 0;   // vertical: no turn back
    if (between && std::fabs((float) b.y - y_on) < 0.34f) continue;   // on the line: dropped
    pts[out++] = b;
  }
  pts[out++] = pts[cnt - 1];
  return out;
}

// Canvas emptied (color of its frame in four.yaml), ready to be drawn into (chart_raster.h)
static inline ChartRaster g_open(lv_obj_t *cv) {
  lv_canvas_fill_bg(cv, lv_color_hex(0x0F1115), LV_OPA_COVER);   // also marks it to be redrawn
  lv_draw_buf_t *b = lv_canvas_get_draw_buf(cv);
  return {b->data, (int) b->header.w, (int) b->header.h, (int) b->header.stride};
}

// Curve with the color and the width of a (hidden) line widget
static inline void g_draw_poly(ChartRaster &c, lv_obj_t *style, const lv_point_precise_t *pts, int cnt) {
  const uint32_t rgb = lv_color_to_u32(lv_obj_get_style_line_color(style, LV_PART_MAIN));
  const float width = (float) lv_obj_get_style_line_width(style, LV_PART_MAIN);
  for (int i = 0; i + 1 < cnt; i++)
    c.segment((float) pts[i].x, (float) pts[i].y, (float) pts[i + 1].x, (float) pts[i + 1].y, width, rgb);
}

// Square wave: horizontal and vertical segments only, sharp edges
static inline void g_draw_steps(ChartRaster &c, lv_obj_t *style, const lv_point_precise_t *pts, int cnt) {
  const uint32_t rgb = lv_color_to_u32(lv_obj_get_style_line_color(style, LV_PART_MAIN));
  const int before = (int) lv_obj_get_style_line_width(style, LV_PART_MAIN) - 1;
  for (int i = 0; i + 1 < cnt; i++) {
    const int x1 = (int) pts[i].x, y1 = (int) pts[i].y, x2 = (int) pts[i + 1].x, y2 = (int) pts[i + 1].y;
    c.rect(std::min(x1, x2) - before, std::min(y1, y2) - before, std::max(x1, x2), std::max(y1, y2), rgb, 255);
  }
}

// Dimmed orange background on the temperature chart over the periods when the
// relay was heating: one rectangle per continuous run of "relay ON" points.
static inline void g_bands(ChartRaster &c) {
  const float step = (c.w - 1) / (float) (G_N - 1);
  int k = 0;
  while (k < g_n) {
    if (g_val(g_relay, k) <= 0.0f) { k++; continue; }
    int start = k;
    while (k < g_n && g_val(g_relay, k) > 0.0f) k++;
    // a point covers the 5 s before it: from x(point) - step to x(point)
    c.rect((int) std::fmax(0.0f, (G_N - g_n + start) * step - step), 0,
           (int) std::ceil((G_N - g_n + k - 1) * step), c.h - 1, 0xFF6A1A, LV_OPA_30);   // icon orange, dimmed
  }
}

// Updates the charts (canvases cv_t / cv_d) and their displayed axis bounds.
// The canvases are only redrawn when something changed (new point, scale).
// Redraw times (instrumentation: diag_stats "charts"), max since the last read
static uint32_t g_us_t_ = 0, g_us_d_ = 0, g_n_t_ = 0, g_n_d_ = 0;
static inline void charts_timing(char *b, size_t n) {
  snprintf(b, n, "temp %u x %.1f ms, power %u x %.1f ms", (unsigned) g_n_t_, g_us_t_ / 1000.0f, (unsigned) g_n_d_,
           g_us_d_ / 1000.0f);
  g_us_t_ = g_us_d_ = g_n_t_ = g_n_d_ = 0;
}

static inline void charts_update(lv_obj_t *cv_t, lv_obj_t *cv_d, lv_obj_t *l_temp, lv_obj_t *l_sp,
                                 lv_obj_t *l_demand, lv_obj_t *l_power, lv_obj_t *lbl_tmax, lv_obj_t *lbl_tmin,
                                 lv_obj_t *lbl_pmax, float p_total, int w, int h_t, int h_d) {
  EXT_RAM_BSS_ATTR static lv_point_precise_t p_temp[G_N], p_sp[G_N], p_demand[G_N];
  EXT_RAM_BSS_ATTR static lv_point_precise_t p_pw[2 * G_SEC + 2];   // in PSRAM
  if (g_n == 0) return;
  // Temperature scale: data min/max (including setpoint), rounded to 10 °C
  float mn = 1e9f, mx = -1e9f;
  for (int k = 0; k < g_n; k++) {
    float a = g_val(g_temp, k), b = g_val(g_sp, k);
    if (!std::isnan(a)) { mn = std::fmin(mn, a); mx = std::fmax(mx, a); }
    if (!std::isnan(b)) { mn = std::fmin(mn, b); mx = std::fmax(mx, b); }
  }
  float vmin = std::floor((mn - 5.0f) / 10.0f) * 10.0f;
  float vmax = std::ceil((mx + 5.0f) / 10.0f) * 10.0f;
  if (vmax - vmin < 20.0f) vmax = vmin + 20.0f;
  // Power scale: total installed power (or the highest measured value)
  float pmax = std::fmax(p_total, 100.0f);
  for (int k = 0; k < g_n; k++) pmax = std::fmax(pmax, g_val(g_demand, k));
  for (int k = 0; k < g_pw_n; k++) pmax = std::fmax(pmax, (float) g_pw[k]);

  // Temperature chart: new 5 s point or new scale
  static int t_head = -1, t_n = -1;
  static float t_min = 0, t_max = 0;
  if (g_restyled || g_head != t_head || g_n != t_n || vmin != t_min || vmax != t_max) {
    t_head = g_head; t_n = g_n; t_min = vmin; t_max = vmax;
    const int64_t t0 = FW_INSTRUMENTED ? esp_timer_get_time() : 0;
    int n_sp = g_simplify(p_sp, g_plot(p_sp, g_sp, w, h_t, vmin, vmax));
    int n_t = g_simplify(p_temp, g_plot(p_temp, g_temp, w, h_t, vmin, vmax));
    ChartRaster c = g_open(cv_t);
    g_bands(c);
    g_draw_poly(c, l_sp, p_sp, n_sp);
    g_draw_poly(c, l_temp, p_temp, n_t);
    if (FW_INSTRUMENTED) {
      g_us_t_ = std::max(g_us_t_, (uint32_t) (esp_timer_get_time() - t0));
      g_n_t_++;
    }
  }
  // Power chart: new 1 s value or new scale
  static int d_head = -1, d_pw = -1, d_n = -1;
  static float d_max = 0;
  if (g_restyled || g_head != d_head || g_pw_head != d_pw || g_pw_n != d_n || pmax != d_max) {
    d_head = g_head; d_pw = g_pw_head; d_n = g_pw_n; d_max = pmax;
    const int64_t t0 = FW_INSTRUMENTED ? esp_timer_get_time() : 0;
    int n_d = g_simplify(p_demand, g_plot(p_demand, g_demand, w, h_d, 0.0f, pmax));
    int n_p = g_plot_steps(p_pw, w, h_d, pmax);
    ChartRaster c = g_open(cv_d);
    g_draw_poly(c, l_demand, p_demand, n_d);   // PID demand (gray, behind)
    g_draw_steps(c, l_power, p_pw, n_p);       // relays: square wave
    if (FW_INSTRUMENTED) {
      g_us_d_ = std::max(g_us_d_, (uint32_t) (esp_timer_get_time() - t0));
      g_n_d_++;
    }
  }
  g_restyled = false;
  char b[12];
  snprintf(b, sizeof(b), "%.0f°", vmax);
  label_set(lbl_tmax, b);
  snprintf(b, sizeof(b), "%.0f°", vmin);
  label_set(lbl_tmin, b);
  snprintf(b, sizeof(b), "%.0f W", pmax);
  label_set(lbl_pmax, b);
}
