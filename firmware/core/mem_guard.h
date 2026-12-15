// Memory guards: internal RAM and PSRAM must never run out (user's request,
// 2026-12-15: stability first).
//
// - Optional allocations (reminder pictures, the page-slide image) go through
//   psram_room(): refused when they would leave less than PSRAM_RESERVE free,
//   or while memory is low. A refusal is logged; the feature then does
//   without (no picture, LVGL's own slide).
// - check(), every 5 s (four.yaml): free size, largest block and lowest free
//   size ever of both heaps. Crossing into "low" logs an error once (it goes
//   to the error log of the Info page); back above the limit + 25 % (no
//   flapping), an info line. low() tells the guarded features to hold back.
// - Last resort for years of running (slow fragmentation): internal RAM
//   critical (SRAM_CRIT free or SRAM_BLOCK_CRIT largest block) without a
//   break for critical_s() seconds -> four.yaml restarts the firmware while
//   the oven does not heat (a hang would be worse; cooking resumes anyway).
#pragma once

#include <cstddef>
#include <cstdint>
#include "esp_heap_caps.h"
#include "esphome/core/log.h"

namespace mem_guard {

static constexpr size_t PSRAM_RESERVE = 512 * 1024;   // kept free by optional allocations
// Internal RAM: ~57 kB free in use, 22 kB lowest at boot (Wi-Fi + Bluetooth
// start), 16 kB while a sound plays over the boot animation (the speaker's
// task stack and I2S DMA buffers, ~14 kB, are internal by necessity). Limits
// below those normal lows, so that "low" means trouble, not a sound.
static constexpr size_t SRAM_LOW = 12 * 1024;         // internal RAM free
static constexpr size_t SRAM_BLOCK_LOW = 6 * 1024;    // largest internal block (Wi-Fi, BLE, LVGL)
static constexpr size_t PSRAM_LOW = 384 * 1024;       // PSRAM free
static constexpr size_t SRAM_CRIT = 8 * 1024;
static constexpr size_t SRAM_BLOCK_CRIT = 3 * 1024;

static bool sram_low_ = false, psram_low_ = false;
static uint32_t crit_since_ms_ = 0;   // 0: not critical
static uint32_t now_ms_ = 0;          // time of the last check

static inline size_t sram_free() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL); }
static inline size_t psram_free() { return heap_caps_get_free_size(MALLOC_CAP_SPIRAM); }

static inline bool low() { return sram_low_ || psram_low_; }

// Room for an optional PSRAM allocation of `bytes`
static inline bool psram_room(size_t bytes, const char *who) {
  const size_t free = psram_free();
  const bool ok = !low() && heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM) >= bytes &&
                  free >= bytes + PSRAM_RESERVE;
  if (!ok)
    ESP_LOGW("mem", "%s: %u bytes refused (PSRAM %u kB free, reserve %u kB%s)", who, (unsigned) bytes,
             (unsigned) (free / 1024), (unsigned) (PSRAM_RESERVE / 1024), low() ? ", memory low" : "");
  return ok;
}

// Low / back to normal, with a 25 % margin on the way back
static inline void check(uint32_t now_ms) {
  now_ms_ = now_ms;
  const size_t s_free = sram_free(), s_block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  const size_t s_min = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
  const bool s_low = sram_low_ ? s_free < SRAM_LOW * 5 / 4 || s_block < SRAM_BLOCK_LOW * 5 / 4
                               : s_free < SRAM_LOW || s_block < SRAM_BLOCK_LOW;
  if (s_low != sram_low_) {
    sram_low_ = s_low;
    if (s_low) {
      ESP_LOGE("mem", "internal RAM low: %u kB free, largest block %u kB (lowest ever %u kB)", (unsigned) (s_free / 1024),
               (unsigned) (s_block / 1024), (unsigned) (s_min / 1024));
    } else {
      ESP_LOGI("mem", "internal RAM back to %u kB free", (unsigned) (s_free / 1024));
    }
  }
  if (s_free < SRAM_CRIT || s_block < SRAM_BLOCK_CRIT) {
    if (crit_since_ms_ == 0) {
      crit_since_ms_ = now_ms == 0 ? 1 : now_ms;
      ESP_LOGE("mem", "internal RAM critical: %u kB free, largest block %u kB", (unsigned) (s_free / 1024),
               (unsigned) (s_block / 1024));
    }
  } else {
    crit_since_ms_ = 0;
  }
  const size_t p_free = psram_free();
  const bool p_low = psram_low_ ? p_free < PSRAM_LOW * 5 / 4 : p_free < PSRAM_LOW;
  if (p_low != psram_low_) {
    psram_low_ = p_low;
    if (p_low) {
      ESP_LOGE("mem", "PSRAM low: %u kB free (lowest ever %u kB)", (unsigned) (p_free / 1024),
               (unsigned) (heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024));
    } else {
      ESP_LOGI("mem", "PSRAM back to %u kB free", (unsigned) (p_free / 1024));
    }
  }
}

// Seconds the internal RAM has been critical without a break (0: it is not)
static inline uint32_t critical_s() { return crit_since_ms_ == 0 ? 0 : (now_ms_ - crit_since_ms_) / 1000; }

}  // namespace mem_guard
