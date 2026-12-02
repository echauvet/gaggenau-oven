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

static const int N = 30;          // snowflakes per screen
static const int N_FIELDS = 2;    // 0 = main screen, 1 = sleep screen

// Depth layers: count, fall speed, opacity, wind sensitivity
struct Layer { int count; float v_min, v_max; int opa_min, opa_max; float wind; };
static const Layer LAYERS[3] = {
    {14, 0.35f, 0.65f, 110, 160, 0.4f},   // far:    soft 5 px flakes
    {10, 0.75f, 1.20f, 170, 220, 0.7f},   // middle: soft 8 px flakes
    {6,  1.30f, 2.00f, 225, 255, 1.0f},   // near:   12/17 px crystals, rotating
};

struct Field {
  lv_obj_t *page = nullptr;
  lv_obj_t *f[N];
  int layer[N];
  float x[N], y[N], v[N], phase[N], amp[N], rot[N], vrot[N];
  int16_t px[N], py[N];   // position currently given to LVGL
  int8_t rf[N];           // rotation frame currently shown (crystals)
  bool active = false;
};
EXT_RAM_BSS_ATTR static Field fields[N_FIELDS];   // in PSRAM
static const int ROT_FRAMES = 12;   // crystal rotation: 12 images over 60 deg (6-fold symmetry)
static const lv_image_dsc_t *img_soft5 = nullptr, *img_soft8 = nullptr;
static const lv_image_dsc_t *img_cr12[ROT_FRAMES] = {}, *img_cr17[ROT_FRAMES] = {};
static lv_timer_t *timer = nullptr;
static float elapsed = 0.0f;

static float rnd(float a, float b) { return a + (b - a) * (esp_random() % 10000) / 10000.0f; }

static void place(Field &c, int i, bool at_top) {
  const Layer &k = LAYERS[c.layer[i]];
  c.x[i] = rnd(-10.0f, 490.0f);
  c.y[i] = at_top ? rnd(-40.0f, -6.0f) : rnd(-10.0f, 320.0f);
  c.v[i] = rnd(k.v_min, k.v_max);
  c.phase[i] = rnd(0.0f, 6.28f);
  c.amp[i] = rnd(0.15f, 0.45f) * (1 + c.layer[i]);   // sway (px per frame)
  c.rot[i] = rnd(0.0f, 360.0f);
  c.vrot[i] = rnd(-1.5f, 1.5f);
  lv_obj_set_style_image_opa(c.f[i], (lv_opa_t) rnd(k.opa_min, k.opa_max), LV_PART_MAIN);
  c.px[i] = (int16_t) c.x[i];
  c.py[i] = (int16_t) c.y[i];
  lv_obj_set_pos(c.f[i], c.px[i], c.py[i]);
}

static void frame(lv_timer_t *) {
  elapsed += 0.05f;
  // Gusty wind: sum of two slow oscillations (px per frame)
  float wind = 0.55f * std::sin(elapsed * 0.21f) + 0.35f * std::sin(elapsed * 0.53f + 1.7f);
  lv_obj_t *screen = lv_screen_active();
  for (auto &c : fields) {
    if (!c.active || c.page != screen) continue;
    for (int i = 0; i < N; i++) {
      const Layer &k = LAYERS[c.layer[i]];
      c.y[i] += c.v[i];
      c.x[i] += wind * k.wind + std::sin(elapsed * 1.4f + c.phase[i]) * c.amp[i];
      if (c.y[i] > 326.0f) place(c, i, true);
      if (c.x[i] < -20.0f) c.x[i] += 510.0f;   // blown off screen by the wind: wrap around
      if (c.x[i] > 490.0f) c.x[i] -= 510.0f;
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
  img_soft5 = s5;
  img_soft8 = s8;
  for (int k = 0; k < ROT_FRAMES; k++) {
    img_cr12[k] = c12[k];
    img_cr17[k] = c17[k];
  }
}

// Creates the snowflakes of a screen, behind all its widgets
static void init(int n, lv_obj_t *page) {
  if (n < 0 || n >= N_FIELDS || fields[n].page != nullptr || img_soft5 == nullptr) return;
  Field &c = fields[n];
  c.page = page;
  int i = 0;
  for (int k = 0; k < 3; k++) {
    for (int j = 0; j < LAYERS[k].count && i < N; j++, i++) {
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
    if (on) place(c, i, false);
    lv_obj_set_hidden(c.f[i], !on);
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
