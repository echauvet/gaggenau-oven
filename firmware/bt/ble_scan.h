// Bluetooth LE devices: on-request scan (ble_scan), passive sensor decoding
// (ble_adv), temperature learning of unknown devices (ble_learn) and the
// paired devices of the oven's slots (ble_probe). The connected-device
// protocols are in ble_link.h.
//
// The device scan only runs on request (SCAN button of the probe page, until
// the results panel is closed: scripts ble_scan_start / ble_scan_finish in
// four.yaml); the rest of the time only a passive listening for the paired
// devices runs. Advertisements and GATT events are handled in the main loop
// (ESPHome tracker and BLE client queues), like the LVGL objects created
// here, so no locking is needed.
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <strings.h>
#include <vector>
#include <functional>
#include "esp_attr.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"
#include "lvgl.h"
#include "anim_step.h"   // label_set()
#include "i18n.h"
#include "instrumentation.h"   // FW_INSTRUMENTED
#include "oui.h"               // manufacturer from the MAC address

namespace ble_scan {

struct Device {
  char mac[18];        // "AA:BB:CC:DD:EE:FF"
  std::string name;    // empty until the device sends one (scan response)
  int rssi;            // last signal strength (dBm), NOT_HEARD until heard
  bool later = false;  // proposed earlier, left without an answer (ble_probe::later_*)
};
static const int NOT_HEARD = -1000;   // rssi of a listed device not heard yet

static const size_t MAX_DEVICES = 60;    // memory bound in a crowded area
static const size_t NAME_LEN_MAX = 22;   // fits the name column
static std::vector<Device> devices;
static bool running = false;
static uint32_t started_ms = 0;
static bool done_once = false;

#if FW_INSTRUMENTED
// Diagnostic (diag_ui "adv", instrumentation): advertisements of one device,
// to decode its frames. Distinct payloads only, last ADV_LOG_N kept.
static char adv_watch_[18] = "";
static std::vector<std::string> adv_log_;
static uint32_t adv_n_ = 0;
static const size_t ADV_LOG_N = 8;
// Cost of the advertisement handling in the main loop (on_ble_advertise of
// four.yaml): count, total and longest time; read and reset by diag_ui "ble"
struct AdvCost {
  uint32_t n = 0, n_slot = 0, n_disc = 0;   // all, of paired devices, examined for discovery
  int64_t us = 0;                           // total time (us)
  int32_t us_max = 0;                       // longest single advertisement (us)
  uint32_t since_ms = 0;                    // start of the counting window
};
static AdvCost adv_cost_;
static inline void adv_cost_add(int64_t us, bool slot, bool disc) {
  adv_cost_.n++;
  adv_cost_.n_slot += slot;
  adv_cost_.n_disc += disc;
  adv_cost_.us += us;
  if (us > adv_cost_.us_max) adv_cost_.us_max = (int32_t) us;
}
static inline void adv_capture(const char *mac, const std::string &payload) {
  if (!adv_watch_[0] || strcasecmp(mac, adv_watch_) != 0) return;
  adv_n_++;
  for (auto &l : adv_log_)
    if (l == payload) return;
  if (adv_log_.size() >= ADV_LOG_N) adv_log_.erase(adv_log_.begin());
  adv_log_.push_back(payload);
}
#endif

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

// Device proposed earlier and left without an answer: listed at the top of a
// new scan (begin() then this), even before it is heard
static inline void add_later(const char *mac, const char *name) {
  for (auto &d : devices)
    if (strcmp(d.mac, mac) == 0) return;
  Device d;
  snprintf(d.mac, sizeof(d.mac), "%s", mac);
  d.name.assign(name, std::min(strlen(name), NAME_LEN_MAX));
  d.rssi = NOT_HEARD;
  d.later = true;
  devices.push_back(d);
}
static inline int heard_count() {
  int n = 0;
  for (auto &d : devices) n += d.rssi != NOT_HEARD;
  return n;
}

// One advertisement: device added (with the first name seen) or its signal
// updated. Devices without a name are not listed (user's choice).
static inline void add(const char *mac, const char *name, size_t name_len, int rssi) {
  if (!running) return;
  for (auto &d : devices) {
    if (strcmp(d.mac, mac) == 0) {
      d.rssi = rssi;
      return;
    }
  }
  if (name_len == 0) return;
  if (devices.size() >= MAX_DEVICES) return;
  Device d;
  snprintf(d.mac, sizeof(d.mac), "%s", mac);
  d.name.assign(name, std::min(name_len, NAME_LEN_MAX));
  d.rssi = rssi;
  devices.push_back(d);
}

// Name drawable with the Inter fonts of the screen. Device names are UTF-8 and often padded:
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

// Status line of the scan (probe page): running time and devices heard, or
// the result of the last scan
static inline void status_line(char *status, size_t n, uint32_t now_ms) {
  int named = 0;
  for (auto &d : devices) named += !d.name.empty();
  int unnamed = (int) devices.size() - named;
  int heard = heard_count();   // devices proposed earlier but not heard: not counted
  if (running) {
    int elapsed = (int) ((now_ms - started_ms) / 1000);
    snprintf(status, n, tr(S_FMT_BLE_RUNNING), elapsed, heard);
  } else if (done_once) {
    snprintf(status, n, tr(S_FMT_BLE_DONE), heard, named, unnamed);
  } else {
    snprintf(status, n, "%s", tr(S_BLE_IDLE));
  }
}

// Devices for the list of the probe page: named ones only (user's choice), in
// discovery order. A stable order, so rows do not move under the finger when
// the signal changes.
static inline std::vector<const Device *> device_list() {
  std::vector<const Device *> v;
  for (auto &d : devices)
    if (!d.name.empty()) v.push_back(&d);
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
    case 0x01: r.bat = (float) v; break;
    case 0x02: r.temp = sle_(d, n) * 0.01f; break;
    case 0x45: r.temp = sle_(d, n) * 0.1f; break;
    case 0x03: r.hum = v * 0.01f; break;
    case 0x2E: r.hum = (float) v; break;
    default: break;
  }
}

// BTHome v2 data size of an object id (0 = unknown or variable length: the
// rest of the frame cannot be read). Objects come in increasing id order.
static inline int bthome2_size_(uint8_t id) {
  switch (id) {
    case 0x00: case 0x01: case 0x09: case 0x0F: case 0x10: case 0x11: case 0x15: case 0x16:
    case 0x17: case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x1E:
    case 0x1F: case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26:
    case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E:
    case 0x2F: case 0x3A: case 0x46: case 0x57: case 0x58: case 0x59: case 0x60:
      return 1;
    case 0x02: case 0x03: case 0x06: case 0x07: case 0x08: case 0x0C: case 0x0D: case 0x0E:
    case 0x12: case 0x13: case 0x14: case 0x3C: case 0x3D: case 0x3F: case 0x40: case 0x41:
    case 0x43: case 0x44: case 0x45: case 0x47: case 0x48: case 0x49: case 0x4A: case 0x51:
    case 0x52: case 0x56: case 0x5A: case 0x5D: case 0x5E: case 0x5F: case 0x61: case 0xF0:
      return 2;
    case 0x04: case 0x05: case 0x0A: case 0x0B: case 0x42: case 0x4B: case 0xF2:
      return 3;
    case 0x3E: case 0x4C: case 0x4D: case 0x4E: case 0x4F: case 0x50: case 0x55: case 0x5B:
    case 0x5C: case 0xF1:
      return 4;
    default:
      return 0;
  }
}

// Plant sensor (Xiaomi Mi Flora / Flower Care HHCCJCY01, Flower Pot
// HHCCPOT002, Grow Care Garden): MiBeacon product id, or "Flower" in the
// name. Not a cooking thermometer: never proposed by the discovery.
static inline bool plant_sensor(const std::string &name, uint16_t uuid, const uint8_t *d, size_t n) {
  for (size_t i = 0; i + 6 <= name.size(); i++)
    if (strncasecmp(name.c_str() + i, "flower", 6) == 0) return true;
  if (uuid != 0xFE95 || n < 4) return false;
  uint16_t pid = d[2] | (d[3] << 8);
  return pid == 0x0098 || pid == 0x015D || pid == 0x03BC;
}

// Google Fast Pair (service 0xFE2C: earbuds, headphones, speakers). Not
// discoverable: flags byte, then fields "length << 4 | type": 0 / 2 account
// key filter, 1 salt, 3 / 4 battery (shown / hidden by the phone): one byte
// per part (left, right, case), bit 7 = charging, bits 0-6 = %, 0x7F unknown.
// Discoverable: the 3-byte model id only. Battery = lowest earbud (the case
// when it is the only one).
static inline bool fast_pair_(const uint8_t *d, size_t n, Reading &r) {
  r.fmt = "Fast Pair";
  if (n <= 3) return true;   // model id (pairing mode): nothing more
  size_t i = 1;
  while (i < n) {
    int len = d[i] >> 4, type = d[i] & 0x0F;
    if (i + 1 + len > n) break;
    if ((type == 3 || type == 4) && len >= 1) {
      float lo = NAN;
      for (int k = 0; k < len && k < 2; k++) {   // earbuds (left, right)
        int v = d[i + 1 + k] & 0x7F;
        if (v <= 100 && (std::isnan(lo) || v < lo)) lo = (float) v;
      }
      if (std::isnan(lo) && len >= 3 && (d[i + 3] & 0x7F) <= 100) lo = (float) (d[i + 3] & 0x7F);   // case
      r.bat = lo;
    }
    i += 1 + len;
  }
  return true;
}

// Service data (16-bit UUID) -> reading. false = not a known sensor frame
// (or encrypted, or nothing useful in it). Fast Pair: true, battery only.
static inline bool decode(uint16_t uuid, const uint8_t *d, size_t n, Reading &r) {
  r = Reading{};
  if (uuid == 0xFE2C) return fast_pair_(d, n, r);   // no temperature: never proposed (four.yaml)
  if (uuid == 0x181C) {                       // BTHome v1, unencrypted
    size_t i = 0;
    while (i < n) {
      uint8_t ctrl = d[i];
      int len = ctrl & 0x1F, fmt = ctrl >> 5;  // len = id + data
      if (len < 2 || i + 1 + len > n) break;
      if (fmt == 2 || len - 1 > 4) { i += 1 + len; continue; }   // float / long object: skipped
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
    r.fmt = "pvvx";
  } else if (uuid == 0x181A && n == 13) {     // ATC1441 (big-endian)
    r.temp = (int16_t) ((d[6] << 8) | d[7]) * 0.1f;
    r.hum = d[8];
    r.bat = d[9];
    r.fmt = "ATC1441";
  } else if (uuid == 0xFE95 && n >= 5) {      // Xiaomi MiBeacon
    uint16_t fc = d[0] | (d[1] << 8);
    if (fc & 0x0008) return false;            // encrypted
    if (!(fc & 0x0040)) return false;         // no object
    size_t i = 5;                             // frame control, product id, counter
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

// Length of the device's own MAC address at the start of an advertisement
// payload (most BLE formats send it, then their data): the whole address
// (forward or reversed: 6 bytes), or its last 4 bytes when the first two are
// the company id of manufacturer data (company >= 0); 0 when absent. Skipped
// by the learner: address bytes are not values.
static inline size_t mac_prefix_len(int company, const uint8_t *d, size_t n, uint64_t mac) {
  uint8_t m[6];
  for (int i = 0; i < 6; i++) m[i] = (mac >> (8 * (5 - i))) & 0xFF;
  if (n >= 6) {
    bool fwd = true, rev = true;
    for (int i = 0; i < 6; i++) {
      if (d[i] != m[i]) fwd = false;
      if (d[5 - i] != m[i]) rev = false;
    }
    if (fwd || rev) return 6;
  }
  if (company >= 0 && n >= 4) {
    if ((company & 0xFF) == m[0] && (company >> 8) == m[1] && memcmp(d, m + 2, 4) == 0) return 4;
    // reversed: company = last two bytes, data = the four others reversed
    if ((company & 0xFF) == m[5] && (company >> 8) == m[4] && d[0] == m[3] && d[1] == m[2] && d[2] == m[1] &&
        d[3] == m[0])
      return 4;
  }
  return 0;
}

// K1-BT advertisement (manufacturer data): its MAC address (the first two
// bytes read as the company id, the other four at the start of the data), then
// tip, ambient and voltage as in its 0xFFF1 frame. E.g. 20:22:07:22:05:E1:
// "MD: 20 22 07 22 05 E1 CD 00 DF 00 F7 00" = 20.5 °C, 22.3 °C, 2.47 V.
static inline bool k1_adv(uint16_t company, const uint8_t *d, size_t n, uint64_t mac) {
  if (n < 4 + 6) return false;
  uint8_t m[6];
  for (int i = 0; i < 6; i++) m[i] = (mac >> (8 * (5 - i))) & 0xFF;
  return (company & 0xFF) == m[0] && (company >> 8) == m[1] && memcmp(d, m + 2, 4) == 0;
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
  } else if (company == 0x09C7 && n >= 18) {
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
  } else {
    return false;
  }
  // Plausible values only (raw 0 of an unplugged Combustion sensor = -20 °C)
  for (float *v : {&r.temp, &r.temp2})
    if (!std::isnan(*v) && (*v <= -19.99f || *v > 320.0f)) *v = NAN;
  return true;
}

}  // namespace ble_adv

// =============================================================================
// Learning the temperatures of an UNKNOWN device (any BLE probe): the frames
// it sends (notifications, reads, advertisements) are watched, every
// position x encoding is tried, and the fields that behave like a
// temperature are kept:
//   - always in -30..320 °C, never jumping by more than 8 °C between frames,
//   - not a counter (the same non-zero step 20 frames in a row), "no value"
//     codes (0xFFF6, 0xFFFF, 0x8000, 0x7FFF: probe unplugged) ignored,
//   - a constant only at room temperature (12-40 °C: paired at rest),
//     preferably moving a little (a real sensor wanders), with small steps
//     (a mean step over 1 °C = bytes of two neighbouring fields).
// Checked on simulated frames (2026-12-03): K1, BTHome, 4-channel BBQ with
// unplugged channels, 1-byte counter. Known limits: tight big-endian fields,
// perfectly linear heating at pairing.
// Encodings tried: int16 LE / BE in 1/10 and 1/100 °C, uint16 LE (raw + 8)/16
// (MEATER-like). Best field = value 1, best non-overlapping one in the same
// source = value 2. Shown as soon as a field qualifies ("Auto (learning)"),
// fixed after LOCK_FRAMES frames and saved by MAC ("Auto").
// Battery, in the same source, outside the temperature fields: a byte that
// is a % (5-100, steps of 3 at most, never more than 2 above its first
// value), or else 16-bit millivolts (2000-4300 mV, LE or BE, steps of 60 mV
// at most, never more than 60 mV above its first value): Li-ion 3.3-4.2 V or coin cell 2.0-3.0 V by its
// first value. Given only once the mapping is fixed (LOCK_FRAMES), and only
// when the choice is clear (at most 2 candidates with the best score).
// =============================================================================
namespace ble_learn {

enum Enc : uint8_t { S16LE_10, S16LE_100, S16BE_10, S16BE_100, U16LE_16, N_ENC };
static const int MAX_SRC = 4;        // sources followed: characteristics / adv data
static const int MAX_OFF = 20;       // byte positions tried
static const int MIN_FRAMES = 6;     // frames before a field can be shown
static const int LOCK_FRAMES = 30;   // frames before the choice is fixed and saved

static inline float decode(Enc e, const uint8_t *d) {
  switch (e) {
    case S16LE_10: return (int16_t) (d[0] | (d[1] << 8)) / 10.0f;
    case S16LE_100: return (int16_t) (d[0] | (d[1] << 8)) / 100.0f;
    case S16BE_10: return (int16_t) ((d[0] << 8) | d[1]) / 10.0f;
    case S16BE_100: return (int16_t) ((d[0] << 8) | d[1]) / 100.0f;
    case U16LE_16: return ((d[0] | (d[1] << 8)) + 8) / 16.0f;
    default: return NAN;
  }
}

struct Cand {
  float last = NAN, first = NAN, step = NAN;
  float sumdv = 0;      // sum of the steps (mean step: two fields' bytes jump)
  uint16_t n = 0, moves = 0, skip = 0;   // skip = "no value" codes seen
  uint16_t same_step = 0;
  bool bad = false;
};
// Battery candidate: a % byte, or 16-bit millivolts
enum BatEnc : uint8_t { BAT_PCT, BAT_MV_LE, BAT_MV_BE, N_BAT };
struct BatCand {
  uint16_t first = 0, last = 0;
  uint16_t n = 0, moves = 0;
  bool bad = false;
};
struct Src {
  uint32_t id = 0;     // 0 = free; characteristic handle, or 0x10000 | company, 0x20000 | uuid
  uint16_t frames = 0;
  Cand c[MAX_OFF][N_ENC];
  BatCand b[MAX_OFF + 1][N_BAT];   // a % byte can be the frame's last byte
};
struct Map {
  uint32_t src = 0;
  uint8_t off = 0, enc = 0;   // enc: Enc (temperatures) or BatEnc (battery)
  bool ok = false;
};

// Battery value (%) of a frame with a battery mapping, NAN if none
static inline float bat_decode(uint8_t enc, const uint8_t *d, float first_mv) {
  if (enc == BAT_PCT) return d[0];
  float mv = enc == BAT_MV_LE ? (float) (d[0] | (d[1] << 8)) : (float) ((d[0] << 8) | d[1]);
  bool li_ion = first_mv >= 3300.0f;
  float lo = li_ion ? 3300.0f : 2000.0f, hi = li_ion ? 4200.0f : 3000.0f;
  float p = (mv - lo) * 100.0f / (hi - lo);
  return p < 0.0f ? 0.0f : (p > 100.0f ? 100.0f : p);
}

static inline void clear_src_(Src &x) {   // in place: Src is ~3.3 KB
  x.id = 0;
  x.frames = 0;
  for (auto &row : x.c)
    for (auto &c : row) c = Cand{};
  for (auto &row : x.b)
    for (auto &c : row) c = BatCand{};
}

struct Learner {
  Src src[MAX_SRC];
  Map m[2];
  Map bat;                 // battery field (enc = BatEnc)
  uint16_t bat_first = 0;  // first millivolts seen (battery type), 0 for a %
  bool locked = false;

  void reset() {
    for (auto &s : src) clear_src_(s);
    m[0] = m[1] = bat = Map{};
    bat_first = 0;
    locked = false;
  }

  // One frame of a source; true if the mapping changed
  bool feed(uint32_t id, const uint8_t *d, size_t n) {
    if (this->locked || n < 2) return false;
    Src *s = nullptr;
    for (auto &x : this->src)
      if (x.id == id) s = &x;
    if (s == nullptr) {
      for (auto &x : this->src)
        if (x.id == 0) { clear_src_(x); x.id = id; s = &x; break; }
    }
    if (s == nullptr) return false;   // too many sources: the first ones are followed
    s->frames++;
    int offs = std::min((int) n - 1, MAX_OFF);
    for (int o = 0; o < offs; o++) {
      for (int e = 0; e < N_ENC; e++) {
        Cand &c = s->c[o][e];
        if (c.bad) continue;
        // "No value" codes (probe unplugged...): ignored, not values
        uint16_t raw = (e == S16BE_10 || e == S16BE_100) ? (uint16_t) ((d[o] << 8) | d[o + 1])
                                                           : (uint16_t) (d[o] | (d[o + 1] << 8));
        if (raw == 0xFFFF || raw == 0xFFF6 || raw == 0x8000 || raw == 0x7FFF) {
          c.skip++;
          continue;
        }
        float v = decode((Enc) e, d + o);
        if (std::isnan(v) || v < -30.0f || v > 320.0f) { c.bad = true; continue; }
        if (c.n > 0) {
          float dv = v - c.last;
          if (fabsf(dv) > 8.0f) { c.bad = true; continue; }
          if (dv != 0.0f) {   // any change of the raw value
            c.moves++;
            c.sumdv += fabsf(dv);
            // counter: the same non-zero step 20 times in a row
            if (!std::isnan(c.step) && fabsf(dv - c.step) < 0.001f) {
              if (++c.same_step >= 20) { c.bad = true; continue; }
            } else {
              c.same_step = 0;
            }
            c.step = dv;
          }
        } else {
          c.first = v;
        }
        c.last = v;
        c.n++;
      }
    }
    // Battery candidates
    int boffs = std::min((int) n, MAX_OFF + 1);
    for (int o = 0; o < boffs; o++) {
      for (int e = 0; e < N_BAT; e++) {
        BatCand &c = s->b[o][e];
        if (c.bad) continue;
        if (e != BAT_PCT && o + 1 >= (int) n) { c.bad = true; continue; }
        int v = e == BAT_PCT ? d[o] : (e == BAT_MV_LE ? (d[o] | (d[o + 1] << 8)) : ((d[o] << 8) | d[o + 1]));
        bool pct = e == BAT_PCT;
        int lo = pct ? 5 : 2000, hi = pct ? 100 : 4300, step = pct ? 3 : 60, up = pct ? 2 : 60;
        if (v < lo || v > hi) { c.bad = true; continue; }
        if (c.n > 0) {
          if (abs(v - (int) c.last) > step || v > (int) c.first + up) { c.bad = true; continue; }
          if (v != c.last) c.moves++;
        } else {
          c.first = (uint16_t) v;
        }
        c.last = (uint16_t) v;
        c.n++;
      }
    }
    // Fields past the frame's end (shorter frame): not usable any more
    for (int o = offs; o < MAX_OFF; o++)
      for (int e = 0; e < N_ENC; e++)
        if (s->c[o][e].n > 0) s->c[o][e].bad = true;
    for (int o = boffs; o < MAX_OFF + 1; o++)
      for (int e = 0; e < N_BAT; e++)
        if (s->b[o][e].n > 0) s->b[o][e].bad = true;
    return this->choose_();
  }

  // Value k (0 / 1) of this frame with the learned mapping, NAN if none
  float value(int k, uint32_t id, const uint8_t *d, size_t n) const {
    const Map &mp = this->m[k];
    if (!mp.ok || mp.src != id || (size_t) mp.off + 2 > n) return NAN;
    return decode((Enc) mp.enc, d + mp.off);
  }

  // Battery (%) of this frame, NAN if none (only once the mapping is fixed)
  float battery(uint32_t id, const uint8_t *d, size_t n) const {
    const Map &mp = this->bat;
    size_t w = mp.enc == BAT_PCT ? 1 : 2;
    if (!this->locked || !mp.ok || mp.src != id || (size_t) mp.off + w > n) return NAN;
    return bat_decode(mp.enc, d + mp.off, this->bat_first);
  }

 protected:
  static int score_(const Cand &c, int enc, uint16_t frames) {
    if (c.bad || c.n + c.skip < frames || c.n < MIN_FRAMES) return -1;
    bool room = c.first >= 12.0f && c.first <= 40.0f;        // paired at rest
    if (c.moves == 0 && !room) return -1;                    // constant: only at room temperature
    static const int pref[N_ENC] = {5, 4, 3, 2, 1};
    int sc = pref[enc];
    if (c.moves > 0) sc += 10;                               // a real sensor wanders
    if (room) sc += 3;
    if (c.moves > 0 && c.sumdv / c.moves > 1.0f) sc -= 8;   // big steps: bytes of two fields
    return sc;
  }
  bool choose_() {
    Map best[2];
    int bs[2] = {-1, -1};
    for (auto &s : this->src) {
      if (s.id == 0) continue;
      for (int o = 0; o < MAX_OFF; o++)
        for (int e = 0; e < N_ENC; e++) {
          int sc = score_(s.c[o][e], e, s.frames);
          if (sc > bs[0]) {
            bs[0] = sc;
            best[0] = Map{s.id, (uint8_t) o, (uint8_t) e, true};
          }
        }
    }
    if (bs[0] < 0) return false;
    // second field: same source, bytes not overlapping the first
    for (auto &s : this->src) {
      if (s.id != best[0].src) continue;
      for (int o = 0; o < MAX_OFF; o++) {
        if (o + 1 >= best[0].off && o <= best[0].off + 1) continue;
        for (int e = 0; e < N_ENC; e++) {
          int sc = score_(s.c[o][e], e, s.frames);
          if (sc >= 0 && e == best[0].enc) sc += 4;   // same encoding as the first
          if (sc > bs[1]) {
            bs[1] = sc;
            best[1] = Map{s.id, (uint8_t) o, (uint8_t) e, true};
          }
        }
      }
    }
    Map old0 = this->m[0], old1 = this->m[1];
    if (bs[1] < 0) best[1] = Map{};
    if (best[1].ok && best[1].off < best[0].off) std::swap(best[0], best[1]);   // frame order
    this->m[0] = best[0];
    this->m[1] = best[1];
    bool changed = old0.src != best[0].src || old0.off != best[0].off || old0.enc != best[0].enc ||
                   old1.ok != best[1].ok || old1.off != best[1].off || old1.enc != best[1].enc;
    // fixed once the CHOSEN source has enough frames (not just any source)
    for (auto &s : this->src)
      if (s.id == best[0].src && s.frames >= LOCK_FRAMES) this->locked = true;
    if (this->locked) this->choose_battery_();
    return changed || this->locked;
  }

  // Battery field: same source as the temperatures, outside their bytes
  void choose_battery_() {
    this->bat = Map{};
    const Src *s = nullptr;
    for (auto &x : this->src)
      if (x.id == this->m[0].src) s = &x;
    if (s == nullptr) return;
    auto in_temp = [&](int o, int w) {
      for (int k = 0; k < 2; k++) {
        const Map &t = this->m[k];
        if (t.ok && o < t.off + 2 && o + w > t.off) return true;
      }
      return false;
    };
    int best = -1, tied = 0;
    for (int o = 0; o < MAX_OFF + 1; o++) {
      for (int e = 0; e < N_BAT; e++) {
        const BatCand &c = s->b[o][e];
        if (c.bad || c.n < s->frames || c.n < MIN_FRAMES) continue;
        if (in_temp(o, e == BAT_PCT ? 1 : 2)) continue;
        int sc = e == BAT_PCT ? 10 : 6;                       // a % byte first
        if (e == BAT_PCT && c.first >= 20) sc += 4;           // a plausible charge
        if (c.moves > 0) sc += 3;                             // moving slowly: a real reading
        if (this->m[0].ok && o > this->m[0].off) sc += 1;     // usually after the temperatures
        if (sc > best) {
          best = sc;
          tied = 1;
          this->bat = Map{s->id, (uint8_t) o, (uint8_t) e, true};
          this->bat_first = e == BAT_PCT ? 0 : c.first;
        } else if (sc == best) {
          tied++;
        }
      }
    }
    if (tied > 2) this->bat = Map{};   // too many look-alikes: no guess
  }
};

}  // namespace ble_learn

// =============================================================================
// Paired Bluetooth devices, shown on the Bluetooth probe page. Up to N_PROBES
// at once (several dishes in the pulsed hot air), each one either a device
// the oven connects to (ble_link.h: K1, iBBQ, MEATER, iGrill, standard
// services or learned fields) or a passive sensor read from its
// advertisements (ble_adv, ble_learn). One ble_client per slot in four.yaml
// (probe_client, probe_client2, probe_client3).
//
// K1-BTS (Shenzhen Kuki Elect), the first probe supported: the oven CONNECTS
// to it and reads / subscribes to the characteristic 0xFFF1 of service
// 0xFFF0 (its advertisement carries the same values after its address:
// ble_adv::k1_adv). Value seen (20 bytes, probe
// at room temperature):
//     D5 00 E4 00 EF 00 00 ...  ->  213, 228, 239  ->  21.3 / 22.8 / 23.9 °C
// i.e. 16-bit little-endian integers in tenths of a degree, one per sensor.
// Checked by warming the probe and live readings (2026-11-30):
//   tip in the mouth                -> 34.7 / 28.4 / 23.7
//   handle end in the mouth         -> 21.2 / 32.0 / 23.8
// so temps[0] = tip (core), temps[1] = ambient (handle end). The probe has
// 2 sensors. Bytes 4-5 are not a temperature: the voltage of the probe's
// LTO battery (lithium titanate), uint16 LE in 1/100 V (EF 00 = 2.39 V; 0E 01 = 2.70 V
// full, B4 00 = 1.80 V empty), bytes 6-19 are always 0x00 (confirmed by
// the user, 2026-12-07). Charge % linear in the voltage (battery_pct(),
// CHARGE_CURVE), from the smoothed voltage (level_filter_()).
//
// Each slot's paired probe (address + name) is saved in flash. Only one
// connection per probe: the phone app cannot be connected at the same time.
// =============================================================================
namespace ble_probe {

static const int N_PROBES = 3;
// Flash key of a DEVICE's results (battery history, charge state, kind,
// alarm, learned fields): by its MAC, not by slot, so they follow the device
// ("oven_blelife_v6_A4C138323ACC").
static inline uint32_t mac_key_(const char *stem, const char *ver, uint64_t mac) {
  char k[48];
  snprintf(k, sizeof(k), "%s_%s_%012llX", stem, ver, (unsigned long long) mac);
  return esphome::fnv1_hash(k);
}
// Flash key of a slot: slot 1 keeps the single-probe names ("oven_bleprobe_v1"),
// slots 2 and 3 get their number ("oven_bleprobe2_v1", "oven_bleprobe3_v1").
static inline uint32_t slot_key_(const char *stem, const char *ver, int i) {
  char k[40];
  if (i == 0) snprintf(k, sizeof(k), "%s_%s", stem, ver);
  else        snprintf(k, sizeof(k), "%s%d_%s", stem, i + 1, ver);
  return esphome::fnv1_hash(k);
}
static const uint32_t MAGIC = 0x4B314254;   // "K1BT": valid saved pairing
static const uint32_t GUARD = 0xB1E5AFE5;   // BLE start in progress (crash guard)
static const int N_TEMPS = 2;               // values of a slot (see Caps)

struct Saved {
  uint32_t magic;
  uint64_t mac;      // MSB first, as ble_client expects (20:22:07:22:05:E1 -> 0x2022072205E1)
  char name[24];
};

// ---- Shared by all slots (one BLE stack) ----------------------------------
static bool monitoring = false;      // BLE on and continuous scan running
static bool guard_tripped = false;   // the previous BLE start crashed: no auto start
static int sel = 0;                  // slot shown on the probe page (0 .. N_PROBES - 1)
// A probe is "offline" only after this long without a value (Info page,
// global probe_timeout_s, 10 s - 5 min): short radio losses are ignored
static uint32_t timeout_s = 120;
// K1 probes: offline after K1_TIMEOUT_S without a frame (one every ~1 s)
static const uint32_t K1_TIMEOUT_S = 10;
static RTC_NOINIT_ATTR uint32_t boot_guard;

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
// Prefix + bytes in hex ("FFF4: D5 00 E4 00"), cut to the buffer (raw frame
// line of the probe page)
static inline void hex_dump(char *out, size_t sz, const char *pre, const uint8_t *d, size_t n) {
  size_t k = snprintf(out, sz, "%s", pre);
  for (size_t i = 0; i < n && k + 4 < sz; i++) k += snprintf(out + k, sz - k, " %02X", d[i]);
}

// ---- Battery life estimate ---------------------------------------------------
// The smoothed level (outliers dropped, minute means, 10 min median, 20 min
// average: level_filter_) is sampled every LIFE_SAMPLE_S of connected time,
// with that time (act_s(), see below), up to LIFE_N samples. The slope of the
// % (through CHARGE_CURVE, linear in time) over the last LIFE_KEEP_S, by
// linear regression, gives the rate:
//   remaining = % now / rate
// Shown at once (no sample yet): the reference rate of a full discharge in
// CURVE_HOURS; the measured slope takes over as the samples cover more time
// (weight span / LIFE_TRUST_S, full after 2 h), kept within 1/2..2x the
// reference (noise of a short span). A charge (a sample RELAX_RISE_V above
// the previous one, or a % rise seen by pct_update_()) restarts the samples.
// Saved at each sample under the probe's MAC ("oven_blelife_v6_<mac>"):
// survives a reboot, update, power cut or slot change.
//
// Time base = CONNECTED TIME of the probe (act_s(): seconds with frames
// coming, counted per probe and saved), not the wall clock: while the oven
// is unpowered or the probe away, it is idle and barely discharges, so
// neither the % nor the remaining time must go down then. No NTP needed.
// ---- Charge curve -------------------------------------------------------------
// LTO battery voltage (1/100 V) -> %: linear between empty and full
// (given by the user, 2026-12-07). Kept as a table: more points can be
// added (highest level first) if a measured discharge asks for it.
struct ChargePoint { uint16_t level; uint8_t pct; };
static const ChargePoint CHARGE_CURVE[] = {
    {270, 100},   // 0x010E = 2.70 V: full
    {180, 0},     // 0x00B4 = 1.80 V: empty
};
static inline float pct_of_level(float lv) {
  if (std::isnan(lv)) return NAN;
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

// Smoothing of the K1 voltage (it varies a lot from one frame to the next),
// in 3 stages (level_filter_()):
//  1. Outliers: each reading is compared with the median of the last
//     OUT_N (15) readings, once there are at least 10; one further than
//     OUT_MIN (or 3 median deviations, if wider) is dropped.
//  2. Minute means of the kept readings (at least 10 per mean: a minute
//     with fewer goes on until they are there); level_peak = median of the last
//     PEAK_N (10) minute means (integer, 1/100 V).
//  3. Exponential moving average of level_peak, time constant SMOOTH_TAU_S
//     (20 min, by the real time between frames) -> level_smooth (fractional;
//     the % shown / sent and the voltage sent come from it).
//  A median RISE_V or more above level_smooth for RISE_CONFIRM readings in a
//  row = recharged: all stages restart from the new value.
//  Back after a gap (RELAX_GAP_S without frames: the K1 leaves the link while
//  on its charger): the voltage is inflated by the charge (LTO surface
//  charge, +0.05 V after 30 s of charge, falling back within minutes). For
//  RELAX_S the readings only feed the median of stage 1: the smoothed
//  voltage, % and life stay as they were. Then the settled median is
//  compared with the voltage before: RELAX_RISE_V (0.02 V) or more above it =
//  recharged (a partial charge counts: all stages restart from it). Same
//  window at the first frames after a boot when the probe's state is known
//  (it may have been charged while the oven was off): the saved % and life
//  are shown meanwhile.
//  Nothing is published (screen, Home Assistant) before READY_FRAMES frames
//  (level_ready()). Until the 10 minutes of stage 2 are filled, the average
//  is the median itself; the % shown never goes up and goes down slowly
//  (pct_update_()), so an early value cannot make it jump.
// (Devices sending a battery %: level_filter_adv_(), stages of its own.)
static const int PEAK_N = 10;
static const int READY_FRAMES = 10;   // frames received before a % is given
static const float SMOOTH_TAU_S = 1200.0f;
// Median RISE_V or more above the smoothed level: a recharge only once
// RISE_CONFIRM readings in a row showed it (a single high reading is not one)
static const int RISE_CONFIRM = 10;
static const uint32_t RELAX_GAP_S = 30;    // a gap this long: back from the charger, maybe
static const uint32_t RELAX_S = 600;       // surface charge falling back (measured: most of it in 3-10 min)
// Settled voltage this much above the one before the gap: a (partial) charge
// was given, counted as a recharge (10 min of charge: +0.05 V)
static const int RELAX_RISE_V = 2;
static const int RISE_V = 10;        // recharge: +0.10 V over the smoothed voltage
static const int OUT_N = 15;         // readings of the outlier median
static const int OUT_MIN = 5;        // outlier: further than 0.05 V from it (at least)

static const int LIFE_N = 72;
static const uint32_t LIFE_KEEP_S = 6 * 3600;   // samples used (connected time)
static const uint32_t LIFE_MAGIC = 0x4C494635;  // "LIF5"
struct LifeSaved {
  uint32_t magic;
  uint64_t mac;                 // probe the history belongs to
  uint16_t count;               // samples recorded (oldest first)
  uint16_t cv[LIFE_N];          // smoothed level, in 1/10 of the level unit (K1: 1/1000 V)
  uint32_t t[LIFE_N];           // connected time (act_s()) of the sample
};
EXT_RAM_BSS_ATTR static LifeSaved life_store_[N_PROBES];   // in PSRAM
EXT_RAM_BSS_ATTR static ble_learn::Learner learn_store_[N_PROBES];   // ~14 KB each, PSRAM
// Tip alarm of a device: two bounds, each one optional (NAN = off): "not
// below" lo and "not above" hi. Saved by MAC ("oven_blealarm_v3_<mac>").
// The alarm only warns (message, ring): it never acts on the oven.
static const uint32_t ALARM_MAGIC = 0x414C5233;   // "ALR3"
static const float ALARM_REARM = 2.0f;            // armed once 2 °C inside the range
struct AlarmSaved {
  uint32_t magic;
  uint64_t mac;
  float lo, hi;
};
// Learned mapping of an unknown device, saved by MAC ("oven_blelearn_v3_<mac>": temperatures + battery;
// v3: positions after the device address, skipped when it starts the payload)
static const uint32_t LEARN_MAGIC = 0x4C524E31;   // "LRN1"
struct LearnSaved {
  uint32_t magic;
  uint64_t mac;
  ble_learn::Map m[2];
  ble_learn::Map bat;   // battery field (may be none)
  uint16_t bat_first;   // first millivolts (battery type)
};

// ---- Charge shown and battery life -----------------------------------------
// Charge shown: % of the smoothed voltage on CHARGE_CURVE, never going up
// (except after a recharge: restart) and going down at most PCT_DROP_MAX per
// minute. Battery life: see "Battery life estimate" above; the value shown
// counts down with the connected time and moves toward each new estimate
// with a time constant of LIFE_TAU_S.
static const float CURVE_HOURS = 41.0f;          // full discharge of CHARGE_CURVE (mean rate reference)
static const float PCT_DROP_MAX = 0.25f;         // % per minute (~6x the mean rate)
static const uint32_t LIFE_SAMPLE_S = 300;       // one sample every 5 min of connected time
static const uint32_t LIFE_TRUST_S = 7200;       // measured slope fully trusted over 2 h of samples
static const float LIFE_TAU_S = 1800.0f;

// ---- Charge state kept across restarts ---------------------------------------
// Per probe, identified by its MAC (names are not unique): connected time,
// % shown, remaining time and smoothed level, saved every 10 min and at
// shutdown (save_state(), "oven_blestate_v2_<mac>"). Taken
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
// Kind of device in a slot, found by itself: K1 = device the oven connects
// to (any protocol of ble_link.h; named after the first one supported, the
// K1-BTS); ADV = passive sensor sending its values in its advertisements
// (ble_adv / ble_learn), no connection. Saved by MAC ("oven_blekind_v1_<mac>").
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
  int idx = 0;                  // slot (0 .. N_PROBES - 1): flash keys, life history
  Kind kind = K1;               // connected device (K1) or passive sensor (ADV)
  const char *fmt = "";         // protocol / format recognised (K1, iBBQ, BTHome v1...)
  uint8_t caps = CAP_TIP_AMB;   // meaning of the two values (Caps)
  bool learning = false;        // unknown protocol: temperatures learned (ble_learn)
  // Tip alarm (value 1): lo = "not below", hi = "not above" (NAN = off).
  // Each bound fires once, then re-arms once the tip is back inside by
  // ALARM_REARM (check_alarm_()). alarm_new: to announce (four.yaml
  // probe_alarm); alarm_hi_side: which bound.
  float alarm_lo = NAN, alarm_hi = NAN;
  // Tip trend (°C per minute): linear regression over the last 3 minutes, one
  // sample every 10 s (NAN until 6 samples); restarts after a gap of 1 min
  static const int TREND_N = 18;
  float tr_m_[TREND_N] = {}, tr_v_[TREND_N] = {};
  int tr_n_ = 0, tr_i_ = 0;
  uint32_t tr_last_ = 0, tr_t0_ = 0;
  float rate = NAN;
  bool armed = false;           // tip seen inside the range: an alarm can fire
  bool alarm_new = false, alarm_hi_side = false;
  esphome::ESPPreferenceObject alarm_pref;
  esphome::ESPPreferenceObject learn_pref;
  bool pct_direct = false;      // battery sent as a % (not the K1 voltage)
  esphome::ESPPreferenceObject kind_pref;
  Saved saved{};
  bool paired = false;
  bool connected = false;
  bool was_connected = false;   // connected at least once since boot
  bool pair_changed = false;    // pairing changed from the page: to save / apply
  uint32_t last_seen_ms = 0;    // last advertisement of the probe
  uint32_t last_data_ms = 0;    // last value received (notify or read)
  int rssi = 0;
  bool addr_random = false;     // random BLE address (last advertisement): no manufacturer
  int company_id = -1;          // Bluetooth company id of its manufacturer data, -1 = none seen
  float temps[N_TEMPS] = {NAN, NAN};   // value 1 (tip...), value 2 (ambient, humidity...)
  // Ignore a sudden tip jump in an oven-hot environment. This protects the
  // reading while a probe is outside the meat, for example during a 3-4 min
  // flip, without letting an anomaly contaminate trend or alarm data.
  float tip_filter_last = NAN;
  float amb_filter_last = NAN;
  uint32_t tip_filter_last_ms = 0;
  uint32_t tip_hold_until = 0;
  int level = -1;               // K1: voltage in 1/100 V (bytes 4-5); devices sending a %: that %; -1 = none
  int level_peak = -1;          // the same without its dips (stage 2)
  // Out-of-range sensors: tip_range -1 = below ~0 °C, +1 = above ~99 °C,
  // 0 = valid; amb_floor = ambient at the 16 °C floor of its sensor
  int8_t tip_range = 0;
  float tip_last_ok = NAN;
  bool amb_floor = false;
  char raw[112] = "";           // hex of the last frame, whole (31-byte advertisement)
  char raw_md[112] = "";        // last manufacturer data frame not decoded (to identify it)
  bool raw_changed = false;
  // smoothing (stages 1-3) and charge shown
  int peak_hist_[PEAK_N] = {};
  int peak_n_ = 0;              // minute values stored (up to PEAK_N; K1: means, % devices: maxima)
  int peak_cur_ = -1;           // % devices: highest reading of the current minute
  uint32_t peak_t0_ = 0;        // start of the current minute
  float level_smooth = NAN;     // stage 3 output (fractional level)
  uint32_t smooth_ms_ = 0;      // last update of level_smooth
  float pct_out_ = NAN;         // the % shown / sent (pct_update_())
  uint32_t pct_ms_ = 0;
  int rise_n_ = 0;
  uint32_t relax_until_ = 0;    // millis(): end of the relaxation window, 0 = none
  int frames_ = 0;              // frames since the first value / last recharge
  int out_buf_[OUT_N] = {};     // K1: last raw readings (outlier median)
  int out_n_ = 0, out_i_ = 0;
  int min_sum_ = 0, min_cnt_ = 0;   // K1: kept readings of the current minute
  float life_out_ = NAN;        // remaining minutes shown (life_smoothed())
  uint32_t life_act_ = 0;       // act_s() at the last life_smoothed()
  uint32_t act_base_ = 0;       // connected time saved (s), act_ms_ = since boot
  uint32_t act_ms_ = 0;
  StateSaved st_{};             // saved charge state (restart), st_ok_ = not used yet
  bool st_ok_ = false;
  esphome::ESPPreferenceObject state_pref;
  esphome::ESPPreferenceObject pref, life_pref;

  LifeSaved &life() { return life_store_[idx]; }

  bool alarm_set() const { return !std::isnan(alarm_lo) || !std::isnan(alarm_hi); }
  void set_alarm(float lo, float hi) {
    this->alarm_lo = lo;
    this->alarm_hi = hi;
    this->armed = this->alarm_new = false;
    AlarmSaved a{ALARM_MAGIC, saved.mac, lo, hi};
    alarm_pref.save(&a);
    this->check_alarm_();   // armed at once if already inside the range
  }
  bool tip_ignored() const {
    return tip_hold_until != 0 &&
           (int32_t) (esphome::millis() - tip_hold_until) < 0;
  }
  bool filter_tip_(float &tip, float amb) {
    static const uint32_t FILTER_WINDOW_MS = 60000;
    static const uint32_t FILTER_HOLD_MS = 240000;
    static const float TIP_RISE_C = 4.0f;
    static const float AMB_RISE_C = 2.0f;
    static const float OVEN_AMB_C = 50.0f;

    uint32_t now = esphome::millis();
    if (tip_hold_until != 0) {
      if ((int32_t) (now - tip_hold_until) < 0) {
        return false;
      }
      tip_hold_until = 0;
      tip_filter_last = NAN;
      amb_filter_last = NAN;
      tip_filter_last_ms = 0;
    }
    if (std::isnan(tip)) return false;

    if (std::isnan(tip_filter_last) || std::isnan(amb_filter_last) ||
        std::isnan(amb) || tip_filter_last_ms == 0 ||
        now - tip_filter_last_ms > FILTER_WINDOW_MS) {
      tip_filter_last = tip;
      amb_filter_last = amb;
      tip_filter_last_ms = now;
      return true;
    }

    uint32_t dt = now - tip_filter_last_ms;
    float tip_rise = tip - tip_filter_last;
    float amb_rise = amb - amb_filter_last;
    if (dt <= FILTER_WINDOW_MS && tip_rise >= TIP_RISE_C &&
        amb_rise >= AMB_RISE_C && amb >= OVEN_AMB_C) {
      tip_hold_until = now + FILTER_HOLD_MS;
      if (tip_hold_until == 0) tip_hold_until = 1;
      ESP_LOGW("ble", "slot %d: tip jump ignored for 4 min (%.1f C toward %.1f C)", idx, tip_rise, amb);
      return false;
    }

    tip_filter_last = tip;
    amb_filter_last = amb;
    tip_filter_last_ms = now;
    return true;
  }
  void trend_add_() {
    float v = temps[0];
    if (std::isnan(v)) return;
    uint32_t now = esphome::millis();
    if (tr_n_ > 0 && now - tr_last_ < 10000) return;
    if (tr_n_ > 0 && now - tr_last_ > 60000) tr_n_ = tr_i_ = 0;   // gap: start again
    if (tr_n_ == 0) tr_t0_ = now;
    tr_last_ = now;
    tr_m_[tr_i_] = (now - tr_t0_) / 60000.0f;   // minutes since the first sample
    tr_v_[tr_i_] = v;
    tr_i_ = (tr_i_ + 1) % TREND_N;
    if (tr_n_ < TREND_N) tr_n_++;
    if (tr_n_ < 6) { rate = NAN; return; }
    float mt = 0, mv = 0;
    for (int i = 0; i < tr_n_; i++) { mt += tr_m_[i]; mv += tr_v_[i]; }
    mt /= tr_n_;
    mv /= tr_n_;
    float sxx = 0, sxy = 0;
    for (int i = 0; i < tr_n_; i++) {
      float dt = tr_m_[i] - mt;
      sxx += dt * dt;
      sxy += dt * (tr_v_[i] - mv);
    }
    rate = sxx > 1e-6f ? sxy / sxx : NAN;
  }
  // Minutes until the tip reaches the "not above" (hi) or "not below" bound at
  // the current trend; -1 = not heading there (or no trend yet)
  int eta_min(bool hi) const {
    float t = temps[0];
    if (std::isnan(rate) || std::isnan(t)) return -1;
    if (hi) {
      if (std::isnan(alarm_hi) || t >= alarm_hi || rate < 0.05f) return -1;
      return (int) std::min(5999.0f, (alarm_hi - t) / rate + 0.5f);
    }
    if (std::isnan(alarm_lo) || t <= alarm_lo || rate > -0.05f) return -1;
    return (int) std::min(5999.0f, (t - alarm_lo) / -rate + 0.5f);
  }
  // New tip value (temps[0]): trend, then the alarm. out = -1 "below ~0 °C",
  // +1 "above ~99 °C" (K1 out of range: no value in temps[0])
  void check_alarm_(int out = 0) {
    trend_add_();
    float t = temps[0];
    if (!alarm_set()) return;
    // Armed only once the tip is INSIDE the range (by a margin: 2 °C, less for
    // a narrow range): no alarm at once when it starts outside (heating up to
    // a "not below" bound). Fires when it leaves the range, then waits to be
    // back inside before it can fire again.
    float m = ALARM_REARM;
    if (!std::isnan(alarm_lo) && !std::isnan(alarm_hi)) m = std::min(m, (alarm_hi - alarm_lo) / 4.0f);
    bool inside = out == 0 && !std::isnan(t) && (std::isnan(alarm_lo) || t > alarm_lo + m) &&
                  (std::isnan(alarm_hi) || t < alarm_hi - m);
    if (inside) armed = true;
    if (!armed) return;
    bool hi_now = !std::isnan(alarm_hi) && (out > 0 || (!std::isnan(t) && t >= alarm_hi));
    bool lo_now = !std::isnan(alarm_lo) && (out < 0 || (!std::isnan(t) && t <= alarm_lo));
    if (hi_now || lo_now) {
      armed = false;
      alarm_new = true;
      alarm_hi_side = hi_now;
    }
  }
  ble_learn::Learner &learn() { return learn_store_[idx]; }

  // Frame of an unknown device (characteristic or advertisement data, id =
  // its source): learning, then its values once fields are found. The first
  // `skip` bytes (the device's address) are not learned but stay in the frame
  // shown (whole frame, to identify an unknown protocol).
  void learn_frame(uint32_t id, const uint8_t *frame, size_t frame_n, const char *pre, size_t skip = 0) {
    const uint8_t *d = frame + skip;
    size_t n = frame_n - skip;
    auto &L = this->learn();
    bool was_locked = L.locked;
    if (L.feed(id, d, n) && L.locked && !was_locked) {
      LearnSaved ls{LEARN_MAGIC, saved.mac, {L.m[0], L.m[1]}, L.bat, L.bat_first};
      learn_pref.save(&ls);
    }
    char hx[sizeof(raw)];
    hex_dump(hx, sizeof(hx), pre, frame, frame_n);
    float v0 = L.value(0, id, d, n), v1 = L.value(1, id, d, n);
    if (std::isnan(v0) && std::isnan(v1)) {   // not the learned source (yet): raw only
      if (strcmp(hx, raw) != 0) {
        snprintf(raw, sizeof(raw), "%s", hx);
        raw_changed = true;
      }
      return;
    }
    ble_adv::Reading rd;
    rd.temp = v0;
    rd.temp2 = v1;
    rd.bat = L.battery(id, d, n);   // learned battery field, if any
    rd.caps = CAP_CH;
    rd.fmt = L.locked ? "Auto" : "Auto (learning)";
    this->on_reading(rd, hx);
  }
  // Connected time of this probe (s): the time base of the charge estimate
  uint32_t act_s() const { return act_base_ + act_ms_ / 1000; }

  // Recent value (within timeout_s): values can be shown, probe online
  bool fresh() const { return last_data_ms && esphome::millis() - last_data_ms < tmo_s() * 1000UL; }
  // Offline delay of this device: 10 s for a K1, else the setting (Info)
  uint32_t tmo_s() const { return fmt != nullptr && strcmp(fmt, "K1") == 0 ? K1_TIMEOUT_S : timeout_s; }

  // Text of a value (i = 0 tip / temperature, 1 ambient / humidity): "21.8°",
  // "<0°", ">99°", "<16°", "58 %", "--" (no value). Glyphs exist in temp_60
  // and the txt fonts.
  void temp_text(int i, char *b, size_t n) const {
    bool percent = (caps == CAP_TEMP_HUM || caps == CAP_TEMP_SOIL) && i == 1;
    if (percent && std::isnan(temps[1])) snprintf(b, n, "--");
    else if (percent)                  snprintf(b, n, "%.0f %%", temps[1]);
    else if (i == 0 && tip_range < 0)  snprintf(b, n, "<0°");
    else if (i == 0 && tip_range > 0)  snprintf(b, n, ">99°");
    else if (std::isnan(temps[i]))     snprintf(b, n, "--");
    else if (i == 1 && amb_floor)      snprintf(b, n, "<16°");
    else                               snprintf(b, n, "%.1f°", temps[i]);
  }

  int peak_percentile_() const {
    int s[PEAK_N];
    int n = std::min(peak_n_, PEAK_N);
    // the minute in progress counts too, in place of the oldest when full
    int first = (peak_cur_ >= 0 && n == PEAK_N) ? 1 : 0;
    for (int i = first; i < n; i++) s[i - first] = peak_hist_[i];
    n -= first;
    if (peak_cur_ >= 0) s[n++] = peak_cur_;
    if (n <= 0) return -1;
    for (int i = 1; i < n; i++)   // descending insertion sort
      for (int j = i; j > 0 && s[j - 1] < s[j]; j--) std::swap(s[j - 1], s[j]);
    int k = n >= 3 ? 2 : n - 1;   // 3rd highest (or the lowest of fewer)
    return s[k];
  }

  void level_restart_(int lv) {
    peak_n_ = 0;
    min_sum_ = min_cnt_ = 0;
    peak_cur_ = lv;
    peak_t0_ = esphome::millis();
    level_peak = lv;
    level_smooth = (float) lv;
    smooth_ms_ = peak_t0_;
    pct_out_ = NAN;   // recharged / first value: the % starts again
    frames_ = 1;
    life_out_ = NAN;
  }

  // Battery % sent by a device (level_filter_adv_()): the reading into the
  // current minute's maximum, the minute's maximum into the history once it
  // is over, then level_peak = 3rd highest of the history (peak_percentile_())
  void peak_add_(int v, uint32_t now) {
    if (now - peak_t0_ >= 60000) {
      if (peak_n_ == PEAK_N) {
        for (int i = 1; i < PEAK_N; i++) peak_hist_[i - 1] = peak_hist_[i];
        peak_n_--;
      }
      peak_hist_[peak_n_++] = peak_cur_;
      peak_cur_ = -1;
      peak_t0_ = now;
    }
    if (v > peak_cur_) peak_cur_ = v;
    if (frames_ < READY_FRAMES) frames_++;
    level_peak = peak_percentile_();
  }

  // The % is only given after READY_FRAMES frames since the first reading
  // (or the last recharge): a single frame may be a dip or a spike.
  bool level_ready() const { return frames_ >= READY_FRAMES && !std::isnan(level_smooth); }

  // Median of n values (copied, small n)
  static int median_(const int *v, int n) {
    int s[OUT_N > PEAK_N ? OUT_N : PEAK_N];
    for (int i = 0; i < n; i++) s[i] = v[i];
    for (int i = 1; i < n; i++)   // insertion sort
      for (int j = i; j > 0 && s[j - 1] > s[j]; j--) std::swap(s[j - 1], s[j]);
    return n % 2 ? s[n / 2] : (s[n / 2 - 1] + s[n / 2] + 1) / 2;
  }

  // K1 voltage (1/100 V): stages 1-3 (see the smoothing comment above)
  void level_filter_(int lv) {
    uint32_t now = esphome::millis();
    // Stage 1: median of the last readings; this one dropped if too far
    int med = out_n_ > 0 ? median_(out_buf_, out_n_) : lv;
    bool kept = true;
    if (out_n_ >= READY_FRAMES) {   // at least 10 readings to judge one
      int dev[OUT_N];
      for (int i = 0; i < out_n_; i++) dev[i] = abs(out_buf_[i] - med);
      int lim = std::max(OUT_MIN, 3 * median_(dev, out_n_));
      kept = abs(lv - med) <= lim;
    }
    out_buf_[out_i_] = lv;   // every reading into the median: a real change is followed
    out_i_ = (out_i_ + 1) % OUT_N;
    if (out_n_ < OUT_N) out_n_++;
    med = median_(out_buf_, out_n_);
    // Back from a gap (charger?): readings only into the median until the
    // surface charge has fallen back
    if (relax_until_ != 0) {
      if ((int32_t) (now - relax_until_) < 0) {
        rise_n_ = 0;
        smooth_ms_ = now;   // the gap and the window do not weigh in stage 3
        return;
      }
      relax_until_ = 0;
      // Settled: compared with the voltage before the gap (or the saved one)
      float before = !std::isnan(level_smooth) ? level_smooth : (st_ok_ ? st_.level : NAN);
      if (!std::isnan(before) && med >= before + RELAX_RISE_V) {
        st_ok_ = false;        // recharged: the saved % is not carried on
        level_restart_(med);
        return;
      }
      if (std::isnan(level_smooth)) {   // after a boot, not charged: from the settled value
        level_restart_(med);
        return;
      }
    }
    // Recharged (the probe went back to its charger): restart, once confirmed
    if (!std::isnan(level_smooth) && med >= level_smooth + RISE_V) {
      if (++rise_n_ >= RISE_CONFIRM) {
        rise_n_ = 0;
        level_restart_(med);
        return;
      }
    } else {
      rise_n_ = 0;
    }
    if (std::isnan(level_smooth)) {   // first value
      level_restart_(lv);
      return;
    }
    if (frames_ < READY_FRAMES) frames_++;
    // Stage 2: minute means of the kept readings, median of the last PEAK_N
    if (kept) {
      min_sum_ += lv;
      min_cnt_++;
    }
    if (now - peak_t0_ >= 60000 && min_cnt_ >= READY_FRAMES) {   // a mean of 10 readings at least
      if (peak_n_ == PEAK_N) {
        for (int i = 1; i < PEAK_N; i++) peak_hist_[i - 1] = peak_hist_[i];
        peak_n_--;
      }
      peak_hist_[peak_n_++] = (min_sum_ + min_cnt_ / 2) / min_cnt_;
      min_sum_ = min_cnt_ = 0;
      peak_t0_ = now;
    }
    level_peak = peak_n_ > 0 ? median_(peak_hist_, peak_n_) : med;
    // Stage 3: moving average, weighted by the time since the last update
    float dt = (now - smooth_ms_) / 1000.0f;
    smooth_ms_ = now;
    float a = 1.0f - expf(-dt / SMOOTH_TAU_S);
    level_smooth += a * ((float) level_peak - level_smooth);
    // First 10 minutes (window filling up): the median itself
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

  // Smoothed level, every LIFE_SAMPLE_S of connected time: one sample
  void life_add(float lv) {
    uint32_t e = act_s();
    if (std::isnan(lv) || lv < 0) return;
    LifeSaved &l = life();
    uint16_t cv = (uint16_t) (lv * 10.0f + 0.5f);
    if (l.count > 0) {
      if (cv >= l.cv[l.count - 1] + RELAX_RISE_V * 10) life_reset();   // charged: start again
      else if (e - l.t[l.count - 1] < LIFE_SAMPLE_S) return;     // not yet
    }
    if (l.count == LIFE_N) life_drop_first();
    l.cv[l.count] = cv;
    l.t[l.count] = e;
    l.count++;
    life_save();                       // every 5 min of connected time
  }

  // Remaining minutes; -1 = no level yet. Reference rate (full discharge in
  // CURVE_HOURS) at first, the measured slope of the samples taking over
  // with the time they cover (LIFE_TRUST_S)
  int life_minutes() {
    uint32_t e = act_s();
    float lvl = !std::isnan(level_smooth) ? level_smooth : (st_ok_ ? st_.level : NAN);
    if (std::isnan(lvl)) return -1;
    const double ref = 100.0 / (CURVE_HOURS * 3600.0);   // % per second
    double rate = ref;
    LifeSaved &l = life();
    // Samples older than LIFE_KEEP_S no longer describe the current consumption
    while (l.count > 2 && e - l.t[0] > LIFE_KEEP_S) life_drop_first();
    if (l.count >= 3) {
      // Slope of the % (time-linear curve) against the connected time
      double span = (double) (l.t[l.count - 1] - l.t[0]);
      double mt = 0, mp = 0;
      for (int i = 0; i < l.count; i++) {
        mt += l.t[i] - l.t[0];
        mp += pct_of_level(l.cv[i] / 10.0f);
      }
      mt /= l.count;
      mp /= l.count;
      double sxx = 0, sxy = 0;
      for (int i = 0; i < l.count; i++) {
        double dt = (double) (l.t[i] - l.t[0]) - mt;
        sxx += dt * dt;
        sxy += dt * (pct_of_level(l.cv[i] / 10.0f) - mp);
      }
      if (sxx > 0 && span > 0) {
        double meas = -sxy / sxx;                       // % lost per second
        meas = std::min(std::max(meas, ref / 2), ref * 2);
        double w = std::min(1.0, span / LIFE_TRUST_S);
        rate = w * meas + (1 - w) * ref;
      }
    }
    double m = pct_of_level(lvl) / rate / 60.0;
    return m < 0 ? 0 : (m > 100000 ? 100000 : (int) m);
  }

  // Remaining minutes shown / sent: -1 = not enough history yet
  // ("Estimation..."), else the smoothed countdown (LIFE_TAU_S)
  int life_smoothed() {
    int m = life_minutes();
    uint32_t now = act_s();
    if (m < 0) {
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
    if (std::isnan(pct_out_) && !st_ok_) return;   // nothing known: the saved state is kept
    StateSaved s{STATE_MAGIC, saved.mac, act_s(), pct_out_, life_out_, level_smooth};
    if (std::isnan(pct_out_) && st_ok_) {   // nothing new yet: keep the saved values
      s.pct = st_.pct;
      s.life = st_.life;
      s.level = st_.level;
    }
    state_pref.save(&s);
  }

  float pct_estimate_() { return pct_of_level(level_smooth); }

  void pct_update_() {
    uint32_t now = esphome::millis();
    float p = pct_estimate_();
    // % worth RELAX_RISE_V (0.02 V) at this level: above the % shown by this
    // much, the probe was charged (the smoothed voltage noise stays below it)
    float charged = p - pct_of_level(level_smooth - RELAX_RISE_V);
    if (std::isnan(pct_out_)) {
      pct_out_ = p;   // first value (after connecting / recharge)
      // Restart: carry on from the saved state (same probe, not charged since);
      // charged meanwhile: the life samples restart (a charge breaks the slope)
      bool known = st_ok_ && st_.mac == saved.mac && !std::isnan(st_.pct);
      if (known && p > st_.pct && p >= st_.pct + charged) {   // strict: full / empty plateau
        life_reset();
        life_save();
      } else if (known) {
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
    } else if (p > pct_out_ && p >= pct_out_ + charged) {   // strict: full / empty plateau
      // charged (partial charge, or charged while the oven was off): the %
      // goes up to it; the life samples restart (a charge breaks the slope)
      pct_out_ = p;
      life_reset();
      life_save();
      life_out_ = NAN;
    }   // a little above: noise going back up, ignored
    pct_ms_ = now;
  }

  // Charge of the probe (% of the time left, CHARGE_CURVE; or the % sent by
  // the device), NAN if unknown; see pct_update_() / battery_pct_reading().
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
    if (paired) load_results_();
  }

  // Results of the paired device, stored under its MAC (mac_key_)
  uint64_t bound_mac_ = 0;   // MAC the preference objects below are made for
  void bind_results_() {
    // ESPHome allocates a backend per make_preference() and never frees it:
    // made again only when the device (MAC) changes
    if (bound_mac_ == saved.mac && saved.mac != 0) return;
    bound_mac_ = saved.mac;
    life_pref = esphome::global_preferences->make_preference<LifeSaved>(mac_key_("oven_blelife", "v6", saved.mac), true);
    state_pref = esphome::global_preferences->make_preference<StateSaved>(mac_key_("oven_blestate", "v2", saved.mac), true);
    kind_pref = esphome::global_preferences->make_preference<KindSaved>(mac_key_("oven_blekind", "v1", saved.mac), true);
    learn_pref = esphome::global_preferences->make_preference<LearnSaved>(mac_key_("oven_blelearn", "v3", saved.mac), true);
    alarm_pref = esphome::global_preferences->make_preference<AlarmSaved>(mac_key_("oven_blealarm", "v3", saved.mac), true);
  }
  void load_results_() {
    bind_results_();
    LifeSaved l{};
    bool ok = life_pref.load(&l) && l.magic == LIFE_MAGIC && l.mac == saved.mac && l.count <= LIFE_N;
    if (ok) life() = l;
    else life_reset();
    st_ok_ = state_pref.load(&st_) && st_.magic == STATE_MAGIC && st_.mac == saved.mac;
    KindSaved ks{};
    bool kok = kind_pref.load(&ks) && ks.magic == KIND_MAGIC && ks.mac == saved.mac;
    kind = (kok && ks.kind == ADV) ? ADV : K1;
    AlarmSaved al{};
    bool aok = alarm_pref.load(&al) && al.magic == ALARM_MAGIC && al.mac == saved.mac;
    alarm_lo = aok ? al.lo : NAN;
    alarm_hi = aok ? al.hi : NAN;
    armed = alarm_new = false;
    // Learned fields of an unknown device: fixed, no new learning
    learn().reset();
    LearnSaved ls{};
    if (learn_pref.load(&ls) && ls.magic == LEARN_MAGIC && ls.mac == saved.mac) {
      learn().m[0] = ls.m[0];
      learn().m[1] = ls.m[1];
      learn().bat = ls.bat;
      learn().bat_first = ls.bat_first;
      learn().locked = true;
    }
    // Connected time goes on (never below the last life sample)
    act_base_ = st_ok_ ? st_.act : 0;
    act_ms_ = 0;
    if (life().count > 0 && life().t[life().count - 1] > act_base_) act_base_ = life().t[life().count - 1];
  }
  // Results of a forgotten device (FORGET): erased from flash
  void clear_results_() {
    if (saved.mac == 0) return;
    bind_results_();
    LifeSaved l{};
    StateSaved st{};
    KindSaved ks{};
    LearnSaved ls{};
    AlarmSaved al{};
    alarm_pref.save(&al);
    alarm_lo = alarm_hi = NAN;
    life_pref.save(&l);
    state_pref.save(&st);
    kind_pref.save(&ks);
    learn_pref.save(&ls);
    learn().reset();
  }

  void reset_runtime() {
    connected = was_connected = false;
    last_seen_ms = last_data_ms = 0;
    rssi = 0;
    for (auto &t : temps) t = NAN;
    tip_filter_last = amb_filter_last = NAN;
    tip_filter_last_ms = tip_hold_until = 0;
    tip_range = 0;
    tip_last_ok = NAN;
    amb_floor = false;
    level = level_peak = peak_cur_ = -1;
    peak_n_ = 0;
    out_n_ = out_i_ = 0;
    min_sum_ = min_cnt_ = 0;
    rise_n_ = 0;
    frames_ = 0;
    life_out_ = NAN;
    level_smooth = NAN;
    pct_out_ = NAN;
    tr_n_ = tr_i_ = 0;
    rate = NAN;
    pct_direct = false;
    learning = false;
    raw[0] = 0;
    raw_md[0] = 0;
    raw_changed = true;
    relax_until_ = 0;
    company_id = -1;
    addr_random = false;
  }

  // A device chosen for this slot: its results are stored under its MAC, so
  // a device seen before (in this slot or another one) finds its battery
  // history, state, alarm and learned fields again; the device leaving the
  // slot keeps its own (erased only by FORGET).
  void pair(const char *mac, const std::string &name) {
    uint64_t m = mac_parse(mac);
    bool same = paired && m == saved.mac;
    saved.magic = MAGIC;
    saved.mac = m;
    snprintf(saved.name, sizeof(saved.name), "%s", name.c_str());
    paired = saved.mac != 0;
    pref.save(&saved);
    reset_runtime();
    if (!same) fmt = "";
    load_results_();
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

  // Passive sensor frame of this device (ble_adv::decode): first one turns
  // the slot into ADV (no connection: pair_changed, four.yaml disables its
  // client). Battery: the % sent dips when the coin cell sags during the
  // radio burst, so a robust path is used on it (max per minute, 3rd highest
  // of 10, never up, slow drop: level_filter_adv_()), shown after
  // READY_FRAMES measurements.
  void on_sensor(const ble_adv::Reading &rd, const char *hex) {
    if (learn().locked || learning) learn_drop_();   // taken for an unknown device before
    if (kind != ADV) {
      set_kind(ADV);
      reset_runtime();
      pair_changed = true;
    }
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
    data_received_();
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
    bool tip_accepted = true;
    if ((caps == CAP_TIP_AMB || caps == CAP_CH) && !std::isnan(temps[0])) {
      tip_accepted = filter_tip_(temps[0], temps[1]);
    }
    if (tip_accepted) check_alarm_();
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

  // Learned fields dropped (the device turned out to speak a known protocol)
  void learn_drop_() {
    LearnSaved ls{};
    learn_pref.save(&ls);
    learn().reset();
    learning = false;
  }

  // K1 values from its advertisement (ble_adv::k1_adv): a K1 again if it was
  // taken for an unknown device (learned fields dropped, levels restarted:
  // they were a %, connection back)
  void on_k1_adv(const uint8_t *d, size_t n) {
    if (learn().locked || learning) learn_drop_();
    if (kind != K1) {
      set_kind(K1);
      reset_runtime();
      pair_changed = true;   // client enabled again (interval of four.yaml)
    }
    on_data(d, n);
  }

  // Learned from advertisements: a passive device (no connection any more)
  void learn_adv_kind_() {
    auto &L = learn();
    if (L.m[0].ok && L.m[0].src >= 0x10000u && kind != ADV) {
      set_kind(ADV);
      pair_changed = true;
    }
  }

  // Smoothing of a battery % sent by the device (stages 1-2 only)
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
    peak_add_(b, esphome::millis());
    level_smooth = (float) level_peak;   // no stage 3: the % is used as is
  }

  // K1 value of 0xFFF1 (notification or read): raw hex + decoded temperatures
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
    }
    // Ambient (ceramic end): 16.0 °C and below = floor of the sensor
    temps[1] = amb / 10.0f;
    amb_floor = amb <= 160;
    // Tip alarm (out of range of the K1: above ~99 °C / below ~0 °C count too)
    if (tip_range == 0) {
      bool tip_accepted = filter_tip_(temps[0], temps[1]);
      if (tip_accepted) {
        tip_last_ok = temps[0];
        check_alarm_(0);
      }
    } else {
      check_alarm_(tip_range);
    }
    // Bytes 4-5: battery voltage (LTO cell), uint16 LE in 1/100 V
    if (n >= 6) {
      // Back after a gap (charger): relaxation window (see the smoothing comment)
      uint32_t t = esphome::millis();
      bool first_known = last_data_ms == 0 && std::isnan(level_smooth) && st_ok_ && !std::isnan(st_.level);
      if (first_known || (last_data_ms != 0 && t - last_data_ms >= RELAX_GAP_S * 1000UL)) {
        relax_until_ = t + RELAX_S * 1000UL;
        if (relax_until_ == 0) relax_until_ = 1;
      }
      level = (uint16_t) (d[4] | (d[5] << 8));
      level_filter_(level);
      if (level_ready()) {
        // Life samples only once the 10 minutes of the median are there
        if (peak_n_ >= PEAK_N) life_add(level_smooth);
        pct_update_();
      }
    }
    data_received_();
  }

  // A value received: the time since the previous one counts as connected
  // time (act_s()) unless the device was offline in between
  void data_received_() {
    uint32_t now = esphome::millis();
    if (last_data_ms && now - last_data_ms < tmo_s() * 1000UL) act_ms_ += now - last_data_ms;
    act_base_ += act_ms_ / 1000;   // whole seconds moved over: act_ms_ never wraps
    act_ms_ %= 1000;
    last_data_ms = now;
  }
};

static Probe P[N_PROBES];

// ---- Received data (probe page section): the last FRAMES_N distinct frames
// of each slot (decoded or not, manufacturer data included), newest first,
// with their time; sampled every second (frames_sample, four.yaml)
static const int FRAMES_N = 10;
struct FrameLog {
  uint64_t mac;                 // device the lines belong to (cleared when it changes)
  int n, head;
  char line[FRAMES_N][128];
  char last_raw[112], last_md[112];
};
EXT_RAM_BSS_ATTR static FrameLog frames_[N_PROBES];   // ~1.5 kB per slot, PSRAM
static inline void frames_push_(FrameLog &f, const char *stamp, const char *hex) {
  snprintf(f.line[f.head], sizeof(f.line[0]), "%s%s%s", stamp, stamp[0] ? "  " : "", hex);
  f.head = (f.head + 1) % FRAMES_N;
  if (f.n < FRAMES_N) f.n++;
}
static inline void frames_sample(int s, const char *stamp) {
  FrameLog &f = frames_[s];
  Probe &pr = P[s];
  if (f.mac != pr.saved.mac || !pr.paired) {   // another device: start again
    memset(&f, 0, sizeof(f));
    f.mac = pr.paired ? pr.saved.mac : 0;
    return;
  }
  if (pr.raw[0] && strcmp(pr.raw, f.last_raw) != 0) {
    snprintf(f.last_raw, sizeof(f.last_raw), "%s", pr.raw);
    frames_push_(f, stamp, pr.raw);
  }
  if (pr.raw_md[0] && strcmp(pr.raw_md, f.last_md) != 0 && strcmp(pr.raw_md, pr.raw) != 0) {
    snprintf(f.last_md, sizeof(f.last_md), "%s", pr.raw_md);
    frames_push_(f, stamp, pr.raw_md);
  }
}
// Lines of a slot, newest first ("" if none)
static inline void frames_text(int s, char *out, size_t n) {
  const FrameLog &f = frames_[s];
  size_t len = 0;
  out[0] = 0;
  for (int k = 0; k < f.n && len < n - 1; k++) {
    const char *l = f.line[(f.head - 1 - k + FRAMES_N) % FRAMES_N];
    len += snprintf(out + len, n - len, "%s%s", k ? "\n" : "", l);
  }
}
// Slot shown on each row under the gauge (main screen): tap -> that slot
static int main_row_slot[2] = {0, 1};
static int main_front = 0;   // row in view (the touch zone opens its slot)

// ---- All slots --------------------------------------------------------------
static inline void ignore_load();
static inline void later_load();
static inline void load() {
  for (int i = 0; i < N_PROBES; i++) P[i].load(i);
  ignore_load();
  later_load();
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
// ---- Advertisements (main loop, shared with the screen: kept cheap) ---------
// Address compared as an integer (ESPBTDevice::address_uint64(), same order as
// the saved pairings): no text formatting per advertisement.
static inline int slot_of_addr(uint64_t a) {
  for (int i = 0; i < N_PROBES; i++)
    if (P[i].paired && P[i].saved.mac == a) return i;
  return -1;
}
// Seen: presence, signal and address type of a paired device
static inline void on_adv_slot(int s, int r, bool random_addr) {
  P[s].last_seen_ms = esphome::millis();
  P[s].rssi = r;
  P[s].addr_random = random_addr;
}
// Manufacturer of a device (oui.h): from its public address, else from the
// company id of its manufacturer data (company < 0: none); nullptr if unknown
static inline const char *vendor_of(uint64_t mac, bool random_addr, int company) {
  const char *v = random_addr ? nullptr : oui::vendor(mac);
  if (v == nullptr && company >= 0) v = oui::company((uint16_t) company);
  return v;
}
// Company id of manufacturer data, -1 when it is not one: the device's own
// address split as "company id + data" (K1...), or the 0xFFFF test value
static inline int company_of(uint16_t company, const uint8_t *d, size_t n, uint64_t mac) {
  if (company == 0xFFFF || ble_adv::mac_prefix_len(company, d, n, mac) == 4) return -1;
  return company;
}
// "K1, Telink Semiconductor": protocol and manufacturer, either may be absent
static inline void proto_vendor(char *out, size_t n, const char *fmt, uint64_t mac, bool random_addr, int company) {
  const char *v = vendor_of(mac, random_addr, company);
  bool f = fmt != nullptr && fmt[0];
  if (f && v) snprintf(out, n, "%s, %s", fmt, v);
  else snprintf(out, n, "%s", f ? fmt : (v ? v : ""));
}
// Service data of a paired device: known sensor format, else learning
static inline bool on_service_data_slot(int s, uint16_t uuid, const uint8_t *d, size_t n) {
  ble_adv::Reading rd;
  if (!ble_adv::decode(uuid, d, n, rd)) {
    // Unknown device (no known protocol, nothing from a connection): its
    // advertisement data is learned
    if (P[s].learning || P[s].learn().m[0].ok || (!P[s].connected && !P[s].fresh())) {
      // the device's address at the start (if sent) is not learned
      size_t k = ble_adv::mac_prefix_len(-1, d, n, P[s].saved.mac);
      char pre[16];
      snprintf(pre, sizeof(pre), "SD %04X:", uuid);
      P[s].learn_frame(0x20000u | uuid, d, n, pre, k);
      P[s].learn_adv_kind_();
    }
    return false;
  }
  char pre[8], hex[sizeof(P[s].raw)];
  snprintf(pre, sizeof(pre), "%04X:", uuid);
  hex_dump(hex, sizeof(hex), pre, d, n);
  P[s].on_sensor(rd, hex);
  return true;
}
// Prefix of a manufacturer-data frame shown (received data, proposal
// message): the whole frame is always shown. The two "company" bytes and the
// first four of the data being the device's own address (K1...): no company
// id, the two bytes in their order ("MD: 20 22" + " 07 22 05 E1 ..."); else
// the company id and its name when known ("MD 012D Sony:").
static inline void md_prefix(char *pre, size_t pn, uint16_t company, const uint8_t *d, size_t n, uint64_t mac) {
  if (ble_adv::mac_prefix_len(company, d, n, mac) == 4) {
    snprintf(pre, pn, "MD: %02X %02X", company & 0xFF, company >> 8);
    return;
  }
  const char *v = company == 0xFFFF ? nullptr : oui::company(company);
  if (v != nullptr) snprintf(pre, pn, "MD %04X %s:", company, v);
  else snprintf(pre, pn, "MD %04X:", company);
}

// Manufacturer data of a paired device (BBQ thermometers broadcasting their
// probes: iBBQ, Combustion), else learning
static inline bool on_manufacturer_data_slot(int s, uint16_t company, const uint8_t *d, size_t n) {
  int cid = company_of(company, d, n, P[s].saved.mac);
  if (cid >= 0) P[s].company_id = cid;   // its maker (shown when the address is random)
  if (ble_adv::k1_adv(company, d, n, P[s].saved.mac)) {
    P[s].on_k1_adv(d + 4, n - 4);   // the K1 frame after the address
    return true;
  }
  ble_adv::Reading rd;
  if (!ble_adv::decode_mfr(company, d, n, P[s].saved.mac, rd)) {
    char pre[48];
    md_prefix(pre, sizeof(pre), company, d, n, P[s].saved.mac);
    hex_dump(P[s].raw_md, sizeof(P[s].raw_md), pre, d, n);
    if (P[s].learning || P[s].learn().m[0].ok || (!P[s].connected && !P[s].fresh())) {
      // the device's address at the start (if sent) is not learned
      size_t k = ble_adv::mac_prefix_len(company, d, n, P[s].saved.mac);
      P[s].learn_frame(0x10000u | company, d, n, pre, k);
      P[s].learn_adv_kind_();
    }
    return false;
  }
  char pre[48], hex[sizeof(P[s].raw)];
  md_prefix(pre, sizeof(pre), company, d, n, P[s].saved.mac);
  hex_dump(hex, sizeof(hex), pre, d, n);
  P[s].on_sensor(rd, hex);
  return true;
}
// ---- Alarm message (tip alarm, reminder): top layer, over any page, until touched
static lv_obj_t *alarm_box_ = nullptr;
static std::function<void()> alarm_ok_;       // OK pressed (four.yaml: ring stopped)
static std::function<void()> alarm_closed_;   // message gone, touched or replaced (reminders); once
// Picture at the right (reminders.h): frames shown in turn every delay_ms
static lv_timer_t *alarm_anim_ = nullptr;
static const lv_image_dsc_t *alarm_frames_ = nullptr;
static int alarm_n_ = 0, alarm_frame_ = 0;
static inline void alarm_close() {
  if (alarm_anim_ != nullptr) {
    lv_timer_delete(alarm_anim_);
    alarm_anim_ = nullptr;
  }
  if (alarm_box_ != nullptr) {
    // hidden at once: never drawn again, so its picture may be freed now
    lv_obj_set_hidden(alarm_box_, true);
    lv_obj_delete_async(alarm_box_);   // may be called from its own click event
    alarm_box_ = nullptr;
  }
  alarm_frames_ = nullptr;
  if (alarm_closed_) {
    auto f = std::move(alarm_closed_);
    alarm_closed_ = nullptr;
    f();
  }
}
static void alarm_anim_cb_(lv_timer_t *t) {
  if (alarm_frames_ == nullptr || alarm_n_ < 2) return;
  alarm_frame_ = (alarm_frame_ + 1) % alarm_n_;
  lv_image_set_src((lv_obj_t *) lv_timer_get_user_data(t), &alarm_frames_[alarm_frame_]);
}
// frames / n_frames / delay_ms: optional picture (at most 112 x 112) at the
// right of the texts; animated when n_frames > 1
static inline void alarm_show(const char *title, const char *sub, const char *ok, const lv_font_t *f_title,
                              const lv_font_t *f_sub, const lv_font_t *f_icon,
                              const lv_image_dsc_t *frames = nullptr, int n_frames = 0, uint32_t delay_ms = 0) {
  alarm_close();
  const bool pic = frames != nullptr && n_frames > 0;
  const int32_t text_w = pic ? 268 : 388;   // text column (left of the picture)
  const int32_t text_x = pic ? -60 : 0;     // its center, from the card center
  lv_obj_t *bg = lv_obj_create(lv_layer_top());   // dims the page, catches the touches
  alarm_box_ = bg;
  lv_obj_remove_style_all(bg);
  lv_obj_set_size(bg, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(bg, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(bg, LV_OPA_70, 0);
  lv_obj_set_clickable(bg, true);
  // Any touch on the screen acknowledges: ring stopped, message closed
  lv_obj_add_event_cb(bg, [](lv_event_t *) {
    alarm_close();
    if (alarm_ok_) alarm_ok_();
  }, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *card = lv_obj_create(bg);
  lv_obj_remove_style_all(card);
  lv_obj_set_clickable(card, false);   // a touch on it reaches bg
  lv_obj_set_size(card, 420, 200);
  lv_obj_center(card);
  lv_obj_set_style_radius(card, 18, 0);
  lv_obj_set_style_bg_color(card, lv_color_hex(0x1A1214), 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(card, 2, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(0xFF5A5A), 0);
  lv_obj_set_scrollable(card, false);
  lv_obj_t *ic = lv_label_create(card);
  label_set(ic, LV_SYMBOL_BELL);
  lv_obj_set_style_text_font(ic, f_icon, 0);
  lv_obj_set_style_text_color(ic, lv_color_hex(0xFF5A5A), 0);
  lv_obj_align(ic, LV_ALIGN_TOP_MID, text_x, 16);
  lv_obj_t *t = lv_label_create(card);
  label_set(t, title);
  lv_obj_set_style_text_font(t, f_title, 0);
  lv_obj_set_style_text_color(t, lv_color_hex(0xFFFFFF), 0);
  lv_obj_set_width(t, text_w);   // two lines at most (reminder text, reminders.h)
  lv_obj_set_style_max_height(t, 2 * lv_font_get_line_height(f_title), 0);
  lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(t, LV_ALIGN_TOP_MID, text_x, 56);
  if (pic) {   // picture centered in a 112 x 112 square at the top right
    lv_obj_t *im = lv_image_create(card);
    lv_image_set_src(im, &frames[0]);
    lv_obj_align(im, LV_ALIGN_TOP_RIGHT, -16 - (112 - (int32_t) frames[0].header.w) / 2,
                 18 + (112 - (int32_t) frames[0].header.h) / 2);
    alarm_frames_ = frames;
    alarm_n_ = n_frames;
    alarm_frame_ = 0;
    if (n_frames > 1) alarm_anim_ = lv_timer_create(alarm_anim_cb_, delay_ms, im);
  }
  lv_obj_t *st = lv_label_create(card);
  label_set(st, sub);
  lv_obj_set_style_text_font(st, f_sub, 0);
  lv_obj_set_style_text_color(st, lv_color_hex(0xC9CDD6), 0);
  lv_obj_update_layout(t);    // title height known: the subtitle goes under it
  lv_obj_align_to(st, t, LV_ALIGN_OUT_BOTTOM_MID, 0, 16);
  lv_obj_t *b = lv_button_create(card);
  lv_obj_set_size(b, 300, 44);
  lv_obj_align(b, LV_ALIGN_BOTTOM_MID, 0, -14);
  lv_obj_set_style_radius(b, 22, 0);
  lv_obj_set_style_bg_color(b, lv_color_hex(0xE0263A), 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_t *bl = lv_label_create(b);
  label_set(bl, ok);
  lv_obj_set_style_text_font(bl, f_sub, 0);
  lv_obj_set_style_text_color(bl, lv_color_hex(0xFFFFFF), 0);
  lv_obj_center(bl);
  lv_obj_add_event_cb(b, [](lv_event_t *) {
    alarm_close();
    if (alarm_ok_) alarm_ok_();
  }, LV_EVENT_CLICKED, nullptr);
}
static inline bool alarm_shown() { return alarm_box_ != nullptr; }

// ---- Discovery of new devices ------------------------------------------------
// While a slot is free, listening stays on (active scan: names) and a device
// that is supported (known name family, or a frame one of the decoders reads),
// not paired and not ignored is proposed: ADD (first free slot) or IGNORE
// (address remembered, "oven_bleignore_v1", erased by a factory reset).
static inline int free_slot() {
  for (int i = 0; i < N_PROBES; i++)
    if (!P[i].paired) return i;
  return -1;
}
static const int IGNORE_N = 8;
static const uint32_t IGNORE_MAGIC = 0x49474E31;   // "IGN1"
struct IgnoreSaved {
  uint32_t magic;
  uint8_t n;
  uint64_t mac[IGNORE_N];
};
static IgnoreSaved ignore_{};
static esphome::ESPPreferenceObject ignore_pref_;
static inline void ignore_load() {
  ignore_pref_ = esphome::global_preferences->make_preference<IgnoreSaved>(esphome::fnv1_hash("oven_bleignore_v1"), true);
  if (!ignore_pref_.load(&ignore_) || ignore_.magic != IGNORE_MAGIC || ignore_.n > IGNORE_N) ignore_ = IgnoreSaved{};
}
static inline bool ignored(uint64_t mac) {
  for (int i = 0; i < ignore_.n; i++)
    if (ignore_.mac[i] == mac) return true;
  return false;
}
static inline void later_remove(uint64_t mac);
static inline void ignore(uint64_t mac) {
  later_remove(mac);
  if (ignored(mac)) return;
  if (ignore_.n == IGNORE_N) {   // full: the oldest goes
    for (int i = 1; i < IGNORE_N; i++) ignore_.mac[i - 1] = ignore_.mac[i];
    ignore_.n--;
  }
  ignore_.magic = IGNORE_MAGIC;
  ignore_.mac[ignore_.n++] = mac;
  ignore_pref_.save(&ignore_);
}
// Proposed devices left without an answer (DISC_TIMEOUT_S): remembered
// ("oven_blelater_v1", erased by a factory reset) and listed first in the scan
// results of the probe page, to be paired later with one tap. Not proposed
// again by a message. Removed once paired or ignored; full: the oldest goes.
static const int LATER_N = 8;
static const uint32_t LATER_MAGIC = 0x4C415431;   // "LAT1"
struct LaterSaved {
  uint32_t magic;
  uint8_t n;
  uint64_t mac[LATER_N];
  char name[LATER_N][32];   // as cand_name_
};
static LaterSaved later_{};
static esphome::ESPPreferenceObject later_pref_;
static inline void later_load() {
  later_pref_ = esphome::global_preferences->make_preference<LaterSaved>(esphome::fnv1_hash("oven_blelater_v1"), true);
  if (!later_pref_.load(&later_) || later_.magic != LATER_MAGIC || later_.n > LATER_N) later_ = LaterSaved{};
}
static inline int later_index(uint64_t mac) {
  for (int i = 0; i < later_.n; i++)
    if (later_.mac[i] == mac) return i;
  return -1;
}
static inline void later_save_() {
  later_.magic = LATER_MAGIC;
  later_pref_.save(&later_);
}
static inline void later_remove(uint64_t mac) {
  int k = later_index(mac);
  if (k < 0) return;
  for (int i = k + 1; i < later_.n; i++) {
    later_.mac[i - 1] = later_.mac[i];
    memcpy(later_.name[i - 1], later_.name[i], sizeof(later_.name[0]));
  }
  later_.n--;
  memset(later_.name[later_.n], 0, sizeof(later_.name[0]));   // same bytes for the same list
  later_.mac[later_.n] = 0;
  later_save_();
}
static inline void later_add(uint64_t mac, const char *name) {
  later_remove(mac);   // already there: moved to the end (newest)
  if (later_.n == LATER_N) later_remove(later_.mac[0]);
  later_.mac[later_.n] = mac;
  memset(later_.name[later_.n], 0, sizeof(later_.name[0]));
  snprintf(later_.name[later_.n], sizeof(later_.name[0]), "%s", name);
  later_.n++;
  later_save_();
}
// New scan of the probe page: these devices first, newest on top
static inline void later_seed() {
  for (int i = later_.n - 1; i >= 0; i--) {
    char m[18];
    mac_format(later_.mac[i], m);
    ble_scan::add_later(m, later_.name[i]);
  }
}

// Protocol of a supported name family (case-insensitive "contains"), nullptr if none
static inline const char *name_family(const std::string &nm) {
  struct Fam { const char *part, *proto; };
  static const Fam FAM[] = {{"k1-bt", "K1"},   {"ibbq", "iBBQ"},           {"ibt-", "iBBQ"},
                            {"inkbird", "iBBQ"}, {"meater", "MEATER"},     {"igrill", "Weber iGrill"},
                            {"weber", "Weber iGrill"}, {"combustion", "Combustion"}};
  for (const Fam &f : FAM) {
    size_t lf = strlen(f.part);
    for (size_t i = 0; i + lf <= nm.size(); i++)
      if (strncasecmp(nm.c_str() + i, f.part, lf) == 0) return f.proto;
  }
  return nullptr;
}
static inline bool name_supported(const std::string &nm) { return name_family(nm) != nullptr; }
// Candidate waiting for an answer (one at a time)
static uint64_t cand_mac_ = 0;
static char cand_name_[32] = "";
static bool cand_shown_ = false;
static inline bool discovery_on() { return free_slot() >= 0 && cand_mac_ == 0; }
// Cost bound of the discovery (main loop, shared with the screen): at most
// DISC_PER_S devices examined per second, and the last DISC_NO_N devices found
// unsupported are not examined again
static const int DISC_PER_S = 15, DISC_NO_N = 32;
static uint64_t disc_no_[DISC_NO_N] = {};
static int disc_no_i_ = 0;
static inline bool disc_check(uint64_t a) {
  if (!discovery_on() || ignored(a) || later_index(a) >= 0) return false;
  for (uint64_t x : disc_no_)
    if (x == a) return false;
  static uint32_t win = 0;
  static int cnt = 0;
  uint32_t now = esphome::millis();
  if (now - win >= 1000) {
    win = now;
    cnt = 0;
  }
  return ++cnt <= DISC_PER_S;
}
static inline void disc_unsupported(uint64_t a) {
  disc_no_[disc_no_i_] = a;
  disc_no_i_ = (disc_no_i_ + 1) % DISC_NO_N;
}
// Protocol recognised and last advertisement frame of the candidate (shown
// in the proposal message, the frame updated live: cand_frame())
static char cand_fmt_[24] = "";
static char cand_frame_[100] = "";
static lv_obj_t *disc_frame_lbl_ = nullptr;
static inline void disc_frame_text_(char *out, size_t n) {
  if (cand_frame_[0]) snprintf(out, n, tr(S_FMT_DISC_FRAME), cand_frame_);
  else snprintf(out, n, "%s", tr(S_DISC_NO_FRAME));
}
static inline void cand_frame(const char *pre, const uint8_t *d, size_t n) {
  char hx[sizeof(cand_frame_)];
  hex_dump(hx, sizeof(hx), pre, d, n);
  if (strcmp(hx, cand_frame_) == 0) return;
  snprintf(cand_frame_, sizeof(cand_frame_), "%s", hx);
  if (disc_frame_lbl_ != nullptr) {
    char t[140];
    disc_frame_text_(t, sizeof(t));
    label_set(disc_frame_lbl_, t);
  }
}
static bool cand_random_ = false;   // candidate's address random: no manufacturer
static int cand_company_ = -1;      // candidate's company id (manufacturer data), -1 = none
static inline void discover(uint64_t m, const std::string &name, const char *fmt, bool random_addr) {
  if (!discovery_on() || slot_of_addr(m) >= 0) return;
  if (m == 0 || ignored(m)) return;
  cand_mac_ = m;
  cand_random_ = random_addr;
  cand_company_ = -1;
  // fmt: decoder's format, or "" when recognised by the name (its family)
  const char *proto = fmt[0] ? fmt : name_family(name);
  snprintf(cand_fmt_, sizeof(cand_fmt_), "%s", proto != nullptr ? proto : "?");
  cand_frame_[0] = 0;
  std::string n = ble_scan::clean(name);
  if (n.empty()) n = cand_fmt_;   // passive sensor without a name: its format
  snprintf(cand_name_, sizeof(cand_name_), "%s", n.c_str());
  cand_shown_ = false;
}
static inline bool candidate_waiting() { return cand_mac_ != 0 && !cand_shown_; }

// Proposal message (top layer, over any page): title, name + address, ADD / IGNORE
static lv_obj_t *disc_box_ = nullptr;
static std::function<void(bool)> disc_answer_;   // true = add
// No answer within DISC_TIMEOUT_S: closed, the device is remembered for later
// (later_add(): listed first in the scan results of the probe page)
static const int DISC_TIMEOUT_S = 15;
static lv_timer_t *disc_timer_ = nullptr;
static lv_obj_t *disc_ign_lbl_ = nullptr;
static int disc_left_ = 0;
static const char *disc_ign_txt_ = "";
static inline void disc_close() {
  if (disc_timer_ != nullptr) {
    lv_timer_delete(disc_timer_);
    disc_timer_ = nullptr;
  }
  if (disc_box_ != nullptr) {
    lv_obj_delete_async(disc_box_);
    disc_box_ = nullptr;
  }
  disc_ign_lbl_ = nullptr;
  disc_frame_lbl_ = nullptr;
}
static void disc_tick_(lv_timer_t *) {
  if (--disc_left_ > 0) {   // countdown on the IGNORE button
    char t[40];
    snprintf(t, sizeof(t), "%s (%d)", disc_ign_txt_, disc_left_);
    if (disc_ign_lbl_ != nullptr) label_set(disc_ign_lbl_, t);
    return;
  }
  // no answer: remembered for a later pairing from the probe page
  if (cand_mac_ != 0) later_add(cand_mac_, cand_name_);
  cand_mac_ = 0;
  cand_shown_ = false;
  disc_close();
}
static inline bool disc_shown() { return disc_box_ != nullptr; }
static void disc_btn_(lv_event_t *e) {
  bool add = (bool) (intptr_t) lv_event_get_user_data(e);
  disc_close();
  if (disc_answer_) disc_answer_(add);
}
static inline void disc_show(const char *title, const char *add_txt, const char *ign_txt, const lv_font_t *f_title,
                             const lv_font_t *f_sub, const lv_font_t *f_small, const lv_font_t *f_icon) {
  disc_close();
  cand_shown_ = true;
  lv_obj_t *bg = lv_obj_create(lv_layer_top());
  disc_box_ = bg;
  lv_obj_remove_style_all(bg);
  lv_obj_set_size(bg, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(bg, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(bg, LV_OPA_60, 0);
  lv_obj_set_clickable(bg, true);   // the page under it is not touched
  lv_obj_t *card = lv_obj_create(bg);
  lv_obj_remove_style_all(card);
  lv_obj_set_size(card, 440, 280);
  lv_obj_center(card);
  lv_obj_set_style_radius(card, 18, 0);
  lv_obj_set_style_bg_color(card, lv_color_hex(0x161920), 0);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(card, 2, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(0x5A9BFF), 0);
  lv_obj_set_scrollable(card, false);
  lv_obj_t *ic = lv_label_create(card);
  label_set(ic, LV_SYMBOL_BLUETOOTH);
  lv_obj_set_style_text_font(ic, f_icon, 0);
  lv_obj_set_style_text_color(ic, lv_color_hex(0x5A9BFF), 0);
  lv_obj_align(ic, LV_ALIGN_TOP_MID, 0, 14);
  lv_obj_t *t = lv_label_create(card);
  label_set(t, title);
  lv_obj_set_style_text_font(t, f_title, 0);
  lv_obj_set_style_text_color(t, lv_color_hex(0xFFFFFF), 0);
  lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 54);
  char sub[64], m[18];
  mac_format(cand_mac_, m);
  snprintf(sub, sizeof(sub), "%s   %s", cand_name_, m);
  lv_obj_t *st = lv_label_create(card);
  label_set(st, sub);
  lv_obj_set_style_text_font(st, f_sub, 0);
  lv_obj_set_style_text_color(st, lv_color_hex(0xC9CDD6), 0);
  lv_obj_align(st, LV_ALIGN_TOP_MID, 0, 88);
  // Protocol recognised and manufacturer (address), then the last frame
  // received (2 lines at most)
  char pv[56], pr[80];
  proto_vendor(pv, sizeof(pv), cand_fmt_, cand_mac_, cand_random_, cand_company_);
  snprintf(pr, sizeof(pr), tr(S_FMT_DISC_PROTO), pv);
  lv_obj_t *pl = lv_label_create(card);
  label_set(pl, pr);
  lv_obj_set_style_text_font(pl, f_small, 0);
  lv_obj_set_style_text_color(pl, lv_color_hex(0x9AA0AD), 0);
  lv_obj_align(pl, LV_ALIGN_TOP_MID, 0, 116);
  char fr[140];
  disc_frame_text_(fr, sizeof(fr));
  lv_obj_t *fl = lv_label_create(card);
  label_set(fl, fr);
  lv_obj_set_width(fl, 410);
  lv_label_set_long_mode(fl, LV_LABEL_LONG_MODE_WRAP);
  lv_obj_set_style_text_align(fl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_max_height(fl, 2 * lv_font_get_line_height(f_small) + 4, 0);
  lv_obj_set_style_text_font(fl, f_small, 0);
  lv_obj_set_style_text_color(fl, lv_color_hex(0x7D8391), 0);
  lv_obj_align(fl, LV_ALIGN_TOP_MID, 0, 138);
  disc_frame_lbl_ = fl;
  for (int k = 0; k < 2; k++) {
    bool add = k == 1;
    lv_obj_t *bt = lv_button_create(card);
    lv_obj_set_size(bt, 180, 48);
    lv_obj_align(bt, add ? LV_ALIGN_BOTTOM_RIGHT : LV_ALIGN_BOTTOM_LEFT, add ? -16 : 16, -16);
    lv_obj_set_style_radius(bt, 24, 0);
    lv_obj_set_style_shadow_width(bt, 0, 0);
    lv_obj_set_style_bg_color(bt, lv_color_hex(add ? 0x2F6FD6 : 0x2A2F3A), 0);
    lv_obj_t *bl = lv_label_create(bt);
    if (add) {
      label_set(bl, add_txt);
    } else {   // IGNORE, with the countdown (disc_tick_())
      char txt[40];
      snprintf(txt, sizeof(txt), "%s (%d)", ign_txt, DISC_TIMEOUT_S);
      label_set(bl, txt);
      disc_ign_lbl_ = bl;
    }
    lv_obj_set_style_text_font(bl, f_sub, 0);
    lv_obj_set_style_text_color(bl, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(bl);
    lv_obj_add_event_cb(bt, disc_btn_, LV_EVENT_CLICKED, (void *) (intptr_t) add);
  }
  disc_ign_txt_ = ign_txt;
  disc_left_ = DISC_TIMEOUT_S;
  disc_timer_ = lv_timer_create(disc_tick_, 1000, nullptr);
}
// Answer: added to the first free slot, or ignored for good
static inline int disc_apply(bool add) {
  int slot = -1;
  if (cand_mac_ != 0) {
    if (add && (slot = free_slot()) >= 0) {
      char m[18];
      mac_format(cand_mac_, m);
      P[slot].pair(m, cand_name_);
      later_remove(cand_mac_);
    } else {
      ignore(cand_mac_);
    }
  }
  cand_mac_ = 0;
  cand_shown_ = false;
  return slot;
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
// Top-bar icon: the best state of all slots
static inline State best_state() {
  auto rank = [](State s) { return s == CONNECTED ? 3 : (s == LOST ? 2 : (s == SEARCHING ? 1 : 0)); };
  State best = NONE;
  for (auto &p : P) if (rank(p.state()) > rank(best)) best = p.state();
  return best;
}

// ---- Device list (scan results panel), built in C++ --------------------------
// Scrolling list with one large (finger-sized) row per named device, created
// as devices are found. Tapping a row pairs the device to the slot shown on
// the page (sel); the list stays open (closed only by the user, which stops
// the scan). A device already in a slot is not paired again.
static lv_obj_t *panel_ = nullptr, *list_ = nullptr;
static const lv_font_t *name_font_ = nullptr, *info_font_ = nullptr;
static int row_h_ = 46;
static const size_t MAX_ROWS = 20;   // devices listed (the first ones found)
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
  // Already in a slot: nothing to do (paired again, the device of the slot
  // shown would only be disconnected and reconnected)
  if (s >= 0) return;
  P[sel].pair(rows[i].mac, rows[i].dev_name);
  later_remove(mac_parse(rows[i].mac));
  // The scan goes on (list kept open): stopped only by the user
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
  lv_obj_set_scroll_on_focus(r.btn, true);
  lv_obj_add_event_cb(r.btn, row_clicked, LV_EVENT_CLICKED, (void *) (intptr_t) i);
  r.name = lv_label_create(r.btn);
  lv_obj_set_style_text_font(r.name, name_font_, LV_PART_MAIN);
  lv_obj_set_style_text_color(r.name, lv_color_hex(0xE8EAF0), LV_PART_MAIN);
  lv_obj_align(r.name, LV_ALIGN_LEFT_MID, 16, 0);
  r.info = lv_label_create(r.btn);
  lv_obj_set_style_text_font(r.info, info_font_, LV_PART_MAIN);
  lv_obj_set_style_text_color(r.info, lv_color_hex(0x7D8391), LV_PART_MAIN);
  lv_obj_align(r.info, LV_ALIGN_RIGHT_MID, -16, 0);
  label_set(r.name, "");
  label_set(r.info, "");
  rows.push_back(r);
  return rows.back();
}

// Fills the list from the scan (named devices); the device of the slot shown
// in the accent color, the other slots' devices tagged with their slot and
// dimmed. Rows beyond the current list are hidden, never deleted.
static inline void rows_update(uint32_t accent) {
  if (list_ == nullptr) return;
  auto v = ble_scan::device_list();
  if (v.size() > MAX_ROWS) v.resize(MAX_ROWS);   // rows are kept: bounded number
  while (rows.size() < v.size()) row_add();
  for (size_t i = 0; i < rows.size(); i++) {
    Row &r = rows[i];
    if (i < v.size()) {
      const ble_scan::Device *d = v[i];   // named (device_list())
      std::string nm = ble_scan::clean(d->name);
      int s = slot_of(d->mac);
      char info[64], tag[24] = "", sig[12];
      if (s >= 0) snprintf(tag, sizeof(tag), tr(S_FMT_BLE_IN_SLOT), s + 1);
      else if (d->later) snprintf(tag, sizeof(tag), "%s", tr(S_BLE_LATER));   // proposed earlier
      if (d->rssi == ble_scan::NOT_HEARD) snprintf(sig, sizeof(sig), "--");
      else snprintf(sig, sizeof(sig), "%d dBm", d->rssi);
      snprintf(info, sizeof(info), "%s%s%s   %s", tag, tag[0] ? "   " : "", sig, d->mac);
      label_set(r.name, nm.c_str());
      label_set(r.info, info);
      lv_color_t c = lv_color_hex(s == sel ? accent : (s >= 0 ? 0x5A606C : 0xE8EAF0));
      if (!lv_color_eq(lv_obj_get_style_text_color(r.name, LV_PART_MAIN), c))   // no restyle every second
        lv_obj_set_style_text_color(r.name, c, LV_PART_MAIN);
      snprintf(r.mac, sizeof(r.mac), "%s", d->mac);
      r.dev_name = d->name;
      lv_obj_set_hidden(r.btn, false);
    } else {
      r.mac[0] = 0;
      lv_obj_set_hidden(r.btn, true);
    }
  }
}

}  // namespace ble_probe
