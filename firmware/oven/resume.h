// Cooking resume after a reboot (four.yaml).
// A snapshot of the cooking state and of the virtual probe is written directly
// to flash: every snapshot_period_s while cooking (5x less often while the
// oven is only hot), at the start of an OTA and before a software reboot
// (the usual restore_value mechanism does not run during the OTA).
// On the next boot, cooking resumes where it left off (see four.yaml).
#pragma once
#include <cstdint>
#include "esp_attr.h"
#include "esp_system.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"

struct CookingSnapshot {
  uint8_t active;        // 1 = a cooking session is to be resumed
  uint8_t reached;       // preheat finished
  uint8_t grill;         // bit 0: grill selected; bit 1: convection NOT selected
                         // (0 in older snapshots: convection was always on)
  uint8_t bottom;        // bottom element selected
  int32_t elapsed_s;     // cooking time already elapsed
  int32_t remaining_s;   // time left on the timer
  int32_t timer_min;     // timer setting (min)
  int32_t setpoint;      // setpoint (°C)
  float temperature;     // (simulated) temperature at the time of the snapshot
  uint32_t timestamp;    // NTP time (epoch) of the snapshot, 0 if unknown
};

// Snapshot awaiting the resume decision (power loss: decided once time is synced)
static CookingSnapshot pending_snapshot{};

static inline esphome::ESPPreferenceObject &snapshot_pref() {
  static esphome::ESPPreferenceObject pref =
      esphome::global_preferences->make_preference<CookingSnapshot>(esphome::fnv1_hash("oven_resume_v1"), true);
  return pref;
}

// Immediate write to flash (sync), usable during the OTA
static inline void resume_write(const CookingSnapshot &r) {
  snapshot_pref().save(&r);
  esphome::global_preferences->sync();
}

// Diagnostic ("Simulate power loss" button): the next software reboot is
// treated as a power loss (RTC_NOINIT: survives the reset)
static RTC_NOINIT_ATTR uint32_t simulate_power_loss_magic;
static constexpr uint32_t SIMULATE_POWER_LOSS = 0x50A1C0DEu;

// Reads the snapshot (cooking and/or virtual probe temperature). It is NOT
// cleared here: a second reboot right after this one (brownout when a relay
// closes, unplugged twice...) must still find it. It is rewritten by the
// resumed cooking, or with active = 0 by stop_oven / resume_abandon.
// software = software reboot (OTA, Restart button), otherwise power loss /
// hardware reset / brownout.

static inline bool resume_read(CookingSnapshot &r, bool &software) {
  software = esp_reset_reason() == ESP_RST_SW;
  if (simulate_power_loss_magic == SIMULATE_POWER_LOSS) software = false;
  simulate_power_loss_magic = 0;
  return snapshot_pref().load(&r);
}
