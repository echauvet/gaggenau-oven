// On-demand Bluetooth LE scan, listed on the Settings > Info page.
//
// The scan only runs when the SCAN button is pressed (10 s, see
// esp32_ble_tracker in four.yaml): no continuous scan, the radio stays
// free for Wi-Fi the rest of the time. Advertisements arrive in the main
// loop (ESPHome tracker), so no locking is needed here.
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <strings.h>
#include <vector>
#include "esp_attr.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"
#include "lvgl.h"
#include "i18n.h"

namespace ble_scan {

struct Device {
  char mac[18];        // "AA:BB:CC:DD:EE:FF"
  std::string name;    // empty until the device sends one (scan response)
  int rssi;            // last signal strength (dBm)
};

static const size_t MAX_DEVICES = 60;   // memory bound in a crowded area
static const size_t NAME_LEN_MAX = 22;      // fits the name column
static std::vector<Device> devices;
static bool running = false;
static uint32_t started_ms = 0;
static bool done_once = false;

// Diagnostic (diag_ui "adv", instrumentation): advertisements of one device,
// to decode its frames. Distinct payloads only, last ADV_LOG_N kept.
static char adv_watch_[18] = "";
static std::vector<std::string> adv_log_;
static uint32_t adv_n_ = 0;
static const size_t ADV_LOG_N = 8;
static inline void adv_capture(const char *mac, const std::string &payload) {
  if (!adv_watch_[0] || strcasecmp(mac, adv_watch_) != 0) return;
  adv_n_++;
  for (auto &l : adv_log_)
    if (l == payload) return;
  if (adv_log_.size() >= ADV_LOG_N) adv_log_.erase(adv_log_.begin());
  adv_log_.push_back(payload);
}

// New scan: list emptied
static inline void begin(uint32_t now_ms) {
  devices.clear();
  devices.reserve(16);
  running = true;
  started_ms = now_ms;
}
static inline void end() {
  running = false;
  done_once = true;
}

// One advertisement: device added or updated (a name, once seen, is kept)
static inline void add(const char *mac, const char *name, size_t name_len, int rssi) {
  if (!running) return;
  for (auto &d : devices) {
    if (strcmp(d.mac, mac) == 0) {
      d.rssi = rssi;
      if (d.name.empty() && name_len > 0) d.name.assign(name, std::min(name_len, NAME_LEN_MAX));
      return;
    }
  }
  if (devices.size() >= MAX_DEVICES) return;
  Device d;
  snprintf(d.mac, sizeof(d.mac), "%s", mac);
  d.name.assign(name, std::min(name_len, NAME_LEN_MAX));
  d.rssi = rssi;
  devices.push_back(d);
}

// Name drawable with the Inter fonts. Device names are UTF-8 and often padded:
//  - stops at the first zero byte (padding sent by some devices),
//  - keeps printable ASCII and valid 2-byte UTF-8 Latin letters (é, ü...,
//    U+00A0..U+00FF; the fonts have the French ones),
//  - drops control characters and other sequences (one '?' per character,
//    not per byte), trims trailing spaces.
static inline std::string clean(const std::string &s) {
  std::string o;
  const unsigned char *p = (const unsigned char *) s.data();
  size_t n = s.size(), i = 0;
  while (i < n && p[i] != 0) {
    unsigned char c = p[i];
    if (c >= 32 && c <= 126) {
      o += (char) c;
      i++;
    } else if (c == 0xC2 || c == 0xC3) {   // U+0080..U+00FF
      if (i + 1 < n && (p[i + 1] & 0xC0) == 0x80 && !(c == 0xC2 && p[i + 1] < 0xA0)) {
        o += (char) c;
        o += (char) p[i + 1];
      }
      i += 2;
    } else if (c < 32 || c == 127) {
      i++;   // control character: dropped
    } else {
      // other UTF-8 sequence (or invalid byte): skipped as a whole, one '?'
      size_t len = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
      o += '?';
      i += len;
    }
  }
  while (!o.empty() && o.back() == ' ') o.pop_back();
  return o;
}

// Three columns (name, signal, address), named devices only, strongest first;
// plus the status line. Returns the number of listed rows.
static inline int columns(std::string &names, std::string &rssi, std::string &macs, char *status, size_t n,
                          uint32_t now_ms, uint32_t duration_ms) {
  std::vector<const Device *> named;
  for (auto &d : devices)
    if (!d.name.empty()) named.push_back(&d);
  std::sort(named.begin(), named.end(), [](const Device *a, const Device *b) { return a->rssi > b->rssi; });
  names.clear();
  rssi.clear();
  macs.clear();
  char b[16];
  for (size_t i = 0; i < named.size(); i++) {
    if (i) {
      names += '\n';
      rssi += '\n';
      macs += '\n';
    }
    names += clean(named[i]->name);
    snprintf(b, sizeof(b), "%d dBm", named[i]->rssi);
    rssi += b;
    macs += named[i]->mac;
  }
  int unnamed = (int) (devices.size() - named.size());
  (void) duration_ms;   // continuous scan: elapsed time shown
  if (running) {
    int elapsed = (int) ((now_ms - started_ms) / 1000);
    snprintf(status, n, tr(S_FMT_BLE_RUNNING), elapsed, (int) devices.size());
  } else if (done_once) {
    snprintf(status, n, tr(S_FMT_BLE_DONE), (int) devices.size(), (int) named.size(), unnamed);
  } else {
    snprintf(status, n, "%s", tr(S_BLE_IDLE));
  }
  if (named.empty() && done_once && !running) names = tr(S_BLE_NONE);
  return (int) named.size();
}

// All devices for the list of the probe page: named ones first, then the
// unnamed ones, each in discovery order. A stable order, so rows do not move
// under the finger when the signal changes (only once, when a name arrives).
static inline std::vector<const Device *> device_list() {
  std::vector<const Device *> v;
  for (auto &d : devices)
    if (!d.name.empty()) v.push_back(&d);   // named devices only (user's choice)
  return v;
}

}  // namespace ble_scan

// =============================================================================
// Passive BLE sensors: decoding of the standard formats sent in the
// ADVERTISEMENTS (no connection): thermometers / hygrometers such as the
// Xiaomi LYWSD03MMC with the pvvx or ATC firmware, BTHome devices, and
// unencrypted Xiaomi MiBeacon frames. The format is recognised from the
// service data UUID and its length / structure, never from the device name
// (several devices can have the same name: the MAC is what identifies one).
//   0x181C  BTHome v1, unencrypted: objects [ctrl][id][data], ctrl = format
//           (bits 7-5: 0 uint, 1 sint, 2 float) | length of id + data
//   0xFCD2  BTHome v2: [device info][id][data]..., size of data by id
//   0x181A  pvvx custom (15 bytes, LE) or ATC1441 (13 bytes, BE)
//   0xFE95  Xiaomi MiBeacon, unencrypted objects only
// First seen (2026-12-03): "Cellier", A4:C1:38:32:3A:CC (LYWSD03MMC, pvvx
// firmware, BTHome v1): 02 00 D1 | 23 02 87 06 | 03 03 F5 16 | 02 01 24
//   = packet D1, 16.71 °C, 58.77 %, battery 36 %; one new packet a minute.
// =============================================================================
namespace ble_adv {

struct Reading {
  float temp = NAN;     // °C
  float hum = NAN;      // % (air humidity)
  float moist = NAN;    // % (soil moisture: plant sensors, Flower Care)
  float bat = NAN;      // % (as sent)
  float temp2 = NAN;    // °C, second channel (multi-probe BBQ thermometers)
  int caps = -1;        // ble_probe::Caps of the values (-1: from hum / moist)
  int packet = -1;      // packet counter when sent (new measurement)
  const char *fmt = "";
};

static inline uint32_t le_(const uint8_t *d, int n) {
  uint32_t v = 0;
  for (int i = n - 1; i >= 0; i--) v = (v << 8) | d[i];
  return v;
}
static inline int32_t sle_(const uint8_t *d, int n) {
  uint32_t v = le_(d, n);
  if (n < 4 && (v & (1u << (n * 8 - 1)))) v |= ~0u << (n * 8);
  return (int32_t) v;
}

// One BTHome object (same ids in v1 and v2): what this oven uses
static inline void bthome_obj_(uint8_t id, const uint8_t *d, int n, bool sgn, Reading &r) {
  int32_t v = sgn ? sle_(d, n) : (int32_t) le_(d, n);
  switch (id) {
    case 0x00: r.packet = v; break;
    case 0x01: r.bat = (float) v; break;
    case 0x02: r.temp = sle_(d, n) * 0.01f; break;
    case 0x45: r.temp = sle_(d, n) * 0.1f; break;
    case 0x03: r.hum = v * 0.01f; break;
    case 0x2E: r.hum = (float) v; break;
    default: break;
  }
}

// BTHome v2 data size of an object id (0 = unknown: the rest cannot be read)
static inline int bthome2_size_(uint8_t id) {
  switch (id) {
    case 0x00: case 0x01: case 0x09: case 0x0F: case 0x10: case 0x11: case 0x15: case 0x16:
    case 0x17: case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E:
    case 0x1F: case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26:
    case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E:
    case 0x2F: case 0x3A: case 0x46: case 0x57: case 0x58: case 0x59: case 0x60:
      return 1;
    case 0x02: case 0x03: case 0x06: case 0x07: case 0x08: case 0x0C: case 0x0D: case 0x0E:
    case 0x12: case 0x13: case 0x14: case 0x3D: case 0x3F: case 0x40: case 0x41: case 0x43:
    case 0x44: case 0x45: case 0x47: case 0x48: case 0x51: case 0x52: case 0x56: case 0x5E: case 0x61:
      return 2;
    case 0x04: case 0x05: case 0x0A: case 0x0B: case 0x42: case 0x49: case 0x4A:
      return 3;
    case 0x3E: case 0x4B: case 0x4C: case 0x4D: case 0x4E: case 0x4F: case 0x50: case 0x55:
      return 4;
    default:
      return 0;
  }
}

// Service data (16-bit UUID) -> reading. false = not a known sensor frame
// (or encrypted, or nothing useful in it).
static inline bool decode(uint16_t uuid, const uint8_t *d, size_t n, Reading &r) {
  r = Reading{};
  if (uuid == 0x181C) {                       // BTHome v1, unencrypted
    size_t i = 0;
    while (i < n) {
      uint8_t ctrl = d[i];
      int len = ctrl & 0x1F, fmt = ctrl >> 5;  // len = id + data
      if (len < 2 || i + 1 + len > n) break;
      bthome_obj_(d[i + 1], d + i + 2, len - 1, fmt == 1, r);
      i += 1 + len;
    }
    r.fmt = "BTHome v1";
  } else if (uuid == 0xFCD2 && n >= 1) {      // BTHome v2
    if (d[0] & 0x01) return false;            // encrypted
    size_t i = 1;
    while (i < n) {
      uint8_t id = d[i];
      int sz = bthome2_size_(id);
      if (sz == 0 || i + 1 + sz > n) break;
      bool sgn = id == 0x02 || id == 0x45 || id == 0x08 || id == 0x3F || id == 0x57 || id == 0x58;
      bthome_obj_(id, d + i + 1, sz, sgn, r);
      i += 1 + sz;
    }
    r.fmt = "BTHome v2";
  } else if (uuid == 0x181A && n == 15) {     // pvvx custom
    r.temp = sle_(d + 6, 2) * 0.01f;
    r.hum = le_(d + 8, 2) * 0.01f;
    r.bat = d[12];
    r.packet = d[13];
    r.fmt = "pvvx";
  } else if (uuid == 0x181A && n == 13) {     // ATC1441 (big-endian)
    r.temp = (int16_t) ((d[6] << 8) | d[7]) * 0.1f;
    r.hum = d[8];
    r.bat = d[9];
    r.packet = d[12];
    r.fmt = "ATC1441";
  } else if (uuid == 0xFE95 && n >= 5) {      // Xiaomi MiBeacon
    uint16_t fc = d[0] | (d[1] << 8);
    if (fc & 0x0008) return false;            // encrypted
    if (!(fc & 0x0040)) return false;         // no object
    size_t i = 5;                             // frame control, product id, counter
    r.packet = d[4];
    if (fc & 0x0010) i += 6;                  // MAC included
    if (fc & 0x0020) {                        // capability (+ I/O capability)
      if (i >= n) return false;
      uint8_t cap = d[i++];
      if (cap & 0x20) i += 2;
    }
    while (i + 3 <= n) {
      uint16_t type = d[i] | (d[i + 1] << 8);
      uint8_t len = d[i + 2];
      const uint8_t *v = d + i + 3;
      if (i + 3 + len > n) break;
      if (type == 0x1004 && len == 2) r.temp = sle_(v, 2) * 0.1f;
      else if (type == 0x1006 && len == 2) r.hum = le_(v, 2) * 0.1f;
      else if (type == 0x1008 && len >= 1) r.moist = v[0];   // soil moisture
      else if (type == 0x100A && len >= 1) r.bat = v[0];
      else if (type == 0x100D && len == 4) { r.temp = sle_(v, 2) * 0.1f; r.hum = le_(v + 2, 2) * 0.1f; }
      i += 3 + len;
    }
    r.fmt = "MiBeacon";
  } else {
    return false;
  }
  // Plausible values only (a misread frame must not show nonsense)
  if (!std::isnan(r.temp) && (r.temp < -60.0f || r.temp > 150.0f)) r.temp = NAN;
  if (!std::isnan(r.hum) && (r.hum < 0.0f || r.hum > 100.0f)) r.hum = NAN;
  if (!std::isnan(r.bat) && (r.bat < 0.0f || r.bat > 100.0f)) r.bat = NAN;
  if (!std::isnan(r.moist) && (r.moist < 0.0f || r.moist > 100.0f)) r.moist = NAN;
  return !std::isnan(r.temp) || !std::isnan(r.hum) || !std::isnan(r.moist);
}

// Manufacturer data (company id + data) -> reading, for the BBQ thermometers
// that broadcast their probes. mac = device address (MSB first).
//   0x0000  iBBQ (Inkbird IBT-2X / 4XS / 6XS and clones): data = MAC (6 bytes,
//           either order) + one int16 LE per probe in 1/10 °C, 0xFFF6 /
//           0xFFFF = probe unplugged. Recognised only if the MAC matches.
//   0x09C7  Combustion Inc. predictive thermometer (published spec): product
//           type, serial (4), 8 thermistors packed in 13 bits LE (13 bytes),
//           T = raw * 0.05 - 20 °C; T1 = tip, T8 = handle (ambient).
static inline bool decode_mfr(uint16_t company, const uint8_t *d, size_t n, uint64_t mac, Reading &r) {
  r = Reading{};
  if (company == 0x0000 && n >= 8 && n <= 6 + 12 && (n - 6) % 2 == 0) {
    bool fwd = true, rev = true;
    for (int i = 0; i < 6; i++) {
      uint8_t b = (mac >> (8 * (5 - i))) & 0xFF;
      if (d[i] != b) fwd = false;
      if (d[5 - i] != b) rev = false;
    }
    if (!fwd && !rev) return false;
    auto ch = [&](int k) -> float {
      if (6 + 2 * k + 1 >= (int) n) return NAN;
      uint16_t raw = d[6 + 2 * k] | (d[7 + 2 * k] << 8);
      if (raw == 0xFFF6 || raw == 0xFFFF) return NAN;   // probe unplugged
      return (int16_t) raw / 10.0f;
    };
    r.temp = ch(0);
    r.temp2 = ch(1);
    r.caps = 3;   // channel 1 / channel 2
    r.fmt = "iBBQ";
    return true;
  }
  if (company == 0x09C7 && n >= 18) {
    auto t = [&](int k) -> float {   // 13-bit value k of the packed field (bytes 5..17)
      int bit = k * 13;
      uint32_t w = d[5 + bit / 8] | (d[5 + bit / 8 + 1] << 8) | ((5 + bit / 8 + 2 < (int) n ? d[5 + bit / 8 + 2] : 0) << 16);
      uint32_t raw = (w >> (bit % 8)) & 0x1FFF;
      return raw * 0.05f - 20.0f;
    };
    r.temp = t(0);
    r.temp2 = t(7);
    r.caps = 0;   // tip / ambient
    r.fmt = "Combustion";
    return true;
  }
  return false;
}

}  // namespace ble_adv

// =============================================================================
// Bluetooth cooking probes (K1-BTS, Shenzhen Kuki Elect), "Sonde Bluetooth" page.
// Up to 3 probes at once (N_PROBES slots: several dishes in the pulsed hot
// air): one ble_client per slot in four.yaml (probe_client, probe_client2).
//
// The probe sends nothing in its advertisements: the oven CONNECTS to it
// (ble_client in four.yaml) and reads / subscribes to the characteristic
// 0xFFF1 of service 0xFFF0. Value seen (20 bytes, probe at room temperature):
//     D5 00 E4 00 EF 00 00 ...  ->  213, 228, 239  ->  21.3 / 22.8 / 23.9 °C
// i.e. 16-bit little-endian integers in tenths of a degree, one per sensor.
// Checked by warming the probe and live readings (2026-11-30):
//   tip in the mouth                -> 34.7 / 28.4 / 23.7
//   handle end in the mouth         -> 21.2 / 32.0 / 23.8
// so temps[0] = tip (core), temps[1] = ambient (handle end). The probe has
// 2 sensors. Bytes 4-5 are not a temperature: a raw charge level of the
// probe, uint16 LE, 0x00-0xFF (unit unknown: NOT a voltage), bytes 6-19
// are always 0x00 (full spec, 2026-12-01). Charge % from the level through
// the measured discharge curve (battery_pct(), CHARGE_CURVE).
//
// Each slot's paired probe (address + name) is saved in flash. Only one
// connection per probe: the phone app cannot be connected at the same time.
// =============================================================================
namespace ble_probe {

static const int N_PROBES = 3;
// Flash key of a slot: slot 1 keeps the single-probe names ("oven_bleprobe_v1"),
// slots 2 and 3 get their number ("oven_bleprobe2_v1", "oven_bleprobe3_v1")
// Flash key of a DEVICE's results (battery history, charge state, kind): by
// its MAC, not by slot, so they follow the device ("oven_blelife_v3_A4C138323ACC")
static inline uint32_t mac_key_(const char *stem, const char *ver, uint64_t mac) {
  char k[48];
  snprintf(k, sizeof(k), "%s_%s_%012llX", stem, ver, (unsigned long long) mac);
  return esphome::fnv1_hash(k);
}
static inline uint32_t slot_key_(const char *stem, const char *ver, int i) {
  char k[40];
  if (i == 0) snprintf(k, sizeof(k), "%s_%s", stem, ver);
  else        snprintf(k, sizeof(k), "%s%d_%s", stem, i + 1, ver);
  return esphome::fnv1_hash(k);
}
static const uint32_t MAGIC = 0x4B314254;   // "K1BT": valid saved pairing
static const uint32_t GUARD = 0xB1E5AFE5;   // BLE start in progress (crash guard)
static const int N_TEMPS = 3;

struct Saved {
  uint32_t magic;
  uint64_t mac;      // MSB first, as ble_client expects (20:22:07:22:05:E1 -> 0x2022072205E1)
  char name[24];
};

// ---- Shared by both slots (one BLE stack) ---------------------------------
static bool monitoring = false;      // BLE on and continuous scan running
static bool guard_tripped = false;   // the previous BLE start crashed: no auto start
static int sel = 0;                  // slot shown on the probe page (0 / 1)
// A probe is "offline" only after this long without a value (Info page,
// global probe_timeout_s, 10 s - 5 min): short radio losses are ignored
static uint32_t timeout_s = 120;
static RTC_NOINIT_ATTR uint32_t boot_guard;

static inline uint32_t epoch_now() {
  time_t t = ::time(nullptr);
  return t > 1700000000 ? (uint32_t) t : 0;   // 0 = clock not set yet (no NTP)
}

static inline uint64_t mac_parse(const char *s) {
  uint64_t v = 0;
  for (int i = 0; i < 6; i++) {
    unsigned b = 0;
    if (sscanf(s + i * 3, "%2x", &b) != 1) return 0;
    v = (v << 8) | b;
  }
  return v;
}
static inline void mac_format(uint64_t v, char *out) {
  snprintf(out, 18, "%02X:%02X:%02X:%02X:%02X:%02X", (unsigned) (v >> 40) & 0xFF, (unsigned) (v >> 32) & 0xFF,
           (unsigned) (v >> 24) & 0xFF, (unsigned) (v >> 16) & 0xFF, (unsigned) (v >> 8) & 0xFF, (unsigned) v & 0xFF);
}

// ---- Battery life estimate ---------------------------------------------------
// The raw charge level moves in steps of 1, far coarser than the
// discharge, so a slope fitted on periodic samples stays flat for a long
// time. Instead, each NEW MINIMUM of the level (without its brief dips) is
// recorded with its time (connected time of the probe, act_s(): see below):
// the moment the level first reaches
// a lower step is precise, whatever the resolution. Going back up by 1-3
// (noise, temperature) is ignored; a rise of 4 or more means the probe was
// recharged: history restarts.
//
//   rate      = (% of first minimum - % of last minimum) / time between them
//               (% through CHARGE_CURVE, which is linear in time)
//   remaining = % of the last minimum / rate, minus the time already spent
//               on the current step
//
// First estimate at the first drop after the first value (slightly
// pessimistic: the step before it had started earlier); it gets better with
// each step. If the level stays longer than usual on a step, the rate is
// lowered accordingly (the probe is drawing less).
// History (up to 48 steps, 6 h of connected time) saved in flash at each
// new step ("oven_blelife_v3", slot 2 "oven_blelife2_v3"), so the estimate
// survives a reboot / update / power cut.
//
// Time base = CONNECTED TIME of the probe (act_s(): seconds with frames
// coming, counted per probe and saved), not the wall clock: while the oven
// is unpowered or the probe away, it is idle and barely discharges, so
// neither the % nor the remaining time must go down then. No NTP needed.
// ---- Charge curve -------------------------------------------------------------
// Measured on a full discharge, probe connected (2026-12-01 00:30 ->
// 2026-12-02 17:30, 41 h, curve of the user, upper envelope without the
// dips): raw level -> % of the TIME left. The level falls fast after a
// charge, very slowly for most of the time, then fast again before the
// probe stops (~0xC3): a straight line on the level was far from the time
// left. Linear interpolation between the points, highest level first.
struct ChargePoint { uint8_t level; uint8_t pct; };
static const ChargePoint CHARGE_CURVE[] = {
    {252, 100}, {240, 94}, {239, 87}, {235, 72}, {232, 57}, {231, 43}, {229, 28},
    {228, 22},  {223, 13}, {217, 7},  {209, 4},  {205, 2},  {195, 0},
};
static inline float pct_of_level(float lv) {
  const int n = sizeof(CHARGE_CURVE) / sizeof(CHARGE_CURVE[0]);
  if (lv >= CHARGE_CURVE[0].level) return 100.0f;
  if (lv <= CHARGE_CURVE[n - 1].level) return 0.0f;
  for (int i = 1; i < n; i++) {
    const ChargePoint &a = CHARGE_CURVE[i - 1], &b = CHARGE_CURVE[i];
    if (lv >= b.level)
      return b.pct + (a.pct - b.pct) * (lv - b.level) / (float) (a.level - b.level);
  }
  return 0.0f;
}

// Smoothing of the level, in 3 stages (the raw level jumps all the time):
//  1. Dips: the level drops by 10-40 for seconds to minutes (probe heated,
//     radio bursts) and comes back: not a loss of charge. Each minute keeps
//     only its HIGHEST reading (one-sided noise: the max is the true value).
//  2. Upper percentile of the last 10 minutes: the 3rd highest of the last
//     10 minute-maxima. A dip lasting up to 7 of those 10 minutes is ignored;
//     a real drop (~0.5 per hour) goes through within ~8 minutes.
//     -> level_peak (integer: history steps of the life estimate)
//  3. Dithering: near a step, the level flips between two values (231 /
//     232...), i.e. jumps of up to 15 % on the steep parts of the curve.
//     An exponential moving average (time constant 20 min, by the real time
//     between minutes) gives a fractional level in between: the % moves
//     smoothly. -> level_smooth (then pct_update_(): the % shown / sent)
//  A rise of 4 or more over the average for RISE_CONFIRM readings in a row
//  = recharged: all stages restart from the new value.
//  Nothing is published (screen, Home Assistant) before READY_FRAMES frames
//  (level_ready()): ~10-50 s after connecting or a recharge. Until the
//  10 minutes of stage 2 are filled, the average is the percentile of the
//  frames so far (max of each minute: dips already out); the % shown never
//  goes up and goes down slowly (pct_update_()), so an early value cannot
//  make it jump.
static const int PEAK_N = 10;
static const int READY_FRAMES = 10;   // frames received before a % is given
static const float SMOOTH_TAU_S = 1200.0f;
// Readings in a row 4 or more above the level: a recharge only once
// RISE_CONFIRM of them came (a single high reading is not one)
static const int RISE_CONFIRM = 10;

static const int LIFE_N = 48;
static const uint32_t LIFE_KEEP_S = 6 * 3600;   // history kept (connected time)
static const uint32_t LIFE_MAGIC = 0x4C494633;  // "LIF3"
struct LifeSaved {
  uint32_t magic;
  uint64_t mac;                 // probe the history belongs to
  uint16_t count;               // steps recorded (oldest first)
  uint16_t cv[LIFE_N];          // raw charge level of the step
  uint32_t t[LIFE_N];           // connected time (act_s()) when the step was first reached
};
EXT_RAM_BSS_ATTR static LifeSaved life_store_[N_PROBES];   // in PSRAM

// ---- Charge shown (% of the time left) ------------------------------------
// One raw step can be worth several % (240 -> 239 = 94 -> 87 %: the level
// stays there ~3 h), so the % of the level alone jumps by a whole step at
// once (and at each reboot, from the integer level). Instead, within a step
// the % goes down WITH TIME, as the curve does (it is linear in time):
//   from pct(step + 1), when the step was first reached (life history,
//   connected time, saved: same value after a reboot), at 100 % / CURVE_HOURS
//   of connected time,
//   never below pct(step) while the level stays on it.
// Then: never going up (except after a recharge: restart), and going down
// at most PCT_DROP_MAX per minute (a step reached sooner than expected
// glides instead of jumping). No history yet: % of the smoothed level.
static const float CURVE_HOURS = 41.0f;          // full discharge of CHARGE_CURVE
static const float PCT_DROP_MAX = 0.25f;         // % per minute (~6x the mean rate)
// Remaining time shown (life_smoothed()): only with LIFE_MIN_STEPS steps
// recorded (2 drops: a real slope); then it counts down with the connected
// time and
// moves toward each new estimate with a time constant of LIFE_TAU_S, so a
// new step does not make it jump.
static const int LIFE_MIN_STEPS = 3;
static const float LIFE_TAU_S = 1800.0f;

// ---- Charge state kept across restarts ---------------------------------------
// Per probe, identified by its MAC (names are not unique): connected time,
// % shown, remaining time and smoothed level, saved every 10 min and at
// shutdown (save_state(), "oven_blestate_v2" / "oven_blestate2_v2"). Taken
// back after a restart (update, power cut) if it is the same probe and the
// level has not risen (no recharge in between): the % and the remaining
// time go on from where they were (the probe was idle meanwhile).
static const uint32_t STATE_MAGIC = 0x53544132;   // "STA2"
struct StateSaved {
  uint32_t magic;
  uint64_t mac;
  uint32_t act;       // connected time (s)
  float pct;          // % shown (NAN: none yet)
  float life;         // remaining minutes shown (NAN: none)
  float level;        // smoothed raw level
};

// Battery icon (LVGL Montserrat symbols) for a charge in %
static inline const char *battery_icon(float p) {
  if (p >= 80.0f) return LV_SYMBOL_BATTERY_FULL;
  if (p >= 55.0f) return LV_SYMBOL_BATTERY_3;
  if (p >= 30.0f) return LV_SYMBOL_BATTERY_2;
  if (p >= 10.0f) return LV_SYMBOL_BATTERY_1;
  return LV_SYMBOL_BATTERY_EMPTY;
}

enum State : uint8_t { NONE, SEARCHING, CONNECTED, LOST };
// Kind of device in a slot, found by itself: K1 = cooking probe the oven
// connects to (0xFFF1 frames); ADV = passive sensor sending its values in
// its advertisements (ble_adv::decode: temperature, humidity, battery), no
// connection. Saved per slot with the MAC ("oven_blekind_v1" / "...2_v1").
enum Kind : uint8_t { K1 = 0, ADV = 1 };
// Meaning of the two values of a slot (captions, units): tip / ambient (K1,
// MEATER, Combustion), temperature / air humidity, temperature / soil
// moisture (plant sensor), channel 1 / channel 2 (multi-probe BBQ, iBBQ)
enum Caps : uint8_t { CAP_TIP_AMB = 0, CAP_TEMP_HUM = 1, CAP_TEMP_SOIL = 2, CAP_CH = 3 };
static const uint32_t KIND_MAGIC = 0x4B494E44;   // "KIND"
struct KindSaved {
  uint32_t magic;
  uint64_t mac;
  uint8_t kind;
};

// ---- One probe slot -----------------------------------------------------------
struct Probe {
  int idx = 0;                  // slot (0 / 1): flash keys, life history
  Kind kind = K1;               // K1 probe (connection) or passive sensor (ADV)
  const char *fmt = "";         // ADV: format recognised (BTHome v1...)
  uint8_t caps = CAP_TIP_AMB;   // meaning of the two values (Caps)
  bool pct_direct = false;      // battery sent as a % (not the K1 raw level)
  int adv_packet_ = -1;         // ADV: packet counter of the last measurement
  esphome::ESPPreferenceObject kind_pref;
  Saved saved{};
  bool paired = false;
  bool connected = false;
  bool was_connected = false;   // connected at least once since boot
  bool pair_changed = false;    // pairing changed from the page: to save / apply
  uint32_t last_seen_ms = 0;    // last advertisement of the probe
  uint32_t last_data_ms = 0;    // last value received (notify or read)
  int rssi = 0;
  float temps[N_TEMPS] = {NAN, NAN, NAN};   // [2] unused (see level)
  int level = -1;               // raw charge level (bytes 4-5), as received; -1 = none
  int level_peak = -1;          // the same without its dips (stage 2)
  // Out-of-range sensors: tip_range -1 = below ~0 °C, +1 = above ~99 °C,
  // 0 = valid; amb_floor = ambient at the 16 °C floor of its sensor
  int8_t tip_range = 0;
  float tip_last_ok = NAN;
  bool amb_floor = false;
  char raw[80] = "";            // hex of the last value (up to 26 bytes)
  bool raw_changed = false;
  // smoothing (stages 1-3) and charge shown
  int peak_hist_[PEAK_N] = {};
  int peak_n_ = 0;              // minute-maxima stored (up to PEAK_N)
  int peak_cur_ = -1;           // highest reading of the current minute
  uint32_t peak_t0_ = 0;        // start of the current minute
  float level_smooth = NAN;     // stage 3 output (fractional level)
  uint32_t smooth_ms_ = 0;      // last update of level_smooth
  float pct_out_ = NAN;         // the % shown / sent (pct_update_())
  uint32_t pct_ms_ = 0;
  int rise_n_ = 0;
  int frames_ = 0;              // frames since the first value / last recharge
  float life_out_ = NAN;        // remaining minutes shown (life_smoothed())
  uint32_t life_act_ = 0;       // act_s() at the last life_smoothed()
  uint32_t act_base_ = 0;       // connected time saved (s), act_ms_ = since boot
  uint32_t act_ms_ = 0;
  StateSaved st_{};             // saved charge state (restart), st_ok_ = not used yet
  bool st_ok_ = false;
  esphome::ESPPreferenceObject state_pref;
  esphome::ESPPreferenceObject pref, life_pref;

  LifeSaved &life() { return life_store_[idx]; }
  // Connected time of this probe (s): the time base of the charge estimate
  uint32_t act_s() const { return act_base_ + act_ms_ / 1000; }

  // Recent value (within timeout_s): values can be shown, probe online
  bool fresh() const { return last_data_ms && esphome::millis() - last_data_ms < timeout_s * 1000UL; }

  // Text of a value (i = 0 tip / temperature, 1 ambient / humidity): "21.8°",
  // "<0°", ">99°", "<16°", "58 %", "--" (no value). Glyphs exist in temp_60
  // and the txt fonts.
  void temp_text(int i, char *b, size_t n) const {
    if ((caps == CAP_TEMP_HUM || caps == CAP_TEMP_SOIL) && i == 1) { if (std::isnan(temps[1])) snprintf(b, n, "--"); else snprintf(b, n, "%.0f %%", temps[1]); }
    else if (i == 0 && tip_range < 0) snprintf(b, n, "<0°");
    else if (i == 0 && tip_range > 0)  snprintf(b, n, ">99°");
    else if (std::isnan(temps[i]))     snprintf(b, n, "--");
    else if (i == 1 && amb_floor)      snprintf(b, n, "<16°");
    else                               snprintf(b, n, "%.1f°", temps[i]);
  }

  int peak_percentile_() const {
    int s[PEAK_N];
    int n = peak_n_;
    for (int i = 0; i < n; i++) s[i] = peak_hist_[i];
    if (peak_cur_ >= 0) {   // the minute in progress counts too (fresh start)
      if (n == PEAK_N) n--;   // (the oldest is dropped below anyway)
      s[n++] = peak_cur_;
    }
    if (n == 0) return -1;
    std::sort(s, s + n, [](int a, int b) { return a > b; });
    int k = n >= 3 ? 2 : n - 1;   // 3rd highest (or the lowest of fewer)
    return s[k];
  }

  void level_restart_(int lv) {
    peak_n_ = 0;
    peak_cur_ = lv;
    peak_t0_ = esphome::millis();
    level_peak = lv;
    level_smooth = (float) lv;
    smooth_ms_ = peak_t0_;
    pct_out_ = NAN;   // recharged / first value: the % starts again
    frames_ = 1;
    life_out_ = NAN;
  }

  // The % is only given after READY_FRAMES frames since the first reading
  // (or the last recharge): a single frame may be a dip or a spike.
  bool level_ready() const { return frames_ >= READY_FRAMES && !std::isnan(level_smooth); }

  void level_filter_(int lv) {
    uint32_t now = esphome::millis();
    // Recharged (the probe went back to its charger): restart, once confirmed
    if (!std::isnan(level_smooth) && lv >= level_smooth + 4.0f && lv >= level_peak + 4) {
      if (++rise_n_ >= RISE_CONFIRM) {
        rise_n_ = 0;
        level_restart_(lv);
        return;
      }
    } else {
      rise_n_ = 0;
    }
    if (peak_cur_ < 0 && peak_n_ == 0) {   // first value
      level_restart_(lv);
      return;
    }
    if (now - peak_t0_ >= 60000) {   // minute over: its max into the history
      if (peak_n_ == PEAK_N) {
        for (int i = 1; i < PEAK_N; i++) peak_hist_[i - 1] = peak_hist_[i];
        peak_n_--;
      }
      peak_hist_[peak_n_++] = peak_cur_;
      peak_cur_ = -1;
      peak_t0_ = now;
    }
    if (lv > peak_cur_) peak_cur_ = lv;
    if (frames_ < READY_FRAMES) frames_++;
    level_peak = peak_percentile_();
    // Stage 3: moving average, weighted by the time since the last update
    float dt = (now - smooth_ms_) / 1000.0f;
    smooth_ms_ = now;
    float a = 1.0f - expf(-dt / SMOOTH_TAU_S);
    level_smooth += a * ((float) level_peak - level_smooth);
    // First 10 minutes (window filling up): the average is the percentile
    // itself, so it starts from the frames received, never from one early
    // dip or spike
    if (peak_n_ < PEAK_N) level_smooth = (float) level_peak;
  }

  void life_save() {
    life().magic = LIFE_MAGIC;
    life().mac = saved.mac;
    life_pref.save(&life());
  }
  void life_reset() { life().count = 0; }
  void life_drop_first() {
    LifeSaved &l = life();
    for (int i = 1; i < l.count; i++) {
      l.cv[i - 1] = l.cv[i];
      l.t[i - 1] = l.t[i];
    }
    l.count--;
  }

  // Each received level (filtered): records a new minimum (step) with its time
  void life_add(int lv) {
    uint32_t e = act_s();
    if (lv < 0) return;
    LifeSaved &l = life();
    uint16_t cv = (uint16_t) lv;
    if (l.count > 0) {
      uint16_t last = l.cv[l.count - 1];
      if (cv >= last + 4) {            // recharged: start again from this value
        life_reset();
      } else if (cv >= last) {
        return;                        // same step, or noise going back up
      }
    }
    if (l.count == LIFE_N) life_drop_first();
    l.cv[l.count] = cv;
    l.t[l.count] = e;
    l.count++;
    life_save();                       // a few times per hour at most
  }

  // Remaining minutes; -1 = not enough data yet (no drop seen)
  int life_minutes() {
    uint32_t e = act_s();
    if (level_peak < 0) return -1;
    LifeSaved &l = life();
    // Steps older than 6 h no longer describe the current consumption
    while (l.count > 2 && e - l.t[0] > LIFE_KEEP_S) life_drop_first();
    if (l.count < 2) return -1;
    int k = l.count - 1;
    // in % of the curve (time-linear), not in raw level
    double dv = pct_of_level(l.cv[0]) - pct_of_level(l.cv[k]);   // % lost
    double dt = (double) (l.t[k] - l.t[0]);          // seconds
    if (dv <= 0 || dt <= 0) return -1;
    double step = dt / k;                                  // mean time per step
    double since = (double) (e - l.t[k]);               // on the current step
    // Staying longer than usual on this step: slower discharge than measured
    if (since > step) dt = (double) (e - l.t[0]) - step;
    double rate = dv / dt;                                 // % per second
    double left = pct_of_level(l.cv[k]) / rate;          // from the last step
    left -= since < step ? since : step;                   // part of it already spent
    double m = left / 60.0;
    return m < 0 ? 0 : (m > 100000 ? 100000 : (int) m);
  }

  // Remaining minutes shown / sent: -1 = not enough history yet
  // ("Estimation..."), else the smoothed countdown (LIFE_TAU_S)
  int life_smoothed() {
    int m = life_minutes();
    uint32_t now = act_s();
    if (m < 0 || life().count < LIFE_MIN_STEPS) {
      life_out_ = NAN;
      return -1;
    }
    if (std::isnan(life_out_)) {
      life_out_ = (float) m;
    } else {
      float dt_s = (float) (now - life_act_);           // connected time only
      life_out_ -= dt_s / 60.0f;                       // the countdown runs
      life_out_ += (1.0f - expf(-dt_s / LIFE_TAU_S)) * ((float) m - life_out_);
      if (life_out_ < 0) life_out_ = 0;
    }
    life_act_ = now;
    return (int) (life_out_ + 0.5f);
  }

  // Charge state to flash (every 10 min and at shutdown, four.yaml)
  void save_state() {
    if (!paired) return;
    StateSaved s{STATE_MAGIC, saved.mac, act_s(), pct_out_, life_out_, level_smooth};
    if (std::isnan(pct_out_) && st_ok_) {   // nothing new yet: keep the saved values
      s.pct = st_.pct;
      s.life = st_.life;
      s.level = st_.level;
    }
    state_pref.save(&s);
  }

  float pct_estimate_() {
    uint32_t e = act_s();
    LifeSaved &l = life();
    if (l.count == 0) return pct_of_level(level_smooth);
    int cv = l.cv[l.count - 1];
    float top = pct_of_level((float) cv + 1.0f), bot = pct_of_level((float) cv);
    float since_h = (e - l.t[l.count - 1]) / 3600.0f;
    float p = top - since_h * (100.0f / CURVE_HOURS);
    return p < bot ? bot : (p > top ? top : p);
  }

  void pct_update_() {
    uint32_t now = esphome::millis();
    float p = pct_estimate_();
    if (std::isnan(pct_out_)) {
      pct_out_ = p;   // first value (after connecting / recharge)
      // Restart: carry on from the saved state (same probe, no recharge)
      if (st_ok_ && st_.mac == saved.mac && !std::isnan(st_.pct) && !(level_smooth >= st_.level + 4.0f)) {
        if (st_.pct < pct_out_) pct_out_ = st_.pct;
        if (!std::isnan(st_.life)) {
          life_out_ = st_.life;   // idle meanwhile: nothing spent
          life_act_ = act_s();
        }
      }
      st_ok_ = false;
    } else if (p < pct_out_) {
      float max_drop = PCT_DROP_MAX * (now - pct_ms_) / 60000.0f;
      pct_out_ = (pct_out_ - p > max_drop) ? pct_out_ - max_drop : p;
    }   // p > pct_out_: noise going back up, ignored
    pct_ms_ = now;
  }

  // Charge of the probe (% of the time left, CHARGE_CURVE), NAN if unknown or
  // fewer than PEAK_N minutes of readings (level_ready()), see pct_update_()
  // Until READY_FRAMES frames have come back, the last known % is given (same
  // probe, by MAC): the one of this session (probe back after a loss) or the
  // one saved before the restart (state "oven_blestate"), never "--" for a
  // probe already seen.
  float battery_pct() const {
    if (level_ready() || !std::isnan(pct_out_)) return pct_out_;
    if (st_ok_ && st_.mac == saved.mac && !std::isnan(st_.pct)) return st_.pct;
    return NAN;
  }

  // Online while connected (K1) or while values keep coming (both kinds):
  // lost only after timeout_s without any
  State state() const {
    if (!paired) return NONE;
    if ((kind == K1 && connected) || fresh()) return CONNECTED;
    return was_connected ? LOST : SEARCHING;
  }

  void set_kind(Kind k) {
    kind = k;
    KindSaved ks{KIND_MAGIC, saved.mac, (uint8_t) k};
    kind_pref.save(&ks);
  }

  // Boot: saved pairing of this slot and its battery history. Slot 1 keeps
  // the keys of the single-probe firmware (pairing and history kept).
  void load(int i) {
    idx = i;
    pref = esphome::global_preferences->make_preference<Saved>(
        slot_key_("oven_bleprobe", "v1", i), true);
    Saved s{};
    if (pref.load(&s) && s.magic == MAGIC && s.mac != 0) {
      saved = s;
      saved.name[sizeof(saved.name) - 1] = 0;
      paired = true;
    }
    if (paired) load_results_(true);
  }

  // Results of the paired device, stored under its MAC (mac_key_). Before
  // 1.1.105 they were stored per slot: taken over from there once (migrate).
  void bind_results_() {
    life_pref = esphome::global_preferences->make_preference<LifeSaved>(mac_key_("oven_blelife", "v3", saved.mac), true);
    state_pref = esphome::global_preferences->make_preference<StateSaved>(mac_key_("oven_blestate", "v2", saved.mac), true);
    kind_pref = esphome::global_preferences->make_preference<KindSaved>(mac_key_("oven_blekind", "v1", saved.mac), true);
  }
  void load_results_(bool migrate) {
    bind_results_();
    LifeSaved l{};
    bool ok = life_pref.load(&l) && l.magic == LIFE_MAGIC && l.mac == saved.mac && l.count <= LIFE_N;
    if (!ok && migrate) {
      auto old = esphome::global_preferences->make_preference<LifeSaved>(slot_key_("oven_blelife", "v3", idx), true);
      ok = old.load(&l) && l.magic == LIFE_MAGIC && l.mac == saved.mac && l.count <= LIFE_N;
      if (ok) life_pref.save(&l);
    }
    if (ok) life() = l;
    else life_reset();
    st_ok_ = state_pref.load(&st_) && st_.magic == STATE_MAGIC && st_.mac == saved.mac;
    if (!st_ok_ && migrate) {
      auto old = esphome::global_preferences->make_preference<StateSaved>(slot_key_("oven_blestate", "v2", idx), true);
      st_ok_ = old.load(&st_) && st_.magic == STATE_MAGIC && st_.mac == saved.mac;
      if (st_ok_) state_pref.save(&st_);
    }
    KindSaved ks{};
    bool kok = kind_pref.load(&ks) && ks.magic == KIND_MAGIC && ks.mac == saved.mac;
    if (!kok && migrate) {
      auto old = esphome::global_preferences->make_preference<KindSaved>(slot_key_("oven_blekind", "v1", idx), true);
      kok = old.load(&ks) && ks.magic == KIND_MAGIC && ks.mac == saved.mac;
      if (kok) kind_pref.save(&ks);
    }
    kind = (kok && ks.kind == ADV) ? ADV : K1;
    // Connected time goes on (never below the last recorded step)
    act_base_ = st_ok_ ? st_.act : 0;
    act_ms_ = 0;
    if (life().count > 0 && life().t[life().count - 1] > act_base_) act_base_ = life().t[life().count - 1];
  }
  // Results of the device leaving the slot (another one chosen, or forgotten):
  // erased from flash, nothing of it is kept
  void clear_results_() {
    if (saved.mac == 0) return;
    bind_results_();
    LifeSaved l{};
    StateSaved st{};
    KindSaved ks{};
    life_pref.save(&l);
    state_pref.save(&st);
    kind_pref.save(&ks);
  }

  void reset_runtime() {
    connected = was_connected = false;
    last_seen_ms = last_data_ms = 0;
    rssi = 0;
    for (auto &t : temps) t = NAN;
    tip_range = 0;
    tip_last_ok = NAN;
    amb_floor = false;
    level = level_peak = peak_cur_ = -1;
    peak_n_ = 0;
    rise_n_ = 0;
    frames_ = 0;
    life_out_ = NAN;
    level_smooth = NAN;
    pct_out_ = NAN;
    adv_packet_ = -1;
    pct_direct = false;
    raw[0] = 0;
    raw_changed = true;
  }

  // A device chosen for this slot. Same one again: its results are kept.
  // Another one: the old device's results are erased and the new one starts
  // from nothing (fresh results under its own MAC).
  void pair(const char *mac, const std::string &name) {
    uint64_t m = mac_parse(mac);
    bool same = paired && m == saved.mac;
    if (!same) clear_results_();
    saved.magic = MAGIC;
    saved.mac = m;
    snprintf(saved.name, sizeof(saved.name), "%s", name.c_str());
    paired = saved.mac != 0;
    pref.save(&saved);
    reset_runtime();
    if (same) {
      load_results_(false);
    } else {
      bind_results_();
      st_ok_ = false;
      act_base_ = act_ms_ = 0;   // new device: its own connected time
      kind = K1;                 // until its frames show a passive sensor
      fmt = "";
      life_reset();
      clear_results_();          // nothing left from an earlier pairing of it
    }
    pair_changed = true;
  }
  void forget() {
    clear_results_();
    saved = Saved{};
    paired = false;
    pref.save(&saved);
    reset_runtime();
    life_reset();
    kind = K1;
    pair_changed = true;
  }

  // Advertisement seen (scan): presence and signal of the paired probe
  void on_adv(const char *mac, int r) {
    if (!paired) return;
    char m[18];
    mac_format(saved.mac, m);
    if (strcasecmp(m, mac) != 0) return;
    last_seen_ms = esphome::millis();
    rssi = r;
  }

  // Passive sensor frame of this device (ble_adv::decode): first one turns
  // the slot into ADV (no connection: pair_changed, four.yaml disables its
  // client). Battery: the % sent dips when the coin cell sags during the
  // radio burst, so the same robust path as the K1 level is used on it
  // (max per minute, 3rd highest of 10, never up, slow drop), shown after
  // READY_FRAMES measurements.
  void on_sensor(const ble_adv::Reading &rd, const char *hex) {
    if (kind != ADV) {
      set_kind(ADV);
      reset_runtime();
      pair_changed = true;
    }
    adv_packet_ = rd.packet;
    on_reading(rd, hex);
  }

  // Values of any protocol (advertisement or GATT link, ble_link.h): two
  // values with their meaning, battery as a % if sent
  void on_reading(const ble_adv::Reading &rd, const char *hex) {
    fmt = rd.fmt;
    if (strcmp(hex, raw) != 0) {
      snprintf(raw, sizeof(raw), "%s", hex);
      raw_changed = true;
    }
    uint32_t now = esphome::millis();
    if (last_data_ms && now - last_data_ms < timeout_s * 1000UL) act_ms_ += now - last_data_ms;
    last_data_ms = now;
    was_connected = true;
    tip_range = 0;
    amb_floor = false;
    if (rd.caps >= 0) {   // both values given (unplugged channel = NAN)
      caps = (uint8_t) rd.caps;
      temps[0] = rd.temp;
      temps[1] = rd.temp2;
    } else {
      if (!std::isnan(rd.temp)) temps[0] = rd.temp;
      if (!std::isnan(rd.hum)) { temps[1] = rd.hum; caps = CAP_TEMP_HUM; }
      else if (!std::isnan(rd.moist)) { temps[1] = rd.moist; caps = CAP_TEMP_SOIL; }
      else if (caps == CAP_TIP_AMB) caps = CAP_TEMP_HUM;
    }
    // Every frame received counts as a battery reading (whatever the rate of
    // the device: a repeated measurement is still a reading of its battery)
    if (!std::isnan(rd.bat)) battery_pct_reading(rd.bat);
  }

  // Battery sent as a % (passive sensors, iBBQ, MEATER): robust path (max per
  // minute, 3rd highest of 10, never up, slow drop), shown after READY_FRAMES
  void battery_pct_reading(float bat) {
    pct_direct = true;
    uint32_t now = esphome::millis();
    int b = (int) (bat + 0.5f);
    level = b;
    level_filter_adv_(b);
    if (!level_ready()) return;
    float p = (float) level_peak;
    if (std::isnan(pct_out_)) {
      pct_out_ = p;
      if (st_ok_ && st_.mac == saved.mac && !std::isnan(st_.pct) && p < st_.pct + 20.0f && st_.pct < p) pct_out_ = st_.pct;
      st_ok_ = false;
    } else if (p < pct_out_) {
      float max_drop = PCT_DROP_MAX * (now - pct_ms_) / 60000.0f;
      pct_out_ = (pct_out_ - p > max_drop) ? pct_out_ - max_drop : p;
    }
    pct_ms_ = now;
  }

  void level_filter_adv_(int b) {
    // New battery: near full AND far above the level, 3 readings in a row
    // (the % sent by a coin-cell sensor swings by 30 points with the load)
    if (!std::isnan(level_smooth) && b >= 90 && b >= level_peak + 30) {
      if (++rise_n_ >= 3) {
        rise_n_ = 0;
        level_restart_(b);
        return;
      }
    } else {
      rise_n_ = 0;
    }
    if (peak_cur_ < 0 && peak_n_ == 0) {
      level_restart_(b);
      return;
    }
    uint32_t now = esphome::millis();
    if (now - peak_t0_ >= 60000) {
      if (peak_n_ == PEAK_N) {
        for (int i = 1; i < PEAK_N; i++) peak_hist_[i - 1] = peak_hist_[i];
        peak_n_--;
      }
      peak_hist_[peak_n_++] = peak_cur_;
      peak_cur_ = -1;
      peak_t0_ = now;
    }
    if (b > peak_cur_) peak_cur_ = b;
    if (frames_ < READY_FRAMES) frames_++;
    level_peak = peak_percentile_();
    level_smooth = (float) level_peak;
  }

  // Value of 0xFFF1 (notification or read): raw hex + decoded temperatures
  void on_data(const uint8_t *d, size_t n) {
    if (n < 4) return;   // empty / short read: ignored (seen right after connecting)
    caps = CAP_TIP_AMB;
    pct_direct = false;
    fmt = "K1";
    // Bytes in hex, without the trailing 0x00 padding (bytes 6-19 are always
    // 0x00): stops after the last non-zero byte, but keeps at least 6 bytes
    size_t used = n;
    while (used > 6 && d[used - 1] == 0x00) used--;
    char h[sizeof(raw)];
    size_t k = 0;
    for (size_t i = 0; i < used && k + 4 < sizeof(h); i++) k += snprintf(h + k, sizeof(h) - k, i ? " %02X" : "%02X", d[i]);
    h[k] = 0;
    if (strcmp(h, raw) != 0) {
      snprintf(raw, sizeof(raw), "%s", h);
      raw_changed = true;
    }
    // Bytes 0-1 tip, 2-3 ambient: int16 LE in 1/10 °C
    int16_t tip = (int16_t) (d[0] | (d[1] << 8));
    int16_t amb = (int16_t) (d[2] | (d[3] << 8));
    // Tip: 995 (99.5 °C, E3 03) is the probe firmware's "out of range" code,
    // sent when the NTC thermistor's ADC saturates: below about -0.5 °C (seen
    // flipping between FB FF = -0.5 °C and E3 03 near 0 °C), but also above
    // ~99 °C (soldering iron test). Not a temperature: the value is dropped and
    // the side is guessed from the last valid reading (> 50 °C = too hot).
    if (tip >= 990) {
      tip_range = (!std::isnan(tip_last_ok) && tip_last_ok > 50.0f) ? 1 : -1;
      temps[0] = NAN;
    } else {
      tip_range = 0;
      temps[0] = tip / 10.0f;
      tip_last_ok = temps[0];
    }
    // Ambient (ceramic end): 16.0 °C and below = floor of the sensor
    temps[1] = amb / 10.0f;
    amb_floor = amb <= 160;
    // Bytes 4-5: raw charge level, uint16 LE
    if (n >= 6) {
      level = (uint16_t) (d[4] | (d[5] << 8));
      level_filter_(level);
      if (level_ready()) {
        life_add(level_peak);   // no step from a single frame
        pct_update_();
      }
    }
    uint32_t now = esphome::millis();
    if (last_data_ms && now - last_data_ms < timeout_s * 1000UL) act_ms_ += now - last_data_ms;
    last_data_ms = now;
  }
};

static Probe P[N_PROBES];
// Slot shown on each row under the gauge (main screen): tap -> that slot
static int main_row_slot[2] = {0, 1};

// ---- Both slots -------------------------------------------------------------
static inline void load() {
  for (int i = 0; i < N_PROBES; i++) P[i].load(i);
  guard_tripped = boot_guard == GUARD;
  boot_guard = 0;
}
static inline void guard_set() { boot_guard = GUARD; }
static inline void guard_clear() { boot_guard = 0; }
static inline void save_states() {
  for (auto &p : P) p.save_state();
}
static inline bool any_paired() {
  for (auto &p : P) if (p.paired) return true;
  return false;
}
static inline bool any_connected() {
  for (auto &p : P) if (p.connected) return true;
  return false;
}
static inline void on_adv(const char *mac, int r) {
  for (auto &p : P) p.on_adv(mac, r);
}
// Service data of an advertisement: a paired device sending a known sensor
// format feeds its slot (true if it did)
static inline bool on_service_data(const char *mac, uint16_t uuid, const uint8_t *d, size_t n) {
  int s = -1;
  for (int i = 0; i < N_PROBES; i++) {
    if (!P[i].paired) continue;
    char m[18];
    mac_format(P[i].saved.mac, m);
    if (strcasecmp(m, mac) == 0) s = i;
  }
  if (s < 0) return false;
  ble_adv::Reading rd;
  if (!ble_adv::decode(uuid, d, n, rd)) return false;
  char hex[80];
  size_t k = snprintf(hex, sizeof(hex), "%04X:", uuid);
  for (size_t i = 0; i < n && k + 4 < sizeof(hex); i++) k += snprintf(hex + k, sizeof(hex) - k, " %02X", d[i]);
  P[s].on_sensor(rd, hex);
  return true;
}
// Manufacturer data of an advertisement (BBQ thermometers broadcasting
// their probes: iBBQ, Combustion)
static inline bool on_manufacturer_data(const char *mac, uint16_t company, const uint8_t *d, size_t n) {
  for (int i = 0; i < N_PROBES; i++) {
    if (!P[i].paired) continue;
    char m[18];
    mac_format(P[i].saved.mac, m);
    if (strcasecmp(m, mac) != 0) continue;
    ble_adv::Reading rd;
    if (!ble_adv::decode_mfr(company, d, n, P[i].saved.mac, rd)) return false;
    char hex[80];
    size_t k = snprintf(hex, sizeof(hex), "MD %04X:", company);
    for (size_t j = 0; j < n && k + 4 < sizeof(hex); j++) k += snprintf(hex + k, sizeof(hex) - k, " %02X", d[j]);
    P[i].on_sensor(rd, hex);
    return true;
  }
  return false;
}
// Slot's BLE client must connect (K1 probe paired)
static inline bool wants_client(int i) { return P[i].paired && P[i].kind == K1; }
// Slot holding this address, -1 if none
static inline int slot_of(const char *mac) {
  for (int i = 0; i < N_PROBES; i++) {
    if (!P[i].paired) continue;
    char m[18];
    mac_format(P[i].saved.mac, m);
    if (strcasecmp(m, mac) == 0) return i;
  }
  return -1;
}
// Top-bar icon: the best state of both slots
static inline State best_state() {
  auto rank = [](State s) { return s == CONNECTED ? 3 : (s == LOST ? 2 : (s == SEARCHING ? 1 : 0)); };
  State best = NONE;
  for (auto &p : P) if (rank(p.state()) > rank(best)) best = p.state();
  return best;
}

// ---- Device list (scan results panel), built in C++ --------------------------
// Scrolling list with one large (finger-sized) row per named device, created
// as devices are found. Tapping a row pairs the device to the slot shown on
// the page (sel) and closes the panel (which also stops the scan, see
// four.yaml). A probe already in the other slot cannot be taken.
static lv_obj_t *panel_ = nullptr, *list_ = nullptr;
static const lv_font_t *name_font_ = nullptr, *info_font_ = nullptr;
static int row_h_ = 46;
struct Row {
  lv_obj_t *btn, *name, *info;
  char mac[18];
  std::string dev_name;
};
static std::vector<Row> rows;

static void row_clicked(lv_event_t *e) {
  size_t i = (size_t) (intptr_t) lv_event_get_user_data(e);
  if (i >= rows.size() || rows[i].mac[0] == 0) return;
  int s = slot_of(rows[i].mac);
  if (s >= 0 && s != sel) return;   // already the other slot's probe
  P[sel].pair(rows[i].mac, rows[i].dev_name);
  if (panel_ != nullptr) lv_obj_add_flag(panel_, LV_OBJ_FLAG_HIDDEN);   // back to the probe page
}

// Scrolling area (x, y, w, h) inside the results panel
static inline void rows_build(lv_obj_t *panel, int x, int y, int w, int h, int row_h, int gap,
                              const lv_font_t *name_font, const lv_font_t *info_font) {
  panel_ = panel;
  name_font_ = name_font;
  info_font_ = info_font;
  row_h_ = row_h;
  list_ = lv_obj_create(panel);
  lv_obj_remove_style_all(list_);
  lv_obj_set_pos(list_, x, y);
  lv_obj_set_size(list_, w, h);
  lv_obj_set_flex_flow(list_, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(list_, gap, LV_PART_MAIN);
  lv_obj_set_scroll_dir(list_, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(list_, LV_SCROLLBAR_MODE_AUTO);
  rows.reserve(16);
}

static inline Row &row_add() {
  size_t i = rows.size();
  Row r{};
  r.btn = lv_button_create(list_);
  lv_obj_set_size(r.btn, lv_pct(100), row_h_);
  lv_obj_set_style_radius(r.btn, 12, LV_PART_MAIN);
  lv_obj_set_style_bg_color(r.btn, lv_color_hex(0x1E222B), LV_PART_MAIN);
  lv_obj_set_style_bg_color(r.btn, lv_color_hex(0x2A2F3A), LV_STATE_PRESSED);
  lv_obj_set_style_shadow_width(r.btn, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(r.btn, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(r.btn, 0, LV_PART_MAIN);
  lv_obj_add_flag(r.btn, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
  lv_obj_add_event_cb(r.btn, row_clicked, LV_EVENT_CLICKED, (void *) (intptr_t) i);
  r.name = lv_label_create(r.btn);
  lv_obj_set_style_text_font(r.name, name_font_, LV_PART_MAIN);
  lv_obj_set_style_text_color(r.name, lv_color_hex(0xE8EAF0), LV_PART_MAIN);
  lv_obj_align(r.name, LV_ALIGN_LEFT_MID, 16, 0);
  r.info = lv_label_create(r.btn);
  lv_obj_set_style_text_font(r.info, info_font_, LV_PART_MAIN);
  lv_obj_set_style_text_color(r.info, lv_color_hex(0x7D8391), LV_PART_MAIN);
  lv_obj_align(r.info, LV_ALIGN_RIGHT_MID, -16, 0);
  lv_label_set_text(r.name, "");
  lv_label_set_text(r.info, "");
  rows.push_back(r);
  return rows.back();
}

// Fills the list from the scan (all devices, unnamed ones in gray); the probe
// of the slot shown in the accent color, the other slot's probe tagged
// "Sonde 2" and dimmed. Rows beyond the current list are hidden, never deleted.
static inline void rows_update(uint32_t accent) {
  if (list_ == nullptr) return;
  auto v = ble_scan::device_list();
  while (rows.size() < v.size()) row_add();
  for (size_t i = 0; i < rows.size(); i++) {
    Row &r = rows[i];
    if (i < v.size()) {
      const ble_scan::Device *d = v[i];
      bool named = !d->name.empty();
      std::string nm = named ? ble_scan::clean(d->name) : std::string(tr(S_BLE_UNNAMED));
      int s = slot_of(d->mac);
      char info[64], tag[24] = "";
      if (s >= 0) snprintf(tag, sizeof(tag), tr(S_FMT_BLE_IN_SLOT), s + 1);
      snprintf(info, sizeof(info), "%s%s%d dBm   %s", tag, tag[0] ? "   " : "", d->rssi, d->mac);
      if (strcmp(lv_label_get_text(r.name), nm.c_str()) != 0) lv_label_set_text(r.name, nm.c_str());
      if (strcmp(lv_label_get_text(r.info), info) != 0) lv_label_set_text(r.info, info);
      uint32_t c = s == sel ? accent : (s >= 0 ? 0x5A606C : (named ? 0xE8EAF0 : 0x7D8391));
      lv_obj_set_style_text_color(r.name, lv_color_hex(c), LV_PART_MAIN);
      snprintf(r.mac, sizeof(r.mac), "%s", d->mac);
      r.dev_name = d->name;
      lv_obj_remove_flag(r.btn, LV_OBJ_FLAG_HIDDEN);
    } else {
      r.mac[0] = 0;
      lv_obj_add_flag(r.btn, LV_OBJ_FLAG_HIDDEN);
    }
  }
}

}  // namespace ble_probe
