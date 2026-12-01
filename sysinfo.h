// System helpers used by the Settings > Info page (four.yaml, update_info script).
#pragma once
#include <cstdio>
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i18n.h"

// Cause of the last reboot, in plain words
static inline const char *info_reset_reason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return tr(S_RST_POWERON);
    case ESP_RST_SW:        return tr(S_RST_SW);
    case ESP_RST_PANIC:     return tr(S_RST_PANIC);
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return tr(S_RST_WDT);
    case ESP_RST_BROWNOUT:  return tr(S_RST_BROWNOUT);
    case ESP_RST_DEEPSLEEP: return tr(S_RST_DEEPSLEEP);
    case ESP_RST_EXT:       return tr(S_RST_EXT);
    default:                return tr(S_RST_UNKNOWN);
  }
}

// Bytes -> "12,3 Mo" / "85 Ko"
static inline void info_size(char *b, size_t n, size_t bytes) {
  if (bytes >= 1024 * 1024)
    snprintf(b, n, tr(S_FMT_SIZE_MB), bytes / (1024.0 * 1024.0));
  else
    snprintf(b, n, tr(S_FMT_SIZE_KB), (unsigned) (bytes / 1024));
}

// ---- CPU load of the two cores ---------------------------------------------
// Load = 100 % minus the share of time given to the core's FreeRTOS idle task,
// measured between two samples (FreeRTOS run-time stats, esp_timer clock in
// µs, 64-bit counter: CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS in four.yaml).
// cpu_sample() is called every 2 s by four.yaml (always, so the value is
// right as soon as the Info page opens); cpu_load[] holds the last result.
static int cpu_load[2] = {-1, -1};

static inline void cpu_sample() {
  static uint64_t prev_idle[2] = {0, 0};
  static int64_t prev_t = 0;
  int64_t now = esp_timer_get_time();
  for (int c = 0; c < 2; c++) {
    uint64_t idle = ulTaskGetIdleRunTimeCounterForCore(c);
    if (prev_t != 0 && now > prev_t) {
      double share = (double) (idle - prev_idle[c]) / (double) (now - prev_t);
      int load = (int) (100.0 - share * 100.0 + 0.5);
      cpu_load[c] = load < 0 ? 0 : (load > 100 ? 100 : load);
    }
    prev_idle[c] = idle;
  }
  prev_t = now;
}

// "12 % / 34 %" (core 0 / core 1), "-" before the first measurement
static inline void cpu_text(char *b, size_t n) {
  if (cpu_load[0] < 0) snprintf(b, n, "-");
  else snprintf(b, n, "%d %% / %d %%", cpu_load[0], cpu_load[1]);
}
