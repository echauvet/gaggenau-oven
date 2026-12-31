// Icons of the main screen: fan (turns with the oven, no switch) and heating
// elements (convection, grill, bottom heat), animated while they work:
// convection turns with the fan (orange = its element heats), heat waves leave
// the grill and the bottom element. Pre-drawn frames (tools/gen_icons.py),
// chosen from the clock: only the 40 x 40 px of the icon are redrawn. While a
// fan turns on the main screen, LVGL refreshes at every loop instead of 30/s
// (pace_()): the blades move by small steps. Measured 1.3.6: 40 frames/s
// instead of 23, core 1 at 31 % instead of 23 %.
#pragma once
#include <initializer_list>
#include "esphome/core/hal.h"
#include "lvgl.h"
#include "anim_step.h"   // LVGL_FRAME_MS

namespace mode_icons {

enum Mode : uint8_t { FAN, CONVECTION, GRILL, BOTTOM, MODES };

static constexpr uint32_t HEATING = 0xFF6A1A;    // element on: orange whatever the theme
static constexpr uint32_t RUNNING = 0xE8EAF0;    // fan turning (no heat: not orange)
static constexpr uint32_t IDLE = 0x5A606C;       // mode not selected
static constexpr uint32_t UNPLUGGED = 0x2A2E36;  // element at 0 W

static constexpr uint32_t FAN_FRAME_MS = 16;     // LVGL frame while a fan turns on the screen
static constexpr uint8_t MAX_FRAMES = 12;

struct Icon {
  lv_obj_t *img;
  const lv_image_dsc_t *still;
  const lv_image_dsc_t *frames[MAX_FRAMES];
  uint8_t n;            // number of frames
  uint16_t cycle_ms;    // duration of all the frames
  bool moving;
  uint32_t color;
};
static Icon icons_[MODES] = {};
static bool slow = false;   // half speed while the oven cools down
static bool snowing = false;   // the snow falls: LVGL stays at 30 frames/s (much more to draw)

static inline void setup(Mode m, lv_obj_t *img, const lv_image_dsc_t *still, uint16_t cycle_ms,
                         std::initializer_list<const lv_image_dsc_t *> frames) {
  Icon &i = icons_[m];
  i.still = still;
  i.cycle_ms = cycle_ms;
  i.n = 0;
  for (auto *f : frames)
    if (i.n < MAX_FRAMES) i.frames[i.n++] = f;
  i.color = 0xFFFFFFFF;   // none yet
  i.img = img;
}

// LVGL frame period: short only while a fan turns on the page displayed
static inline void pace_() {
  static bool fast = false;
  bool want = false;
  for (Mode m : {FAN, CONVECTION}) {
    const Icon &i = icons_[m];
    if (i.moving && !snowing && lv_obj_get_screen(i.img) == lv_screen_active()) want = true;
  }
  if (want == fast) return;
  fast = want;
  uint32_t ms = want ? FAN_FRAME_MS : LVGL_FRAME_MS;
  lv_timer_set_period(lv_display_get_refr_timer(lv_display_get_default()), ms);
  lv_timer_set_period(lv_anim_get_timer(), ms);
}

// Frame taken from the clock, not from the animation value: the speed stays
// exact whatever the refresh rate
static void frame_cb_(void *o, int32_t) {
  pace_();   // also when another page is displayed: back to 30 frames/s
  for (Icon &i : icons_) {
    if (i.img != o) continue;
    uint32_t cycle = slow ? 2 * i.cycle_ms : i.cycle_ms;
    const lv_image_dsc_t *f = i.frames[esphome::millis() % cycle * i.n / cycle];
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
    pace_();
  }
}

}  // namespace mode_icons
