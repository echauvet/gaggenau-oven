// Touch made tolerant for big or dry fingers (kitchen use).
//
// A dry finger gives a weak signal: the controller loses it for one or two
// readings in the middle of a press. Unfiltered, LVGL sees a release and a new
// press: a button fires twice, a long press starts over, a slider lets go. A
// wide finger also rolls while it presses: its center moves by 10-15 px, which
// LVGL took for the start of a scroll, and the tap was lost.
//
//   - a release counts only once the finger has been away for RELEASE_MS; the
//     press goes on at its last position meanwhile;
//   - a press must move by MOVE_PX before it becomes a scroll (LVGL: 10 px).
#pragma once
#include "esphome/core/hal.h"
#include "lvgl.h"

namespace touch_assist {

static constexpr uint32_t RELEASE_MS = 50;   // longest signal loss bridged
static constexpr uint8_t MOVE_PX = 20;       // finger roll still taken as a tap

static lv_indev_read_cb_t read_ = nullptr;   // reading of the ESPHome driver
static lv_point_t last_ = {0, 0};            // last position with the finger on
static uint32_t seen_ms_ = 0;                // when it was read
static bool held_ = false;                   // press in progress, as LVGL sees it

static void read_cb_(lv_indev_t *indev, lv_indev_data_t *data) {
  read_(indev, data);
  uint32_t now = esphome::millis();
  if (data->state == LV_INDEV_STATE_PRESSED) {
    last_ = data->point;
    seen_ms_ = now;
    held_ = true;
  } else if (held_) {
    data->point = last_;
    if (now - seen_ms_ < RELEASE_MS) data->state = LV_INDEV_STATE_PRESSED;
    else held_ = false;
  }
}

// Once, after the creation of the LVGL touch input
static inline void setup() {
  lv_indev_t *indev = lv_indev_get_next(nullptr);
  if (indev == nullptr || read_ != nullptr) return;
  read_ = lv_indev_get_read_cb(indev);
  if (read_ == nullptr) return;
  lv_indev_set_read_cb(indev, read_cb_);
  lv_indev_set_scroll_limit(indev, MOVE_PX);
}

}  // namespace touch_assist
