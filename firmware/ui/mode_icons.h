// Icons of the main screen: fan (turns with the oven, no switch) and heating
// elements (convection, grill, bottom heat), animated while they work:
// convection turns with the fan (orange = its element heats), heat waves leave
// the grill and the bottom element. Pre-drawn frames (tools/gen_icons.py),
// swapped on a time grid: only the 40 x 40 px of the icon are redrawn.
#pragma once
#include <initializer_list>
#include "esphome/core/hal.h"
#include "lvgl.h"

namespace mode_icons {

enum Mode : uint8_t { FAN, CONVECTION, GRILL, BOTTOM, MODES };

static constexpr uint32_t HEATING = 0xFF6A1A;    // element on: orange whatever the theme
static constexpr uint32_t RUNNING = 0xE8EAF0;    // fan turning (no heat: not orange)
static constexpr uint32_t IDLE = 0x5A606C;       // mode not selected
static constexpr uint32_t UNPLUGGED = 0x2A2E36;  // element at 0 W

struct Icon {
  lv_obj_t *img;
  const lv_image_dsc_t *still;
  const lv_image_dsc_t *frames[8];
  uint8_t n;            // number of frames
  uint16_t period_ms;   // duration of a frame
  bool moving;
  uint32_t color;
};
static Icon icons_[MODES] = {};
static bool slow = false;   // half speed while the oven cools down (the snow may fall then: less to draw)

static inline void setup(Mode m, lv_obj_t *img, const lv_image_dsc_t *still, uint16_t period_ms,
                         std::initializer_list<const lv_image_dsc_t *> frames) {
  Icon &i = icons_[m];
  i.still = still;
  i.period_ms = period_ms;
  i.n = 0;
  for (auto *f : frames)
    if (i.n < 8) i.frames[i.n++] = f;
  i.color = 0xFFFFFFFF;   // none yet
  i.img = img;
}

// Frame taken from the clock, not from the animation value: the icons change
// in the same LVGL refresh as the blinks of the screen (OPA_STEP_MS grid)
static void frame_cb_(void *o, int32_t) {
  for (Icon &i : icons_) {
    if (i.img != o) continue;
    const lv_image_dsc_t *f = i.frames[(esphome::millis() / (slow ? 2 * i.period_ms : i.period_ms)) % i.n];
    if (lv_image_get_src(i.img) != f) lv_image_set_src(i.img, f);
  }
}

// moving: element (or fan) running. Nothing is redrawn without a change
static inline void set(Mode m, bool moving, uint32_t color) {
  Icon &i = icons_[m];
  if (i.img == nullptr || i.n == 0) return;
  if (color != i.color) {
    i.color = color;
    lv_obj_set_style_image_recolor(i.img, lv_color_hex(color), LV_PART_MAIN);
  }
  if (moving == i.moving) return;
  i.moving = moving;
  if (moving) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, i.img);
    lv_anim_set_exec_cb(&a, frame_cb_);
    lv_anim_set_values(&a, 0, 100);   // only drives the callback
    lv_anim_set_duration(&a, 1000);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
  } else {
    lv_anim_delete(i.img, frame_cb_);
    lv_image_set_src(i.img, i.still);
  }
}

}  // namespace mode_icons
