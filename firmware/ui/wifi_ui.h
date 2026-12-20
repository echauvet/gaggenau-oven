// Wi-Fi page: networks in range, up to 5 remembered networks, connect,
// forget, Wi-Fi off / on. Same look as the Bluetooth probe page.
//
//  - Remembered networks (preference "oven_wifi_v1", flash): SSID +
//    password, 5 at most, plus the firmware's own network if four.yaml has
//    one (secrets.yaml, always kept). All of them are given to ESPHome's Wi-Fi component,
//    which connects to the strongest one in range (fast_connect off).
//  - ESPHome sizes its network list at compile time (four.yaml's networks): at boot,
//    before the Wi-Fi starts (on_boot priority 370), the list is
//    re-allocated for 1 + 5 networks (private member access, as in
//    ota_view.h) and refilled.
//  - Scan while connected: esp_wifi_scan_start(); ESPHome's own handler
//    stores the results (keep_scan_results set at boot), read afterwards.
//  - Wi-Fi off (the page's disconnect button): ESPHome's Wi-Fi disabled, remembered
//    across reboots (preference) so that a boot without any network (no
//    time) can be tried for real. No OTA / Home Assistant meanwhile:
//    turned back on from this page.
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "esp_wifi.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"
#include "lvgl.h"
#include "anim_step.h"   // label_set()
#include "i18n.h"

// Private member access: ESPHome's list of networks (sta_)
namespace wifi_ui_priv {
struct TagSta {
  // StaticVector sized at build time (ESPHome 2026.12+): YAML networks + the
  // slots requested by esphome_ext/captive_portal (one per remembered network)
  typedef esphome::StaticVector<esphome::wifi::WiFiAP, WIFI_NETWORK_COUNT> esphome::wifi::WiFiComponent::*type;
  friend type access(TagSta);
};
template<typename Tag, typename Tag::type M> struct StaStealer {
  friend typename Tag::type access(Tag) { return M; }
};
template struct StaStealer<TagSta, &esphome::wifi::WiFiComponent::sta_>;
}  // namespace wifi_ui_priv

namespace wifi_ui {

using esphome::wifi::WiFiAP;
static constexpr int MAX = 5;   // remembered networks (besides the firmware's)
// Station slots reserved by esphome_ext/captive_portal (request_wifi_network_slots)
static_assert(WIFI_NETWORK_COUNT >= MAX, "reserve wifi_ui::MAX station slots in esphome_ext/captive_portal");

struct Net { char ssid[33]; char pass[65]; };
struct Store {
  uint32_t magic;
  uint8_t n;
  uint8_t off;   // Wi-Fi turned off from the page (kept across reboots)
  Net net[MAX];  // most recent first
};
static constexpr uint32_t MAGIC = 0x57494631;   // "WIF1"
static Store store_{};
static esphome::ESPPreferenceObject pref_;
static std::string home_ssid_, home_pass_;   // firmware network (secrets.yaml)

static esphome::wifi::WiFiComponent *wc_() { return esphome::wifi::global_wifi_component; }

static inline void save_() {
  store_.magic = MAGIC;
  pref_.save(&store_);
  esphome::global_preferences->sync();
}
static inline int find_(const char *ssid) {
  for (int i = 0; i < store_.n; i++)
    if (strcmp(store_.net[i].ssid, ssid) == 0) return i;
  return -1;
}
static inline bool is_saved(const char *ssid) { return find_(ssid) >= 0; }
static inline bool is_home(const char *ssid) { return !home_ssid_.empty() && home_ssid_ == ssid; }
// A network is known (remembered, or compiled in): else nothing to wait for
static inline bool has_networks() { return store_.n > 0 || !home_ssid_.empty(); }
// Remembered SSIDs, comma separated (diagnostic)
static inline std::string saved_list() {
  std::string s;
  for (int i = 0; i < store_.n; i++) {
    if (i) s += ", ";
    s += store_.net[i].ssid;
  }
  return s;
}
static inline bool is_off() { return store_.off != 0; }

// ESPHome's network list: firmware network + remembered ones
static inline void rebuild_() {
  auto *wc = wc_();
  if (wc == nullptr) return;
  wc->clear_sta();   // fixed capacity: WIFI_NETWORK_COUNT, nothing to reserve
  if (!home_ssid_.empty()) {
    WiFiAP h;
    h.set_ssid(home_ssid_);
    h.set_password(home_pass_);
    wc->add_sta(h);
  }
  for (int i = 0; i < store_.n; i++) {
    if (is_home(store_.net[i].ssid)) continue;
    WiFiAP a;
    a.set_ssid(store_.net[i].ssid);
    a.set_password(store_.net[i].pass);
    wc->add_sta(a);
  }
}

// At boot, before the Wi-Fi starts (on_boot priority 370)
static inline void boot() {
  pref_ = esphome::global_preferences->make_preference<Store>(esphome::fnv1_hash("oven_wifi_v1"), true);
  if (!pref_.load(&store_) || store_.magic != MAGIC || store_.n > MAX) store_ = Store{};
  auto *wc = wc_();
  if (wc == nullptr) return;
  auto &sta = wc->*access(wifi_ui_priv::TagSta());
  if (sta.size() > 0) {   // the firmware network, compiled in
    home_ssid_ = std::string(sta[0].get_ssid().c_str());
    home_pass_ = std::string(sta[0].get_password().c_str());
  }
  wc->set_keep_scan_results(true);   // full scan results (for the list)
  // The firmware network (if any) is also kept in the remembered list: it is
  // then still known once the firmware no longer has one (no network in
  // four.yaml any more: set from the Wi-Fi page or the captive portal)
  if (!home_ssid_.empty() && find_(home_ssid_.c_str()) < 0) {
    int last = std::min<int>(store_.n, MAX - 1);
    for (int k = last; k > 0; k--) store_.net[k] = store_.net[k - 1];
    if (store_.n < MAX) store_.n++;
    Net h{};
    strncpy(h.ssid, home_ssid_.c_str(), sizeof(h.ssid) - 1);
    strncpy(h.pass, home_pass_.c_str(), sizeof(h.pass) - 1);
    store_.net[0] = h;
    save_();
  }
  rebuild_();
  if (is_off()) wc->set_enable_on_boot(false);
}

// Connect now to a network, which becomes the most recent remembered one.
// Choosing the firmware's own network leaves the list as it is (boot() keeps
// it there, with its compiled-in password).
static inline void connect(const std::string &ssid, const std::string &pass) {
  auto *wc = wc_();
  if (wc == nullptr) return;
  if (!is_home(ssid.c_str())) {
    int i = find_(ssid.c_str());
    Net n{};
    strncpy(n.ssid, ssid.c_str(), sizeof(n.ssid) - 1);
    strncpy(n.pass, pass.c_str(), sizeof(n.pass) - 1);
    if (i >= 0) {   // moved to the front
      for (int k = i; k > 0; k--) store_.net[k] = store_.net[k - 1];
    } else {
      int last = std::min<int>(store_.n, MAX - 1);   // full: the oldest goes
      for (int k = last; k > 0; k--) store_.net[k] = store_.net[k - 1];
      if (store_.n < MAX) store_.n++;
    }
    store_.net[0] = n;
  }
  store_.off = 0;
  save_();
  rebuild_();
  if (wc->is_disabled()) wc->enable();
  WiFiAP a;
  a.set_ssid(ssid);
  a.set_password(is_home(ssid.c_str()) ? home_pass_ : pass);
  wc->start_connecting(a);
}

// Password of a remembered network ("" if none)
static inline std::string saved_pass(const std::string &ssid) {
  if (is_home(ssid.c_str())) return home_pass_;
  int i = find_(ssid.c_str());
  return i >= 0 ? std::string(store_.net[i].pass) : std::string();
}

// Forget a remembered network; disconnected from it if in use (ESPHome then
// connects to the strongest other known network)
static inline void forget(const std::string &ssid) {
  int i = find_(ssid.c_str());
  if (i < 0) return;
  for (int k = i; k < store_.n - 1; k++) store_.net[k] = store_.net[k + 1];
  store_.n--;
  save_();
  rebuild_();
  char cur[33] = "";
  wifi_ap_record_t ap;
  if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) snprintf(cur, sizeof(cur), "%s", (const char *) ap.ssid);
  if (ssid == cur) esp_wifi_disconnect();
}

// Wi-Fi off / on (off kept across reboots)
static inline void set_off(bool off) {
  store_.off = off ? 1 : 0;
  save_();
  auto *wc = wc_();
  if (wc == nullptr) return;
  if (off) wc->disable();
  else wc->enable();
}

// Scan of the networks in range (results read by rows_update). Not
// connected: ESPHome is scanning by itself, only the "scanning" time is reset.
static uint32_t scan_ms_ = 0;
static inline void scan() {
  auto *wc = wc_();
  if (wc == nullptr || wc->is_disabled()) return;
  if (wc->is_connected()) {
    wifi_scan_config_t cfg{};
    cfg.show_hidden = false;
    esp_wifi_scan_start(&cfg, false);   // results stored by ESPHome's handler
  }
  scan_ms_ = esphome::millis();
}
static inline bool scanning() { return esphome::millis() - scan_ms_ < 3500; }

// ---- Page: list of networks ---------------------------------------------------
struct Item { std::string ssid; int rssi; bool auth; bool visible; };
static constexpr size_t MAX_LISTED = 12;     // networks in range listed (+ the remembered ones)
static constexpr int BARS_W = 25;            // 4 bars of 4 px, 3 px apart
static constexpr uint32_t BAR_OFF = 0x3A3F4A;   // unlit bar
struct Row { lv_obj_t *btn, *name, *info, *bar[4]; };
static std::vector<Row> rows_;
static std::vector<Item> items_;
static lv_obj_t *list_ = nullptr;
static const lv_font_t *name_font_ = nullptr, *info_font_ = nullptr;
static int row_h_ = 44;
static void (*on_pick_)(const std::string &ssid, bool saved, bool auth, bool long_press) = nullptr;

static void row_event_(lv_event_t *e) {
  size_t i = (size_t) (intptr_t) lv_event_get_user_data(e);
  if (i >= items_.size() || on_pick_ == nullptr) return;
  const Item &it = items_[i];
  bool saved = is_saved(it.ssid.c_str()) || is_home(it.ssid.c_str());
  on_pick_(it.ssid, saved, it.auth, lv_event_get_code(e) == LV_EVENT_LONG_PRESSED);
}

static inline void rows_build(lv_obj_t *panel, int x, int y, int w, int h, int row_h, const lv_font_t *name_font,
                              const lv_font_t *info_font,
                              void (*on_pick)(const std::string &, bool, bool, bool)) {
  name_font_ = name_font;
  info_font_ = info_font;
  row_h_ = row_h;
  on_pick_ = on_pick;
  list_ = lv_obj_create(panel);
  lv_obj_remove_style_all(list_);
  lv_obj_set_pos(list_, x, y);
  lv_obj_set_size(list_, w, h);
  lv_obj_set_flex_flow(list_, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(list_, 6, LV_PART_MAIN);
  lv_obj_set_scroll_dir(list_, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(list_, LV_SCROLLBAR_MODE_AUTO);
}

static inline Row &row_add_() {
  size_t i = rows_.size();
  Row r{};
  r.btn = lv_button_create(list_);
  lv_obj_set_size(r.btn, lv_pct(100), row_h_);
  lv_obj_set_style_radius(r.btn, 12, LV_PART_MAIN);
  lv_obj_set_style_bg_color(r.btn, lv_color_hex(0x1E222B), LV_PART_MAIN);
  lv_obj_set_style_bg_color(r.btn, lv_color_hex(0x2A2F3A), LV_STATE_PRESSED);
  lv_obj_set_style_shadow_width(r.btn, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(r.btn, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(r.btn, 0, LV_PART_MAIN);
  lv_obj_add_event_cb(r.btn, row_event_, LV_EVENT_SHORT_CLICKED, (void *) (intptr_t) i);
  lv_obj_add_event_cb(r.btn, row_event_, LV_EVENT_LONG_PRESSED, (void *) (intptr_t) i);
  r.name = lv_label_create(r.btn);
  lv_obj_set_style_text_font(r.name, name_font_, LV_PART_MAIN);
  lv_obj_set_style_text_color(r.name, lv_color_hex(0xE8EAF0), LV_PART_MAIN);
  lv_label_set_long_mode(r.name, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_width(r.name, 230);
  lv_obj_align(r.name, LV_ALIGN_LEFT_MID, 16, 0);
  r.info = lv_label_create(r.btn);
  lv_obj_set_style_text_font(r.info, info_font_, LV_PART_MAIN);
  lv_obj_set_style_text_color(r.info, lv_color_hex(0x7D8391), LV_PART_MAIN);
  lv_obj_align(r.info, LV_ALIGN_RIGHT_MID, -16 - BARS_W - 10, 0);
  // Classic reception bars: 4 bars of growing height, bottom-aligned
  for (int b = 0; b < 4; b++) {
    lv_obj_t *o = lv_obj_create(r.btn);
    lv_obj_remove_style_all(o);
    lv_obj_set_clickable(o, false);
    int bh = 6 + 4 * b;
    lv_obj_set_size(o, 4, bh);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(o, 1, LV_PART_MAIN);
    lv_obj_set_style_bg_color(o, lv_color_hex(BAR_OFF), LV_PART_MAIN);
    lv_obj_align(o, LV_ALIGN_RIGHT_MID, -16 - (3 - b) * 7, (18 - bh) / 2);
    r.bar[b] = o;
  }
  label_set(r.name, "");
  label_set(r.info, "");
  rows_.push_back(r);
  return rows_.back();
}

// Signal: number of lit bars (0 = out of range) and their color
static inline int bars_(int rssi) {
  return rssi <= -127 ? 0 : rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -78 ? 2 : 1;
}
static inline uint32_t bars_color_(int n) {
  return n >= 4 ? 0x3DDC84 : n == 3 ? 0xA6D93B : n == 2 ? 0xF2A33A : 0xE5484D;   // green .. red
}
static inline void bars_set_(Row &r, int n) {
  uint32_t on = bars_color_(n);
  for (int b = 0; b < 4; b++) {
    lv_color_t c = lv_color_hex(b < n ? on : BAR_OFF);
    if (!lv_color_eq(lv_obj_get_style_bg_color(r.bar[b], LV_PART_MAIN), c))
      lv_obj_set_style_bg_color(r.bar[b], c, LV_PART_MAIN);
  }
}

// Networks in range (strongest first, one row per name), then remembered
// ones out of range; the network in use in the accent color
static inline void rows_update(uint32_t accent) {
  if (list_ == nullptr) return;
  items_.clear();
  auto *wc = wc_();
  if (wc != nullptr && !wc->is_disabled()) {
    for (const auto &r : wc->get_scan_result()) {
      std::string s(r.get_ssid().c_str());
      if (s.empty()) continue;
      auto it = std::find_if(items_.begin(), items_.end(), [&](const Item &x) { return x.ssid == s; });
      if (it == items_.end()) items_.push_back({s, r.get_rssi(), r.get_with_auth(), true});
      else if (r.get_rssi() > it->rssi) it->rssi = r.get_rssi();
    }
  }
  std::sort(items_.begin(), items_.end(), [](const Item &a, const Item &b) { return a.rssi > b.rssi; });
  // The strongest ones only: the rows (7 LVGL objects each) are kept, so
  // their number is bounded even in a dense area
  if (items_.size() > MAX_LISTED) items_.resize(MAX_LISTED);
  auto known_out = [&](const std::string &s) {
    if (std::none_of(items_.begin(), items_.end(), [&](const Item &x) { return x.ssid == s; }))
      items_.push_back({s, -127, true, false});
  };
  if (!home_ssid_.empty()) known_out(home_ssid_);
  for (int i = 0; i < store_.n; i++) known_out(store_.net[i].ssid);
  char cur[33] = "";
  wifi_ap_record_t ap;
  if (wc != nullptr && wc->is_connected() && esp_wifi_sta_get_ap_info(&ap) == ESP_OK)
    snprintf(cur, sizeof(cur), "%s", (const char *) ap.ssid);
  while (rows_.size() < items_.size()) row_add_();
  for (size_t i = 0; i < rows_.size(); i++) {
    Row &r = rows_[i];
    if (i >= items_.size()) {
      if (!lv_obj_is_hidden(r.btn)) lv_obj_set_hidden(r.btn, true);
      continue;
    }
    const Item &it = items_[i];
    bool saved = is_saved(it.ssid.c_str()) || is_home(it.ssid.c_str());
    char info[64];
    if (!it.visible)
      snprintf(info, sizeof(info), "%s", tr(is_home(it.ssid.c_str()) ? S_WIFI_HOME_OUT : S_WIFI_SAVED_OUT));
    else
      snprintf(info, sizeof(info), "%s%s%s", saved ? tr(S_WIFI_SAVED) : "", saved && !it.auth ? "  " : "",
               it.auth ? "" : tr(S_WIFI_OPEN));
    bars_set_(r, it.visible ? bars_(it.rssi) : 0);
    label_set(r.name, it.ssid.c_str());
    label_set(r.info, info);
    bool in_use = it.ssid == cur;
    lv_color_t nc = lv_color_hex(in_use ? accent : (it.visible ? 0xE8EAF0 : 0x7D8391));
    if (!lv_color_eq(lv_obj_get_style_text_color(r.name, LV_PART_MAIN), nc))   // no restyle every second
      lv_obj_set_style_text_color(r.name, nc, LV_PART_MAIN);
    if (lv_obj_is_hidden(r.btn)) lv_obj_set_hidden(r.btn, false);
  }
}

// ---- AZERTY keyboard -------------------------------------------------------
#ifndef LV_KEYBOARD_CTRL_BUTTON_FLAGS
#define LV_KEYBOARD_CTRL_BUTTON_FLAGS (LV_BUTTONMATRIX_CTRL_NO_REPEAT | LV_BUTTONMATRIX_CTRL_CLICK_TRIG | LV_BUTTONMATRIX_CTRL_CHECKED)
#endif
#define WUI_KB(w) ((lv_buttonmatrix_ctrl_t) (LV_BUTTONMATRIX_CTRL_POPOVER | (w)))
static const char *const KB_LC[] = {
    "1#", "a", "z", "e", "r", "t", "y", "u", "i", "o", "p", LV_SYMBOL_BACKSPACE, "\n",
    "ABC", "q", "s", "d", "f", "g", "h", "j", "k", "l", "m", "\n",
    "_", "-", "w", "x", "c", "v", "b", "n", ".", "@", "\n",
    LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_OK, ""};
static const char *const KB_UC[] = {
    "1#", "A", "Z", "E", "R", "T", "Y", "U", "I", "O", "P", LV_SYMBOL_BACKSPACE, "\n",
    "abc", "Q", "S", "D", "F", "G", "H", "J", "K", "L", "M", "\n",
    "_", "-", "W", "X", "C", "V", "B", "N", ".", "@", "\n",
    LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_OK, ""};
static const lv_buttonmatrix_ctrl_t KB_CTRL[] = {
    (lv_buttonmatrix_ctrl_t) (LV_KEYBOARD_CTRL_BUTTON_FLAGS | 5), WUI_KB(4), WUI_KB(4), WUI_KB(4), WUI_KB(4),
    WUI_KB(4), WUI_KB(4), WUI_KB(4), WUI_KB(4), WUI_KB(4), WUI_KB(4), (lv_buttonmatrix_ctrl_t) (LV_BUTTONMATRIX_CTRL_CHECKED | 7),
    (lv_buttonmatrix_ctrl_t) (LV_KEYBOARD_CTRL_BUTTON_FLAGS | 6), WUI_KB(4), WUI_KB(4), WUI_KB(4), WUI_KB(4),
    WUI_KB(4), WUI_KB(4), WUI_KB(4), WUI_KB(4), WUI_KB(4), WUI_KB(4),
    WUI_KB(1), WUI_KB(1), WUI_KB(1), WUI_KB(1), WUI_KB(1), WUI_KB(1), WUI_KB(1), WUI_KB(1), WUI_KB(1), WUI_KB(1),
    (lv_buttonmatrix_ctrl_t) (LV_BUTTONMATRIX_CTRL_CHECKED | 2), (lv_buttonmatrix_ctrl_t) 6, (lv_buttonmatrix_ctrl_t) (LV_BUTTONMATRIX_CTRL_CHECKED | 2),
    (lv_buttonmatrix_ctrl_t) (LV_KEYBOARD_CTRL_BUTTON_FLAGS | 2)};

// QWERTY (English): same key geometry as the AZERTY one (KB_CTRL shared)
static const char *const KB_QLC[] = {
    "1#", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", LV_SYMBOL_BACKSPACE, "\n",
    "ABC", "a", "s", "d", "f", "g", "h", "j", "k", "l", "-", "\n",
    "_", "z", "x", "c", "v", "b", "n", "m", ".", "@", "\n",
    LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_OK, ""};
static const char *const KB_QUC[] = {
    "1#", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", LV_SYMBOL_BACKSPACE, "\n",
    "abc", "A", "S", "D", "F", "G", "H", "J", "K", "L", "-", "\n",
    "_", "Z", "X", "C", "V", "B", "N", "M", ".", "@", "\n",
    LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_OK, ""};

static inline void azerty(lv_obj_t *kb) {
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_TEXT_LOWER, KB_LC, KB_CTRL);
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_TEXT_UPPER, KB_UC, KB_CTRL);
}
// Layout of the oven's language: AZERTY in French, QWERTY in English
static inline void layout(lv_obj_t *kb, bool french) {
  if (french) {
    azerty(kb);
  } else {
    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_TEXT_LOWER, KB_QLC, KB_CTRL);
    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_TEXT_UPPER, KB_QUC, KB_CTRL);
  }
}

}  // namespace wifi_ui
