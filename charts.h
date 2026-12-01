// History and charts for the Settings > Info page (four.yaml).
// 120 points, one every 5 s = 10 minutes. Drawn with "line" widgets.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "esp_attr.h"
#include "lvgl.h"

#define G_N 120

// In PSRAM (EXT_RAM_BSS_ATTR): frees SRAM, read a few times per second at most
EXT_RAM_BSS_ATTR static float g_temp[G_N], g_sp[G_N], g_demand[G_N];
EXT_RAM_BSS_ATTR static float g_relay[G_N];            // fraction of time the relay was ON during the point's 5 s (0..1)
static int g_n = 0, g_head = 0;
static int g_relay_on = 0, g_relay_total = 0;   // relay ON seconds / seconds counted since the last point

// Called every second with the heating relay state
static inline void charts_relay(bool on) {
  g_relay_total++;
  if (on) g_relay_on++;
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
static inline void g_plot(lv_obj_t *line, lv_point_precise_t *pts, const float *series, int w, int h,
                            float vmin, float vmax) {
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
  lv_line_set_points(line, pts, cnt);
}

// Dimmed orange background on the temperature chart over the periods when the
// relay was heating: one band per continuous run of "relay ON" points, taken
// from a pool of rectangles created once, behind the curves.
#define G_BANDS 60
static inline void g_bands(lv_obj_t *frame, int w, int h) {
  static lv_obj_t *bands[G_BANDS];
  static bool created = false;
  if (!created) {
    created = true;
    for (auto &b : bands) {
      b = lv_obj_create(frame);
      lv_obj_remove_style_all(b);
      lv_obj_set_style_bg_color(b, lv_color_hex(0xFF6A1A), LV_PART_MAIN);   // icon orange
      lv_obj_set_style_bg_opa(b, LV_OPA_30, LV_PART_MAIN);                  // dimmed
      lv_obj_set_clickable(b, false);
      lv_obj_set_hidden(b, true);
      lv_obj_move_background(b);
    }
  }
  const float step = (w - 1) / (float) (G_N - 1);
  int used = 0, k = 0;
  while (k < g_n && used < G_BANDS) {
    if (g_val(g_relay, k) <= 0.0f) { k++; continue; }
    int start = k;
    while (k < g_n && g_val(g_relay, k) > 0.0f) k++;
    // a point covers the 5 s before it: from x(point) - step to x(point)
    int x0 = (int) std::fmax(0.0f, (G_N - g_n + start) * step - step);
    int x1 = (int) std::ceil((G_N - g_n + k - 1) * step);
    lv_obj_set_pos(bands[used], x0, 0);
    lv_obj_set_size(bands[used], std::max(1, x1 - x0 + 1), h);
    lv_obj_set_hidden(bands[used], false);
    used++;
  }
  for (int i = used; i < G_BANDS; i++)
    if (!lv_obj_is_hidden(bands[i])) lv_obj_set_hidden(bands[i], true);
}

// Updates the curves and their displayed axis bounds
static inline void charts_update(lv_obj_t *l_temp, lv_obj_t *l_sp, lv_obj_t *l_demand, lv_obj_t *lbl_tmax,
                               lv_obj_t *lbl_tmin, lv_obj_t *lbl_pmax, float p_total, int w, int h_t, int h_d) {
  EXT_RAM_BSS_ATTR static lv_point_precise_t p_temp[G_N], p_sp[G_N], p_demand[G_N];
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
  g_bands(lv_obj_get_parent(l_temp), w, h_t);
  g_plot(l_sp, p_sp, g_sp, w, h_t, vmin, vmax);
  g_plot(l_temp, p_temp, g_temp, w, h_t, vmin, vmax);
  // Power scale: total installed power (or the highest measured value)
  float pmax = std::fmax(p_total, 100.0f);
  for (int k = 0; k < g_n; k++) pmax = std::fmax(pmax, g_val(g_demand, k));
  g_plot(l_demand, p_demand, g_demand, w, h_d, 0.0f, pmax);
  char b[12];
  snprintf(b, sizeof(b), "%.0f°", vmax);
  lv_label_set_text(lbl_tmax, b);
  snprintf(b, sizeof(b), "%.0f°", vmin);
  lv_label_set_text(lbl_tmin, b);
  snprintf(b, sizeof(b), "%.0f W", pmax);
  lv_label_set_text(lbl_pmax, b);
}
