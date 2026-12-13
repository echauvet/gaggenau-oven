// Name given to the oven by its user (Infos page, captive portal): shown on
// the boot splash (instead of the model), in the captive portal and sent to
// Home Assistant ("Oven name"). Saved in flash ("oven_name_v1"), erased by a
// factory reset like every other data. The network name (four-g.local) is NOT
// changed: OTA updates and Home Assistant keep finding the oven.
#pragma once
#include <cstring>
#include <string>
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"

namespace oven_name {

static const size_t MAX_LEN = 24;   // characters kept (UTF-8 bytes)
struct Saved {
  uint32_t magic;
  char name[MAX_LEN + 1];
};
static const uint32_t MAGIC = 0x4E414D31;   // "NAM1"
static Saved saved_{};
static esphome::ESPPreferenceObject pref_;

static inline void load() {
  pref_ = esphome::global_preferences->make_preference<Saved>(esphome::fnv1_hash("oven_name_v1"), true);
  if (!pref_.load(&saved_) || saved_.magic != MAGIC) saved_ = Saved{};
  saved_.name[MAX_LEN] = 0;
}
// "" when not named yet
static inline const char *get() { return saved_.name; }
static inline void set(const std::string &n) {
  std::string t;
  for (char c : n)   // control characters (tab, line feed...) dropped
    if ((unsigned char) c >= 0x20 && c != 0x7F) t += c;
  if (t.size() > MAX_LEN) {   // cut on a UTF-8 character boundary (before trimming)
    size_t k = MAX_LEN;
    while (k > 0 && (t[k] & 0xC0) == 0x80) k--;
    t.resize(k);
  }
  while (!t.empty() && t.back() == ' ') t.pop_back();   // trailing spaces
  size_t b = 0;
  while (b < t.size() && t[b] == ' ') b++;
  t = t.substr(b);
  saved_.magic = MAGIC;
  memset(saved_.name, 0, sizeof(saved_.name));
  memcpy(saved_.name, t.data(), t.size());
  pref_.save(&saved_);
  esphome::global_preferences->sync();
}

}  // namespace oven_name
