#pragma once

#include <cmath>
#include <cstdint>

namespace ble_scan {

namespace tip_filter_config {
static const uint32_t WINDOW_MS = 60000;
static const uint32_t HOLD_MS = 240000;
static const float RISE_C = 4.0f;
}

// Stateful, ESPHome-independent filter for one Bluetooth tip reading.
// It keeps no ambient-sensor state: only the tip value and its receive time
// are used to decide whether a jump is anomalous.
struct TipFilter {
  float last = NAN;
  uint32_t last_ms = 0;
  uint32_t hold_until = 0;

  void reset() {
    last = NAN;
    last_ms = 0;
    hold_until = 0;
  }

  bool ignored(uint32_t now) const {
    return hold_until != 0 &&
           (int32_t) (now - hold_until) < 0;
  }

  bool accept(float tip, uint32_t now, float *rise_out = nullptr) {
    if (hold_until != 0) {
      if (ignored(now)) return false;
      reset();
    }
    if (std::isnan(tip)) return false;

    if (std::isnan(last) || last_ms == 0 ||
        now - last_ms > tip_filter_config::WINDOW_MS) {
      last = tip;
      last_ms = now;
      if (rise_out) *rise_out = 0.0f;
      return true;
    }

    uint32_t dt = now - last_ms;
    float rise = tip - last;
    if (rise_out) *rise_out = rise;
    if (dt <= tip_filter_config::WINDOW_MS &&
        rise >= tip_filter_config::RISE_C) {
      hold_until = now + tip_filter_config::HOLD_MS;
      if (hold_until == 0) hold_until = 1;
      return false;
    }

    last = tip;
    last_ms = now;
    return true;
  }
};

}
