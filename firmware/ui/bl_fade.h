// Fades done with the BACKLIGHT instead of pixels.
// A pixel fade (LVGL's FADE_IN screen load, or an overlay whose opacity
// changes) blends the whole 480x320 screen at every frame: up to ~190 ms per
// frame here (measured 2026-12-02, "lvgl took a long time"), so fades were
// jerky. Dimming the backlight (PWM) costs nothing and is perfectly smooth:
// the backlight goes down, the screen changes at once in the dark, the
// backlight comes back up.
// four.yaml registers how to drive the backlight (on_boot, priority 370);
// used by fast_slide.h (every FADE screen load) and splash.h (its end).
#pragma once
#include <cstdint>
#include <functional>

namespace bl_fade {

// Set brightness (0..1) over a transition (ms); brightness the light is
// going to (its target, not the value in the middle of a transition)
static std::function<void(float, uint32_t)> set_;
static std::function<float()> target_;
static float restore_override_ = -1.0f;   // one-shot: level to come back to

static inline void setup(std::function<void(float, uint32_t)> set, std::function<float()> target) {
  set_ = std::move(set);
  target_ = std::move(target);
}
static inline bool ready() { return set_ && target_; }

// Next fade comes back to this level instead of the current one (wake-up
// from sleep: back to the brightness before sleep, not the dimmed one)
static inline void restore_to(float level) { restore_override_ = level; }

// Almost black, but still "on" (brightness 0 would switch the light off)
static constexpr float DARK = 0.01f;

// Last level seen above the dark of a fade
static float good_ = 1.0f;

// Level to come back to after a fade (one-shot override consumed); DARK when
// another fade is going dark (fast_slide.h then loads the page at once and
// leaves the light to that fade)
static inline float take_level() {
  float b = restore_override_ >= 0.0f ? restore_override_ : (target_ ? target_() : 1.0f);
  restore_override_ = -1.0f;
  if (b > DARK * 2) good_ = b;
  return b;
}

// Same, for a fade that must end lit (the boot animation's end): never the
// dark of another fade, the last good level instead. Taking DARK there left
// the screen black (seen 1.2.61: slides and boot animations chained by the
// stress test).
static inline float take_lit_level() {
  float b = take_level();
  return b > DARK * 2 ? b : good_;
}

}  // namespace bl_fade
