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
    if (!d.name.empty()) v.push_back(&d);
  for (auto &d : devices)
    if (d.name.empty()) v.push_back(&d);
  return v;
}

}  // namespace ble_scan

// =============================================================================
// Bluetooth cooking probe (K1-BTS, Shenzhen Kuki Elect), "Sonde Bluetooth" page.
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
// 2 sensors. Bytes 4-5 are not a temperature: they are the voltage of the
// probe's supercapacitor in 1/100 V (EF 00 = 2.39 V; useful range seen
// 1.79-2.56 V), bytes 6-19 are always 0x00 (full spec, 2026-12-01).
// Charge = (V - 1.75) / (2.56 - 1.75), clamped to 0-100 % (battery_pct()).
//
// The paired probe (address + name) is saved in flash. Only one connection
// at a time: the phone app cannot be connected at the same time.
// =============================================================================
namespace ble_probe {

static const uint32_t MAGIC = 0x4B314254;   // "K1BT": valid saved pairing
static const uint32_t GUARD = 0xB1E5AFE5;   // BLE start in progress (crash guard)
static const int N_TEMPS = 3;

struct Saved {
  uint32_t magic;
  uint64_t mac;      // MSB first, as ble_client expects (20:22:07:22:05:E1 -> 0x2022072205E1)
  char name[24];
};

static Saved saved{};
static bool paired = false;
static bool connected = false;
static bool was_connected = false;   // connected at least once since boot
static bool monitoring = false;      // BLE on and continuous scan running
static bool guard_tripped = false;   // the previous BLE start crashed: no auto start
static bool pair_changed = false;    // pairing changed from the page: to save / apply
static uint32_t last_seen_ms = 0;    // last advertisement of the probe
static uint32_t last_data_ms = 0;    // last value received (notify or read)
static int rssi = 0;
static float temps[N_TEMPS] = {NAN, NAN, NAN};   // [2] unused (see volts)
static float volts = NAN;   // supercapacitor voltage (bytes 4-5)
// Out-of-range sensors: tip_range -1 = below ~0 °C, +1 = above ~99 °C,
// 0 = valid; amb_floor = ambient at the 16 °C floor of its sensor
static int8_t tip_range = 0;
static float tip_last_ok = NAN;
static bool amb_floor = false;

// Text of a probe temperature (i = 0 tip, 1 ambient): "21.8°", "<0°",
// ">99°", "<16°", "--" (no value). Glyphs exist in temp_60 and the txt fonts.
static inline void temp_text(int i, char *b, size_t n) {
  if (i == 0 && tip_range < 0)       snprintf(b, n, "<0°");
  else if (i == 0 && tip_range > 0)  snprintf(b, n, ">99°");
  else if (std::isnan(temps[i]))     snprintf(b, n, "--");
  else if (i == 1 && amb_floor)      snprintf(b, n, "<16°");
  else                               snprintf(b, n, "%.1f°", temps[i]);
}

// ---- Battery life estimate ---------------------------------------------------
// The voltage comes in 0.01 V steps, far coarser than the discharge, so a
// slope fitted on periodic samples stays flat for a long time. Instead, each
// NEW MINIMUM of the voltage is recorded with its time (epoch, NTP): the
// moment the voltage first reaches a lower step is precise, whatever the
// resolution. Going back up by 0.01-0.03 V (noise, temperature) is ignored;
// a rise of 0.04 V or more means the probe was recharged: history restarts.
//
//   rate      = (first minimum - last minimum) / time between them
//   remaining = time to fall from the last minimum to 1.75 V (0 %), minus the
//               time already spent on the current step
//
// First estimate at the first drop after the first value (slightly
// pessimistic: the step before it had started earlier); it gets better with
// each step. If the voltage stays longer than usual on a step, the rate is
// lowered accordingly (the probe is drawing less).
// History (up to 48 steps, 6 h) saved in flash at each new step
// ("oven_blelife_v2"), so the estimate survives a reboot. Not before NTP.
static const float V_EMPTY = 1.75f;
static const int LIFE_N = 48;
static const uint32_t LIFE_KEEP_S = 6 * 3600;   // history kept
static const uint32_t LIFE_MAGIC = 0x4C494632;  // "LIF2"

struct LifeSaved {
  uint32_t magic;
  uint64_t mac;                 // probe the history belongs to
  uint16_t count;               // steps recorded (oldest first)
  uint16_t cv[LIFE_N];          // voltage of the step, in 1/100 V
  uint32_t t[LIFE_N];           // epoch when the step was first reached
};
EXT_RAM_BSS_ATTR static LifeSaved life{};   // in PSRAM
static esphome::ESPPreferenceObject life_pref;

static inline uint32_t epoch_now() {
  time_t t = ::time(nullptr);
  return t > 1700000000 ? (uint32_t) t : 0;   // 0 = clock not set yet (no NTP)
}

static inline void life_save() {
  life.magic = LIFE_MAGIC;
  life.mac = saved.mac;
  life_pref.save(&life);
}

static inline void life_reset() { life.count = 0; }

static inline void life_drop_first() {
  for (int i = 1; i < life.count; i++) {
    life.cv[i - 1] = life.cv[i];
    life.t[i - 1] = life.t[i];
  }
  life.count--;
}

// Each received voltage: records a new minimum (step) with its time
static inline void life_add(float v) {
  uint32_t e = epoch_now();
  if (e == 0) return;
  uint16_t cv = (uint16_t) (v * 100.0f + 0.5f);
  if (life.count > 0) {
    uint16_t last = life.cv[life.count - 1];
    if (cv >= last + 4) {            // recharged: start again from this value
      life_reset();
    } else if (cv >= last) {
      return;                        // same step, or noise going back up
    }
  }
  if (life.count == LIFE_N) life_drop_first();
  life.cv[life.count] = cv;
  life.t[life.count] = e;
  life.count++;
  life_save();                       // a few times per hour at most
}

// Boot (after load()): saved history of the paired probe
static inline void life_load() {
  life_pref = esphome::global_preferences->make_preference<LifeSaved>(esphome::fnv1_hash("oven_blelife_v2"), true);
  LifeSaved l{};
  if (!life_pref.load(&l) || l.magic != LIFE_MAGIC || l.mac != saved.mac || l.count > LIFE_N) return;
  life = l;
}

// Remaining minutes; -1 = not enough data yet (no drop seen)
static inline int life_minutes() {
  uint32_t e = epoch_now();
  if (e == 0 || std::isnan(volts)) return -1;
  // Steps older than 6 h no longer describe the current consumption
  while (life.count > 2 && e - life.t[0] > LIFE_KEEP_S) life_drop_first();
  if (life.count < 2) return -1;
  int k = life.count - 1;
  double dv = (life.cv[0] - life.cv[k]) / 100.0;        // volts lost
  double dt = (double) (life.t[k] - life.t[0]);          // seconds
  if (dv <= 0 || dt <= 0) return -1;
  double step = dt / k;                                  // mean time per step
  double since = (double) (e - life.t[k]);               // on the current step
  // Staying longer than usual on this step: slower discharge than measured
  if (since > step) dt = (double) (e - life.t[0]) - step;
  double rate = dv / dt;                                 // V per second
  double left = (life.cv[k] / 100.0 - V_EMPTY) / rate;   // from the last step
  left -= since < step ? since : step;                   // part of it already spent
  double m = left / 60.0;
  return m < 0 ? 0 : (m > 100000 ? 100000 : (int) m);
}
static char raw[80] = "";   // hex of the last value (up to 26 bytes)
static bool raw_changed = false;
static RTC_NOINIT_ATTR uint32_t boot_guard;
static esphome::ESPPreferenceObject pref;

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

// Boot: saved pairing, and was the previous BLE start a crash?
static inline void load() {
  pref = esphome::global_preferences->make_preference<Saved>(esphome::fnv1_hash("oven_bleprobe_v1"), true);
  Saved s{};
  if (pref.load(&s) && s.magic == MAGIC && s.mac != 0) {
    saved = s;
    saved.name[sizeof(saved.name) - 1] = 0;
    paired = true;
  }
  guard_tripped = boot_guard == GUARD;
  boot_guard = 0;
}
static inline void guard_set() { boot_guard = GUARD; }
static inline void guard_clear() { boot_guard = 0; }

static inline void reset_runtime() {
  connected = was_connected = false;
  last_seen_ms = last_data_ms = 0;
  rssi = 0;
  for (auto &t : temps) t = NAN;
  tip_range = 0;
  tip_last_ok = NAN;
  amb_floor = false;
  volts = NAN;
  raw[0] = 0;
  raw_changed = true;
}

static inline void pair(const char *mac, const std::string &name) {
  saved.magic = MAGIC;
  saved.mac = mac_parse(mac);
  snprintf(saved.name, sizeof(saved.name), "%s", name.c_str());
  paired = saved.mac != 0;
  pref.save(&saved);
  reset_runtime();
  life_reset();
  life_save();
  pair_changed = true;
}
static inline void forget() {
  saved = Saved{};
  paired = false;
  pref.save(&saved);
  reset_runtime();
  life_reset();
  life_save();
  pair_changed = true;
}

// Advertisement seen (scan): presence and signal of the paired probe
static inline void on_adv(const char *mac, int r) {
  if (!paired) return;
  char m[18];
  mac_format(saved.mac, m);
  if (strcasecmp(m, mac) != 0) return;
  last_seen_ms = esphome::millis();
  rssi = r;
}

// Value of 0xFFF1 (notification or read): raw hex + decoded temperatures
static inline void on_data(const uint8_t *d, size_t n) {
  if (n < 4) return;   // empty / short read: ignored (seen right after connecting)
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
  // Bytes 4-5: supercapacitor voltage, uint16 LE in 1/100 V
  if (n >= 6) {
    volts = (uint16_t) (d[4] | (d[5] << 8)) / 100.0f;
    life_add(volts);
  }
  last_data_ms = esphome::millis();
}

// Charge of the probe (%) from the supercapacitor voltage, NAN if unknown
static inline float battery_pct() {
  if (std::isnan(volts)) return NAN;
  float p = (volts - 1.75f) / (2.56f - 1.75f) * 100.0f;
  return p < 0.0f ? 0.0f : (p > 100.0f ? 100.0f : p);
}

// Battery icon (LVGL Montserrat symbols) for a charge in %
static inline const char *battery_icon(float p) {
  if (p >= 80.0f) return LV_SYMBOL_BATTERY_FULL;
  if (p >= 55.0f) return LV_SYMBOL_BATTERY_3;
  if (p >= 30.0f) return LV_SYMBOL_BATTERY_2;
  if (p >= 10.0f) return LV_SYMBOL_BATTERY_1;
  return LV_SYMBOL_BATTERY_EMPTY;
}

enum State : uint8_t { NONE, SEARCHING, CONNECTED, LOST };
static inline State state() {
  if (!paired) return NONE;
  if (connected) return CONNECTED;
  return was_connected ? LOST : SEARCHING;
}

// ---- Device list (scan results panel), built in C++ --------------------------
// Scrolling list with one large (finger-sized) row per named device, created
// as devices are found. Tapping a row pairs the device and closes the panel
// (which also stops the scan, see four.yaml).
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
  pair(rows[i].mac, rows[i].dev_name);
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

// Fills the list from the scan (all devices, unnamed ones in gray); the paired
// probe in the accent color. Rows beyond the current list are hidden, never deleted.
static inline void rows_update(uint32_t accent) {
  if (list_ == nullptr) return;
  auto v = ble_scan::device_list();
  char pm[18] = "";
  if (paired) mac_format(saved.mac, pm);
  while (rows.size() < v.size()) row_add();
  for (size_t i = 0; i < rows.size(); i++) {
    Row &r = rows[i];
    if (i < v.size()) {
      const ble_scan::Device *d = v[i];
      bool named = !d->name.empty();
      std::string nm = named ? ble_scan::clean(d->name) : std::string(tr(S_BLE_UNNAMED));
      char info[40];
      snprintf(info, sizeof(info), "%d dBm   %s", d->rssi, d->mac);
      if (strcmp(lv_label_get_text(r.name), nm.c_str()) != 0) lv_label_set_text(r.name, nm.c_str());
      if (strcmp(lv_label_get_text(r.info), info) != 0) lv_label_set_text(r.info, info);
      bool mine = paired && strcasecmp(pm, d->mac) == 0;
      lv_obj_set_style_text_color(r.name, lv_color_hex(mine ? accent : (named ? 0xE8EAF0 : 0x7D8391)), LV_PART_MAIN);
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
