// Test pill, shown while validate.py drives the screen through the
// diagnostic API actions (instrumentation.yaml: diag_ui / diag_stats).
//  - On LVGL's top layer, above every page: a big "DO NOT DISTURB" button at
//    the bottom, over the START / STOP button (user's request, 2026-12-30).
//  - Drag it with the finger to move it out of the way (it stays where it
//    was dropped, until the next reboot).
//  - Until the verdict is acknowledged, an invisible shield covers the screen:
//    a finger beside the pill does the same as on it, and never reaches the
//    START / STOP button just under it (the pill lies over that button).
//  - While the run goes on (red): a tap (without dragging) cancels it. The
//    next API call answers {"cancelled": true}; validate.py then restores
//    the settings it changed (language, theme, snow) and stops, leaving the
//    screen as it is. Hidden 15 s after the last call if the script dies.
//  - Before a run (diag_ui "arm", blue): "tap to start the tests", with a
//    countdown; a tap starts them at once, otherwise they start by
//    themselves when the countdown is over.
//  - At the end (diag_ui "done"), it takes the verdict's color: green
//    PASS, orange PASS with warnings, red FAIL, and stays until tapped
//    (acknowledged).
// Diagnostic instrumentation: only used by instrumentation.yaml.
#pragma once
#include "instrumentation.h"
#if FW_INSTRUMENTED
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include "esphome/core/hal.h"
#include "lvgl.h"
#include "i18n.h"
#include "anim_step.h"   // label_set()

namespace diag_pill {

enum State { IDLE, ARMED, RUNNING, DONE };
static uint32_t arm_end_ms_ = 0;   // ARMED: automatic start at this time
static bool go_ = false;           // ARMED: tapped (start now)
static State state_ = IDLE;
static lv_obj_t *pill_ = nullptr;
static lv_obj_t *shield_ = nullptr;   // full screen, nothing drawn, takes the touches
static const lv_font_t *font_ = nullptr;
static uint32_t last_ms_ = 0;
static bool cancelled_ = false;
static bool moved_ = false;
static lv_point_t press_{};
static int32_t x0_ = 0, y0_ = 0;
// Texts in US English whatever the screen language: a test tool, not part of the oven's screens
enum Text : uint8_t { T_ARM, T_RUNNING, T_PASS, T_WARN, T_FAIL };
static Text text_ = T_RUNNING;
static std::string label_;   // nature of the test in progress, given by validate.py

// Nature of the test in progress, shown in the pill ("" = generic text)
static inline void set_label(const std::string &label) { label_ = label; }

// Quiet mode (diag_ui "quiet" 1 / 0): no pill over the screen (instant of a
// screenshot, measurements). A touch anywhere then cancels the run
static bool quiet_ = false;

static void hide_() {
  if (state_ == IDLE && shield_ != nullptr && !lv_obj_is_hidden(shield_)) lv_obj_set_hidden(shield_, true);
  if (pill_ != nullptr && !lv_obj_is_hidden(pill_)) lv_obj_set_hidden(pill_, true);
}

// Colors (background, border, text) and text of the pill
static uint32_t bg_ = 0xFFFFFFFF;   // colors in place (bg identifies the set)
static void look_(uint32_t bg, uint32_t border, uint32_t txt, Text text) {
  lv_obj_t *l = lv_obj_get_child(pill_, 0);
  // Styles only when they change: every set redraws the pill and what lies
  // under it (the boot animation's logo: 80 ms frames at each test call)
  if (bg != bg_) {
    bg_ = bg;
    lv_obj_set_style_bg_color(pill_, lv_color_hex(bg), LV_PART_MAIN);
    lv_obj_set_style_border_color(pill_, lv_color_hex(border), LV_PART_MAIN);
    lv_obj_set_style_text_color(l, lv_color_hex(txt), LV_PART_MAIN);
  }
  text_ = text;
  char b[96];
  switch (text) {
    case T_ARM: {
      int32_t left = (int32_t) (arm_end_ms_ - esphome::millis());
      snprintf(b, sizeof(b), "TESTS START IN %d S\nTAP TO START NOW", left > 0 ? (int) ((left + 999) / 1000) : 0);
      break;
    }
    case T_RUNNING:
      if (label_.empty()) snprintf(b, sizeof(b), "DO NOT DISTURB - TEST RUNNING\nTAP TO CANCEL");
      else snprintf(b, sizeof(b), "DO NOT DISTURB - TEST RUNNING\n%s - TAP TO CANCEL", label_.c_str());
      break;
    case T_PASS: snprintf(b, sizeof(b), "TEST DONE: OK\nTAP TO CLOSE"); break;
    case T_WARN: snprintf(b, sizeof(b), "TEST DONE: WARNINGS\nTAP TO CLOSE"); break;
    default: snprintf(b, sizeof(b), "TEST DONE: FAILED\nTAP TO CLOSE"); break;
  }
  label_set(l, b);
}

// Tap on the pill or beside it
static void tapped_() {
  if (state_ == ARMED) {   // start now (the pill turns red at the first test call)
    go_ = true;
    return;
  }
  if (state_ == RUNNING) cancelled_ = true;   // answered to the script at its next call
  state_ = IDLE;                               // running: cancel; done: acknowledged
  hide_();
}

static void event_(lv_event_t *e) {
  lv_event_code_t code = lv_event_get_code(e);
  lv_indev_t *indev = lv_indev_active();
  if (indev == nullptr) return;
  lv_point_t p;
  lv_indev_get_point(indev, &p);
  if (code == LV_EVENT_PRESSED) {
    press_ = p;
    x0_ = lv_obj_get_x(pill_);
    y0_ = lv_obj_get_y(pill_);
    moved_ = false;
  } else if (code == LV_EVENT_PRESSING) {
    int32_t dx = p.x - press_.x, dy = p.y - press_.y;
    if (std::abs(dx) + std::abs(dy) > 8) moved_ = true;
    if (moved_) {
      // Dragged: follows the finger, kept on the screen
      int32_t w = lv_obj_get_width(pill_), h = lv_obj_get_height(pill_);
      int32_t x = std::max<int32_t>(0, std::min<int32_t>(480 - w, x0_ + dx));
      int32_t y = std::max<int32_t>(0, std::min<int32_t>(320 - h, y0_ + dy));
      lv_obj_set_align(pill_, LV_ALIGN_TOP_LEFT);
      lv_obj_set_pos(pill_, x, y);
    }
  } else if (code == LV_EVENT_CLICKED && !moved_) {
    tapped_();
  }
}

static void build_() {
  shield_ = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(shield_);
  lv_obj_set_size(shield_, LV_PCT(100), LV_PCT(100));
  lv_obj_set_clickable(shield_, true);
  lv_obj_set_scrollable(shield_, false);
  lv_obj_set_gesture_bubble(shield_, false);
  lv_obj_set_hidden(shield_, true);
  lv_obj_add_event_cb(shield_, [](lv_event_t *) { tapped_(); }, LV_EVENT_CLICKED, nullptr);
  pill_ = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(pill_);
  lv_obj_set_size(pill_, 472, 72);
  lv_obj_set_style_bg_opa(pill_, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(pill_, 2, LV_PART_MAIN);
  lv_obj_set_style_radius(pill_, 20, LV_PART_MAIN);
  lv_obj_set_clickable(pill_, true);
  lv_obj_set_scrollable(pill_, false);
  lv_obj_set_gesture_bubble(pill_, false);   // a drag is not a page swipe
  lv_obj_set_ext_click_area(pill_, 8);
  lv_obj_t *l = lv_label_create(pill_);
  label_set(l, "");
  lv_obj_set_style_text_font(l, font_, LV_PART_MAIN);
  lv_obj_set_style_text_letter_space(l, 1, LV_PART_MAIN);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
  lv_obj_set_style_text_line_space(l, 4, LV_PART_MAIN);
  lv_obj_center(l);
  lv_obj_set_clickable(l, false);
  lv_obj_align(pill_, LV_ALIGN_BOTTOM_MID, 0, -4);
  lv_obj_set_hidden(pill_, true);
  lv_obj_add_event_cb(pill_, event_, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(pill_, event_, LV_EVENT_PRESSING, nullptr);
  lv_obj_add_event_cb(pill_, event_, LV_EVENT_CLICKED, nullptr);
  lv_indev_t *touch = lv_indev_get_next(nullptr);
  if (touch != nullptr)
    lv_indev_add_event_cb(touch, [](lv_event_t *) {
      if (!quiet_ || state_ != RUNNING) return;
      cancelled_ = true;   // the shield stays until the finger is up (CLICKED)
    }, LV_EVENT_PRESSED, nullptr);
  // Running and no call for 15 s (script stopped): hidden, cancellation
  // forgotten. A finished run's verdict stays until it is tapped.
  lv_timer_create([](lv_timer_t *) {
    if (esphome::millis() - last_ms_ > 15000) {
      if (state_ == RUNNING || state_ == ARMED) {
        state_ = IDLE;
        hide_();
      }
      cancelled_ = false;
      quiet_ = false;   // a script stopped while quiet: touches are free again
    }
  }, 1000, nullptr);
}

static void show_() {
  if (lv_obj_is_hidden(shield_)) lv_obj_set_hidden(shield_, false);
  if (lv_obj_is_hidden(pill_)) lv_obj_set_hidden(pill_, false);
  // on top of the other top-layer objects (boot animation, messages); moved
  // only when needed, as a move redraws it
  lv_obj_t *top = lv_obj_get_parent(pill_);
  if (lv_obj_get_child(top, -1) != pill_) {
    lv_obj_move_foreground(shield_);
    lv_obj_move_foreground(pill_);
  }
}

// Before a run (diag_ui "arm", called every second by validate.py):
// blue pill "tap to start the tests (auto in N s)". Returns true once
// tapped or when the countdown is over: the run can start.
static inline bool arm(const lv_font_t *font, uint32_t seconds) {
  font_ = font;
  if (pill_ == nullptr) build_();
  last_ms_ = esphome::millis();
  lv_display_trigger_activity(lv_display_get_default());   // no sleep screen while waiting
  cancelled_ = false;
  if (state_ != ARMED) {
    state_ = ARMED;
    go_ = false;
    arm_end_ms_ = esphome::millis() + seconds * 1000;
  }
  look_(0x10243A, 0x4DA3FF, 0x9CCBFF, T_ARM);
  show_();
  return go_ || (int32_t) (esphome::millis() - arm_end_ms_) >= 0;
}

// Called by every diagnostic API action: shows the red "running" pill
// (unless the run has just been cancelled) and returns true if the user
// cancelled it
static inline bool keepalive(const lv_font_t *font) {
  font_ = font;
  if (pill_ == nullptr) build_();
  last_ms_ = esphome::millis();
  // Counts as a touch: no sleep screen in the middle of a test (the oven
  // goes to sleep after 1 min without touch when it is off)
  lv_display_trigger_activity(lv_display_get_default());
  if (cancelled_) return true;
  state_ = RUNNING;
  if (quiet_) {   // screenshots: nothing over the screen
    hide_();
    return false;
  }
  look_(0x3A1418, 0xFF5A5A, 0xFF8A8A, T_RUNNING);
  show_();
  return false;
}

// End of the run: verdict color, stays until acknowledged by a tap.
// verdict: "pass", "warn" or "fail"
static inline void finish(const std::string &verdict) {
  if (pill_ == nullptr || cancelled_) return;
  label_.clear();
  state_ = DONE;
  if (verdict == "pass") look_(0x12301E, 0x5BD69A, 0x8AF0BC, T_PASS);
  else if (verdict == "warn") look_(0x3A2A10, 0xFFB020, 0xFFD27A, T_WARN);
  else look_(0x3A1418, 0xFF4D5E, 0xFF8A8A, T_FAIL);
  show_();
}

}  // namespace diag_pill
#endif  // FW_INSTRUMENTED
