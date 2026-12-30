// Christmas edition: realistic snow in the background (four.yaml).
//  - main screen: while cooling down
//  - sleep screen: behind the clock
// Three depth layers (blurry, slow flakes at the back, sharp, fast crystals
// in front that rotate), per-flake sway and shared gusty wind.
// Animation stopped when no field is visible.
// Cost (measured 2026-12-02 on the main screen, cooling): with LVGL image
// rotation and a move of every flake at every frame, the screen fell to 8
// frames/s (loop task 80 %). Now: crystals turn by swapping 12 pre-rotated
// images (gen_icons.py) and a flake is only moved when its pixel position
// changes (the slow far flakes move every 2nd or 3rd frame).
#pragma once
#include <cmath>
#include "esp_attr.h"
#include "esp_random.h"
#include "lvgl.h"

namespace snow {

static bool forced = false;   // tests (diag_ui "cooling"): screen as while the oven cools down

// 15 flakes (was 30, halved on 2026-12-02 with the gauge exclusion below:
// at 30 the main screen ran at 8 frames/s while snowing)
static const int N = 15;          // snowflakes per screen
// Main screen: 10 of them (icons, gauge and texts are redrawn there too)
static bool used_(int n, int i) { return n != 0 || i % 3 != 2; }
static const int N_FIELDS = 2;    // 0 = main screen, 1 = sleep screen

// Depth layers: count, fall speed, opacity, wind sensitivity
struct Layer { int count; float v_min, v_max; int opa_min, opa_max; float wind; };
static const Layer LAYERS[3] = {
    {7, 0.35f, 0.65f, 110, 160, 0.4f},   // far:    soft 5 px flakes
    {5, 0.75f, 1.20f, 170, 220, 0.7f},   // middle: soft 8 px flakes
    {3, 1.30f, 2.00f, 225, 255, 1.0f},   // near:   12/17 px crystals, rotating
};

struct Field {
  lv_obj_t *page = nullptr;
  lv_obj_t *f[N];
  int layer[N];
  float x[N], y[N], v[N], phase[N], amp[N], rot[N], vrot[N];
  int16_t px[N], py[N];   // position currently given to LVGL
  int8_t rf[N];           // rotation frame currently shown (crystals)
  bool vis[N];            // drawn (false: behind the excluded disc, hidden)
  bool active = false;
  // Excluded disc (main screen: the gauge, the costliest widget to redraw):
  // a flake passing behind it is hidden, so it makes nothing redraw there
  int ex_x = 0, ex_y = 0, ex_r = 0;
};
EXT_RAM_BSS_ATTR static Field fields[N_FIELDS];   // in PSRAM
static const int ROT_FRAMES = 12;   // crystal rotation: 12 images over 60 deg (6-fold symmetry)
static const int SIN_TABLE_SIZE = 256;
static const float TAU = 6.28318530718f;
static const lv_image_dsc_t *img_soft5 = nullptr, *img_soft8 = nullptr;
static const lv_image_dsc_t *img_cr12[ROT_FRAMES] = {}, *img_cr17[ROT_FRAMES] = {};
static float sin_table[SIN_TABLE_SIZE];
static bool sin_table_ready = false;
static lv_timer_t *timer = nullptr;
static float wind_phase_a = 0.0f, wind_phase_b = 1.7f;

static float rnd(float a, float b) { return a + (b - a) * (esp_random() % 10000) / 10000.0f; }

// Interpolation replaces per-flake sine calls in the animation loop.
static void init_sin_table() {
  if (sin_table_ready) return;
  for (int i = 0; i < SIN_TABLE_SIZE; i++) sin_table[i] = std::sin(TAU * i / SIN_TABLE_SIZE);
  sin_table_ready = true;
}

static float fast_sin(float phase) {
  // phase already in [0, TAU) (advance_phase); the index mask wraps anyway
  float pos = phase * (SIN_TABLE_SIZE / TAU);
  int index = (int) pos;
  float fraction = pos - index;
  int current = index & (SIN_TABLE_SIZE - 1);
  int next = (current + 1) & (SIN_TABLE_SIZE - 1);
  return sin_table[current] + (sin_table[next] - sin_table[current]) * fraction;
}

static float advance_phase(float phase, float step) {
  phase += step;
  return phase >= TAU ? phase - TAU : phase;
}

static void place(Field &c, int i, bool at_top) {
  const Layer &k = LAYERS[c.layer[i]];
  c.x[i] = rnd(-10.0f, 490.0f);
  c.y[i] = at_top ? rnd(-40.0f, -6.0f) : rnd(-10.0f, 320.0f);
  c.v[i] = rnd(k.v_min, k.v_max);
  c.phase[i] = rnd(0.0f, TAU);
  c.amp[i] = rnd(0.15f, 0.45f) * (1 + c.layer[i]);   // sway (px per frame)
  c.rot[i] = rnd(0.0f, 360.0f);
  c.vrot[i] = rnd(-1.5f, 1.5f);
  lv_obj_set_style_image_opa(c.f[i], (lv_opa_t) rnd(k.opa_min, k.opa_max), LV_PART_MAIN);
  c.px[i] = (int16_t) c.x[i];
  c.py[i] = (int16_t) c.y[i];
  lv_obj_set_pos(c.f[i], c.px[i], c.py[i]);
}

// Outside the excluded disc (flake box of `size` px at x, y)?
static bool visible_(const Field &c, float x, float y, int size) {
  if (c.ex_r <= 0) return true;
  float dx = x + size / 2.0f - c.ex_x, dy = y + size / 2.0f - c.ex_y, r = c.ex_r + size / 2.0f;
  return dx * dx + dy * dy > r * r;
}
static int size_(const Field &c, int i) { return c.layer[i] == 0 ? 5 : c.layer[i] == 1 ? 8 : 17; }

// Shows / hides a flake for the excluded disc; returns its visibility
static bool update_vis_(Field &c, int i) {
  bool v = visible_(c, c.x[i], c.y[i], size_(c, i));
  if (v != c.vis[i]) {
    c.vis[i] = v;
    if (v) {   // back in sight: at its current place
      c.px[i] = (int16_t) c.x[i];
      c.py[i] = (int16_t) c.y[i];
      lv_obj_set_pos(c.f[i], c.px[i], c.py[i]);
    }
    lv_obj_set_hidden(c.f[i], !v);
  }
  return v;
}

static void frame(lv_timer_t *) {
  wind_phase_a = advance_phase(wind_phase_a, 0.0105f);
  wind_phase_b = advance_phase(wind_phase_b, 0.0265f);
  float wind = 0.55f * fast_sin(wind_phase_a) + 0.35f * fast_sin(wind_phase_b);
  lv_obj_t *screen = lv_screen_active();
  for (auto &c : fields) {
    if (!c.active || c.page != screen) continue;
    for (int i = 0; i < N; i++) {
      if (c.f[i] == nullptr) continue;
      const Layer &k = LAYERS[c.layer[i]];
      c.y[i] += c.v[i];
      c.phase[i] = advance_phase(c.phase[i], 0.07f);
      c.x[i] += wind * k.wind + fast_sin(c.phase[i]) * c.amp[i];
      if (c.y[i] > 326.0f) place(c, i, true);
      if (c.x[i] < -20.0f) c.x[i] += 510.0f;   // blown off screen by the wind: wrap around
      if (c.x[i] > 490.0f) c.x[i] -= 510.0f;
      if (!update_vis_(c, i)) continue;   // behind the gauge: nothing to draw
      // Moved (= redrawn) only when the pixel position changes
      int16_t nx = (int16_t) c.x[i], ny = (int16_t) c.y[i];
      if (nx != c.px[i] || ny != c.py[i]) {
        c.px[i] = nx;
        c.py[i] = ny;
        lv_obj_set_pos(c.f[i], nx, ny);
      }
      if (c.layer[i] == 2) {   // crystals rotate slowly: pre-rotated image swapped
        c.rot[i] += c.vrot[i];
        int k = ((int) std::floor(c.rot[i] / 5.0f) % ROT_FRAMES + ROT_FRAMES) % ROT_FRAMES;
        if (k != c.rf[i]) {
          c.rf[i] = (int8_t) k;
          lv_image_set_src(c.f[i], (i % 2) ? img_cr12[k] : img_cr17[k]);
        }
      }
    }
  }
}

// c12 / c17: the 12 rotation frames of each crystal size
static void images(const lv_image_dsc_t *s5, const lv_image_dsc_t *s8, const lv_image_dsc_t *const *c12,
                   const lv_image_dsc_t *const *c17) {
  init_sin_table();
  img_soft5 = s5;
  img_soft8 = s8;
  for (int k = 0; k < ROT_FRAMES; k++) {
    img_cr12[k] = c12[k];
    img_cr17[k] = c17[k];
  }
}

// Excluded disc of a screen (center, radius in px): no flake drawn there
static void exclude(int n, int x, int y, int r) {
  if (n < 0 || n >= N_FIELDS) return;
  fields[n].ex_x = x;
  fields[n].ex_y = y;
  fields[n].ex_r = r;
}

// Creates the snowflakes of a screen, behind all its widgets
static void init(int n, lv_obj_t *page) {
  if (n < 0 || n >= N_FIELDS || fields[n].page != nullptr || img_soft5 == nullptr) return;
  Field &c = fields[n];
  c.page = page;
  int i = 0;
  for (int k = 0; k < 3; k++) {
    for (int j = 0; j < LAYERS[k].count && i < N; j++, i++) {
      c.f[i] = nullptr;
      if (!used_(n, i)) continue;
      lv_obj_t *f = lv_image_create(page);
      const lv_image_dsc_t *src = k == 0 ? img_soft5 : k == 1 ? img_soft8 : ((i % 2) ? img_cr12[0] : img_cr17[0]);
      lv_image_set_src(f, src);
      // A8 images (alpha only): LVGL paints them with the recolor color,
      // black by default -> slightly bluish snow white
      lv_obj_set_style_image_recolor(f, lv_color_hex(0xEAF4FF), LV_PART_MAIN);
      lv_obj_set_style_image_recolor_opa(f, LV_OPA_COVER, LV_PART_MAIN);
      lv_obj_set_clickable(f, false);
      lv_obj_set_hidden(f, true);
      lv_obj_move_background(f);
      c.f[i] = f;
      c.layer[i] = k;
      c.rf[i] = 0;
      c.vis[i] = false;
      place(c, i, false);
    }
  }
}

// Turns a screen's snow on / off (called every second by four.yaml)
static void enable(int n, bool on) {
  if (n < 0 || n >= N_FIELDS) return;
  Field &c = fields[n];
  if (c.page == nullptr || on == c.active) return;
  c.active = on;
  for (int i = 0; i < N; i++) {
    if (c.f[i] == nullptr) continue;
    if (on) {
      place(c, i, false);
      c.vis[i] = !visible_(c, c.x[i], c.y[i], size_(c, i));   // forces the update below
      update_vis_(c, i);
    } else {
      c.vis[i] = false;
      lv_obj_set_hidden(c.f[i], true);
    }
  }
  bool any_active = false;
  for (auto &ch : fields) any_active |= ch.active;
  if (any_active) {
    if (timer == nullptr) timer = lv_timer_create(frame, 40, nullptr);
    else lv_timer_resume(timer);
  } else if (timer != nullptr) {
    lv_timer_pause(timer);
  }
}

}  // namespace snow
