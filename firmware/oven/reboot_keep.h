// What a reboot would otherwise lose, kept across it: the Info charts (10 min)
// and the error log. Written in on_shutdown (OTA update, RESTART button) and,
// while cooking, every snapshot_period_s (60 s: kept after a power loss too),
// with the NTP time of the save (~5 kB per write; the NVS partition spreads
// the writes over its 112 pages).
//  - Error log: put back at boot (its lines carry their own time).
//  - Charts: held until the time is synced, then put back with the reboot gap
//    as empty points (5 s each; power 0 W per second), followed by the points
//    taken since the boot; dropped when the gap is longer than the charts
//    (10 min) or the time of the save is unknown.
// Power loss outside cooking: nothing written since the last save, which is
// then older than the charts (dropped); the error log comes back.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include "esp_attr.h"
#include "esp_system.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"
#include "charts.h"
#include "errors.h"

namespace reboot_keep {

static const uint32_t MAGIC = 0x4B45503Au;   // "KEP:"

struct Saved {
  uint32_t magic;
  uint32_t epoch;                 // NTP time of the save, 0 if unknown
  // charts (series in order, oldest first)
  int16_t n, pw_n;
  float temp[G_N], sp[G_N], demand[G_N], relay[G_N];
  uint16_t pw[G_SEC];
  // error log (oldest first)
  int16_t err_n;
  char err[ERRORS_MAX][ERRORS_LEN];
};

EXT_RAM_BSS_ATTR static Saved buf_;   // ~5 kB: in PSRAM
static bool charts_pending_ = false;  // restored charts waiting for the time sync

static inline esphome::ESPPreferenceObject &pref_() {
  static esphome::ESPPreferenceObject p =
      esphome::global_preferences->make_preference<Saved>(esphome::fnv1_hash("oven_rebootkeep_v1"), true);
  return p;
}

// Current error log into a record (oldest first)
static inline void copy_errors_(Saved &s) {
  taskENTER_CRITICAL(&errors_mux);
  s.err_n = (int16_t) errors_n;
  for (int k = 0; k < errors_n; k++)
    memcpy(s.err[k], errors_buf[(errors_head - errors_n + k + ERRORS_MAX) % ERRORS_MAX], ERRORS_LEN);
  taskEXIT_CRITICAL(&errors_mux);
}

// on_shutdown: everything saved and written at once (sync)
static inline void apply_charts(uint32_t now_epoch, uint32_t uptime_s);
static inline void save(uint32_t epoch) {
  if (charts_pending_) {
    if (epoch == 0) {
      // time still unknown: the restored record is written back as is (its
      // charts keep their own save time), with the current error log
      buf_.magic = MAGIC;
      copy_errors_(buf_);
      pref_().save(&buf_);
      esphome::global_preferences->sync();
      return;
    }
    apply_charts(epoch, esphome::millis() / 1000);   // put back first: buf_ is reused below
  }
  Saved &s = buf_;
  memset(&s, 0, sizeof(s));
  s.magic = MAGIC;
  s.epoch = epoch;
  s.n = (int16_t) g_n;
  for (int k = 0; k < g_n; k++) {
    s.temp[k] = g_val(g_temp, k);
    s.sp[k] = g_val(g_sp, k);
    s.demand[k] = g_val(g_demand, k);
    s.relay[k] = g_val(g_relay, k);
  }
  s.pw_n = (int16_t) g_pw_n;
  for (int k = 0; k < g_pw_n; k++) s.pw[k] = g_pw[(g_pw_head - g_pw_n + k + G_SEC) % G_SEC];
  copy_errors_(s);
  pref_().save(&s);
  esphome::global_preferences->sync();
}

// Boot: read once and invalidated (not brought back twice); error log put
// back at once, charts kept for apply_charts() (its time check)
static inline void load() {
  Saved &s = buf_;
  if (!pref_().load(&s) || s.magic != MAGIC) return;
  // invalidated: the same buffer with magic 0 (no 5 kB copy on the loop stack)
  uint32_t magic = s.magic;
  s.magic = 0;
  pref_().save(&s);      // one write per boot after a software reboot
  s.magic = magic;
  int en = std::max(0, std::min((int) s.err_n, ERRORS_MAX));
  taskENTER_CRITICAL(&errors_mux);
  // lines logged since the boot come after the restored ones (in PSRAM:
  // ~1 kB, not on the loop stack)
  EXT_RAM_BSS_ATTR static char now_lines[ERRORS_MAX][ERRORS_LEN];
  int cur = errors_n;
  for (int k = 0; k < cur; k++)
    memcpy(now_lines[k], errors_buf[(errors_head - cur + k + ERRORS_MAX) % ERRORS_MAX], ERRORS_LEN);
  errors_n = errors_head = 0;
  auto push = [](const char *l) {
    memcpy(errors_buf[errors_head], l, ERRORS_LEN);
    errors_buf[errors_head][ERRORS_LEN - 1] = 0;
    errors_head = (errors_head + 1) % ERRORS_MAX;
    if (errors_n < ERRORS_MAX) errors_n++;
  };
  for (int k = 0; k < en; k++) push(s.err[k]);
  for (int k = 0; k < cur; k++) push(now_lines[k]);
  taskEXIT_CRITICAL(&errors_mux);
  charts_pending_ = s.epoch != 0 && s.n > 0;
}

// Time synced: restored charts + gap + points since the boot. gap_s = time
// between the save and now, minus the time already covered since the boot.
static inline void apply_charts(uint32_t now_epoch, uint32_t uptime_s) {
  if (!charts_pending_) return;
  charts_pending_ = false;
  const Saved &s = buf_;
  int32_t gap_s = (int32_t) (now_epoch - s.epoch) - (int32_t) uptime_s;
  if (gap_s < 0) gap_s = 0;
  if (now_epoch < s.epoch || gap_s + (int32_t) uptime_s > G_N * 5) return;   // too old: charts start empty
  // points taken since the boot
  EXT_RAM_BSS_ATTR static float t[G_N], c[G_N], d[G_N], r[G_N];
  EXT_RAM_BSS_ATTR static uint16_t p[G_SEC];
  int bn = g_n, bpn = g_pw_n;
  for (int k = 0; k < bn; k++) {
    t[k] = g_val(g_temp, k);
    c[k] = g_val(g_sp, k);
    d[k] = g_val(g_demand, k);
    r[k] = g_val(g_relay, k);
  }
  for (int k = 0; k < bpn; k++) p[k] = g_pw[(g_pw_head - bpn + k + G_SEC) % G_SEC];
  // rebuilt: saved, gap, since boot (the ring keeps the last G_N / G_SEC)
  g_n = g_head = 0;
  auto add = [](float tt, float cc, float dd, float rr) {
    g_temp[g_head] = tt;
    g_sp[g_head] = cc;
    g_demand[g_head] = dd;
    g_relay[g_head] = rr;
    g_head = (g_head + 1) % G_N;
    if (g_n < G_N) g_n++;
  };
  for (int k = 0; k < std::min((int) s.n, G_N); k++) add(s.temp[k], s.sp[k], s.demand[k], s.relay[k]);
  for (int k = 0; k < gap_s / 5; k++) add(NAN, NAN, NAN, 0.0f);
  for (int k = 0; k < bn; k++) add(t[k], c[k], d[k], r[k]);
  g_pw_n = g_pw_head = 0;
  auto addp = [](uint16_t w) {
    g_pw[g_pw_head] = w;
    g_pw_head = (g_pw_head + 1) % G_SEC;
    if (g_pw_n < G_SEC) g_pw_n++;
  };
  for (int k = 0; k < std::min((int) s.pw_n, G_SEC); k++) addp(s.pw[k]);
  for (int k = 0; k < gap_s && k < G_SEC; k++) addp(0);
  for (int k = 0; k < bpn; k++) addp(p[k]);
}

}  // namespace reboot_keep
