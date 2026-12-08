// Energy used by the current cooking cycle, persisted (four.yaml).
// Saved as an ESPHome preference: every 60 s while heating and at cycle
// start / stop (written to flash by ESPHome's periodic flash write), and at
// the start of an OTA with an immediate write (the ESPHome loop is blocked
// during the OTA).
// On reboot: after an OTA, the cycle resumes with its energy count;
// after a power loss, the interrupted cycle is closed and added to the total.
#pragma once
#include <cstdint>
#include <cstring>
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"

struct EnergyCycle {
  uint8_t active;       // 1 = a cycle was in progress
  float kwh;            // energy used by the cycle so far
  int32_t duration_s;   // cycle duration so far
};

static inline esphome::ESPPreferenceObject &energy_pref() {
  static esphome::ESPPreferenceObject pref =
      esphome::global_preferences->make_preference<EnergyCycle>(esphome::fnv1_hash("oven_energy_v1"), true);
  return pref;
}

// immediate = write to flash right away (OTA)
static inline void energy_write(bool active, float kwh, int32_t duration_s, bool immediate) {
  EnergyCycle e;
  memset(&e, 0, sizeof(e));   // padding bytes too: identical data is not rewritten to flash
  e.active = active ? 1 : 0;
  e.kwh = kwh;
  e.duration_s = duration_s;
  energy_pref().save(&e);
  if (immediate) esphome::global_preferences->sync();
}

static inline bool energy_read(EnergyCycle &e) { return energy_pref().load(&e) && e.active == 1; }
