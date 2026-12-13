// PID autotune (four.yaml): tracking and cancellation of the ESPHome
// autotune (climate.pid "regulator").
//
// ESPHome offers neither "autotune running?" nor "cancel". The autotuner is
// a protected member (autotuner_) of a final class: it is reached through the
// standard explicit template instantiation idiom (legal C++, without modifying
// ESPHome). Revisit if ESPHome renames this member.
#pragma once
#include <cstring>
#include <memory>
#include "esphome/components/pid/pid_climate.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"

namespace pid_autotune {

using esphome::pid::PIDAutotuner;
using esphome::pid::PIDClimate;

struct TagTuner {
  using type = std::unique_ptr<PIDAutotuner> PIDClimate::*;
  friend type access(TagTuner);
};
template<typename Tag, typename Tag::type M> struct Stealer {
  friend typename Tag::type access(Tag) { return M; }
};
template struct Stealer<TagTuner, &PIDClimate::autotuner_>;

static inline std::unique_ptr<PIDAutotuner> &tuner(PIDClimate *c) { return c->*access(TagTuner{}); }

// Autotune started and not yet finished (it is then driving the heating)
static inline bool running(PIDClimate *c) { return tuner(c) && !tuner(c)->is_finished(); }
// Autotune finished successfully: ESPHome has just applied its gains
static inline bool finished(PIDClimate *c) { return tuner(c) && tuner(c)->is_finished(); }
// Cancels (or forgets, once the gains have been read) the autotune
static inline void clear(PIDClimate *c) { tuner(c).reset(); }

// Resume after a software reboot (OTA, Restart button): the internal state
// of the test is not accessible, so only "test running" and its elapsed time
// are stored; the test is restarted at boot if cooking resumes.
// Written directly to flash (the loop may be blocked).
struct Resume {
  uint8_t active;      // 1 = an autotune was running
  int32_t elapsed_s;   // its elapsed time
};
static inline esphome::ESPPreferenceObject &autotune_pref() {
  static esphome::ESPPreferenceObject pref =
      esphome::global_preferences->make_preference<Resume>(esphome::fnv1_hash("oven_autotune_v1"), true);
  return pref;
}
static inline void resume_write(bool active, int32_t elapsed_s) {
  Resume r;
  memset(&r, 0, sizeof(r));   // padding bytes too: identical data is not rewritten to flash
  r.active = active ? 1 : 0;
  r.elapsed_s = elapsed_s;
  autotune_pref().save(&r);
  esphome::global_preferences->sync();
}
// Reads then clears (single use)
static inline bool resume_read(Resume &r) {
  bool ok = autotune_pref().load(&r) && r.active == 1;
  if (ok) resume_write(false, 0);
  return ok;
}

}  // namespace pid_autotune
