// Reminders sent through the API (MCP server, Home Assistant): "turn the
// chicken over in 20 min". Kept on the oven (an assistant cannot wake up by
// itself later), in RAM only: a restart forgets them. Scheduling shows the
// remote order window; when due, the 1 s interval of four.yaml shows the
// message over any page and rings until the screen is touched.
#pragma once

#include <cstdint>
#include "anim_step.h"   // utf8_copy()

namespace reminders {

static constexpr int MAX = 4;                 // pending at once
static constexpr size_t LEN = 64;             // bytes: two lines of the message card
static constexpr uint32_t MAX_DELAY_S = 86400;   // 24 h (millis() differences stay valid)

struct Item {
  bool used;
  uint32_t due_ms;
  char text[LEN];
};
static Item items_[MAX] = {};
static char last_[LEN] = "";   // latest scheduled: text and delay in minutes (order window)
static int last_min_ = 0;

// Adds a reminder due in delay_s seconds (clamped to 24 h); false when MAX are pending.
static inline bool add(const char *text, uint32_t delay_s, uint32_t now_ms) {
  for (auto &r : items_)
    if (!r.used) {
      r.used = true;
      r.due_ms = now_ms + (delay_s < MAX_DELAY_S ? delay_s : MAX_DELAY_S) * 1000u;
      utf8_copy(r.text, LEN, text);
      utf8_copy(last_, LEN, text);
      last_min_ = (int) (((delay_s < MAX_DELAY_S ? delay_s : MAX_DELAY_S) + 59) / 60);
      return true;
    }
  return false;
}

static inline void clear() {
  for (auto &r : items_) r.used = false;
}

// Earliest reminder due at now_ms: its text copied to out, then removed.
static inline bool take_due(uint32_t now_ms, char *out, size_t n) {
  Item *best = nullptr;
  for (auto &r : items_)
    if (r.used && (int32_t) (now_ms - r.due_ms) >= 0 &&
        (best == nullptr || (int32_t) (r.due_ms - best->due_ms) < 0))
      best = &r;
  if (best == nullptr) return false;
  utf8_copy(out, n, best->text);
  best->used = false;
  return true;
}

}  // namespace reminders
