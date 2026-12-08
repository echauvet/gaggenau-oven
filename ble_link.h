// Bluetooth devices the oven CONNECTS to (one link per slot, registered on
// the slot's ble_client at boot): the protocol is found by itself from the
// services the device exposes once connected (its name only confirms iBBQ).
//
//   K1      Shenzhen Kuki K1-BTS (and same protocol): service 0xFFF0, 0xFFF1
//           (notify + read, 20 bytes: tip / ambient int16 LE 1/10 °C, raw
//           charge level). Read every 5 s as a fallback. Decoding: ble_probe
//           ::Probe::on_data (ble_scan.h).
//   iBBQ    Inkbird IBT-2X / 4XS / 6XS and the many clones named "iBBQ":
//           service 0xFFF0 with 0xFFF4 (real-time data). Login on 0xFFF2
//           (fixed credentials), then on 0xFFF5: real-time data on, Celsius,
//           battery request (every minute). 0xFFF4 notify: one int16 LE per
//           probe, 1/10 °C, 0xFFF6 / 0xFFFF = probe unplugged. 0xFFF1 notify
//           after the battery request: 24 / current mV / max mV (uint16 LE).
//   MEATER  MEATER (original): service a75cc7fc-..., temperature 7edda774-...
//           (tip = (raw + 8) / 16 °C, ambient from the two other words),
//           battery 2adb4877-... (uint16 LE x 10 = %).
//   iGrill  Weber iGrill (mini / 2 / 3 / Pulse): authentication, then probes
//           1-4 read every 5 s (first two plugged ones shown), Battery Level.
//   STD     Standard Health Thermometer / Environmental Sensing / Battery
//           Level services.
//   AUTO    Anything else: every notify / read characteristic goes to the
//           learner (ble_learn, ble_scan.h), which finds the temperature
//           fields by itself.
#pragma once
#include "esphome/components/ble_client/ble_client.h"
#include "ble_scan.h"

namespace ble_link {

namespace espbt = esphome::esp32_ble_tracker;

enum Proto : uint8_t { P_NONE, P_K1, P_IBBQ, P_MEATER, P_STD, P_AUTO, P_IGRILL };
static const char *const PROTO_NAME[] = {"none", "K1", "iBBQ", "MEATER", "standard", "unknown (learning)",
                                         "Weber iGrill"};

// iBBQ commands (written as is: the ESP-IDF write call takes a non-const buffer)
static uint8_t IBBQ_LOGIN[] = {0x21, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
                               0xB8, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00};   // on 0xFFF2
static uint8_t IBBQ_REALTIME_ON[] = {0x0B, 0x01, 0x00, 0x00, 0x00, 0x00};  // on 0xFFF5
static uint8_t IBBQ_CELSIUS[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x00};      // on 0xFFF5
static uint8_t IBBQ_BATTERY_REQ[] = {0x08, 0x24, 0x00, 0x00, 0x00, 0x00};  // on 0xFFF5, answer on 0xFFF1

static const char *const MEATER_SVC = "a75cc7fc-c956-488f-ac2a-2dbc08b63a04";
static const char *const MEATER_TEMP = "7edda774-045e-4bbf-909b-45d1991a2876";
static const char *const MEATER_BAT = "2adb4877-68d8-4884-bd3c-d83853bf27b8";
// Weber iGrill (mini, 2, 3; Pulse): authentication service 64ac0000-...,
// then one characteristic per probe (same UUIDs on every model, in a
// model-specific service): uint16 LE in whole °C, 63536 = probe unplugged.
// Authentication (as the open-source iGrill integrations do): write a
// 16-byte challenge of zeros, read the device's challenge, write it back as
// the response; the probes can be read afterwards.
static const char *const IGRILL_APP_CHALLENGE = "64ac0002-4a4b-4b58-9f37-94d3c52ffdf7";
static const char *const IGRILL_DEV_CHALLENGE = "64ac0003-4a4b-4b58-9f37-94d3c52ffdf7";
static const char *const IGRILL_DEV_RESPONSE = "64ac0004-4a4b-4b58-9f37-94d3c52ffdf7";
static const char *const IGRILL_PROBE[4] = {
    "06ef0002-2e06-4b79-9e33-fce2c42805ec", "06ef0004-2e06-4b79-9e33-fce2c42805ec",
    "06ef0006-2e06-4b79-9e33-fce2c42805ec", "06ef0008-2e06-4b79-9e33-fce2c42805ec"};

class ProbeLink : public esphome::ble_client::BLEClientNode {
 public:
  int slot = 0;
  Proto proto = P_NONE;
  // diagnostics (diag_ui "ble"): last read status, encryption asked
  int last_read_status = -1;
  bool enc_asked = false;
  uint16_t battery_handle() const { return this->h_bat_; }
  int reads() const { return this->n_reads_; }
  // last value read (any handle, diag_ui "gattread" / "gattval")
  uint16_t dbg_h = 0;
  int dbg_status = -1;
  char dbg_val[200] = "";
  void read_handle(uint16_t h) {
    this->dbg_h = h;
    this->dbg_status = -1;
    this->dbg_val[0] = 0;
    this->read_(h);
  }
  // diag_ui "gattwrite" / "gattsub" / "gattnotes": write bytes, notifications
  // on, last notifications received (any handle the protocol does not use)
  int dbg_write_status = -1;
  static const int NOTES_N = 12;
  char notes[NOTES_N][200] = {};
  int notes_n = 0, notes_head = 0;
  void write_handle(uint16_t h, const uint8_t *d, uint16_t n, bool with_rsp) {
    auto *c = this->parent();
    this->dbg_write_status = -1;
    esp_ble_gattc_write_char(c->get_gattc_if(), c->get_conn_id(), h, n, (uint8_t *) d,
                             with_rsp ? ESP_GATT_WRITE_TYPE_RSP : ESP_GATT_WRITE_TYPE_NO_RSP, ESP_GATT_AUTH_REQ_NONE);
  }
  bool subscribe(uint16_t h) { return this->parent()->register_for_notify(h) == ESP_OK; }
  void secure() { esp_ble_set_encryption(this->parent()->get_remote_bda(), ESP_BLE_SEC_ENCRYPT_NO_MITM); }

  void gattc_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if,
                           esp_ble_gattc_cb_param_t *param) override {
    auto *c = this->parent();
    switch (event) {
      case ESP_GATTC_DISCONNECT_EVT:
        this->proto = P_NONE;
        this->h_main_ = this->h_aux_ = this->h_cmd_ = this->h_bat_ = 0;
        this->regs_ = 0;
        this->igrill_auth_ = false;
        this->alt_login_ = this->alt_rt_ = this->alt_cmd_ = 0;
        // nothing of this connection shown again after the next one
        for (float &t : this->igrill_t_) t = NAN;
        this->std_t_ = this->std_h_ = NAN;
        this->k1_seen_ = false;
        this->enc_asked = false;
        this->n_reads_ = this->n_learn_ = 0;
        ble_probe::P[this->slot].learning = false;
        break;
      case ESP_GATTC_SEARCH_CMPL_EVT:
        if (param->search_cmpl.conn_id != c->get_conn_id()) break;
        this->detect_();
        break;
      case ESP_GATTC_REG_FOR_NOTIFY_EVT:
        if (this->regs_ > 0 && --this->regs_ == 0) this->started_();
        break;
      case ESP_GATTC_NOTIFY_EVT:
        if (param->notify.conn_id != c->get_conn_id()) break;
        {
          // diagnostic copy (newest last), then the protocol
          char pre[12];
          snprintf(pre, sizeof(pre), "%u:", (unsigned) param->notify.handle);
          ble_probe::hex_dump(this->notes[this->notes_head], sizeof(this->notes[0]), pre, param->notify.value,
                              param->notify.value_len);
          this->notes_head = (this->notes_head + 1) % NOTES_N;
          if (this->notes_n < NOTES_N) this->notes_n++;
        }
        this->data_(param->notify.handle, param->notify.value, param->notify.value_len);
        break;
      case ESP_GATTC_WRITE_CHAR_EVT:
        if (param->write.conn_id != c->get_conn_id()) break;
        this->dbg_write_status = param->write.status;
        break;
      case ESP_GATTC_READ_CHAR_EVT:
        if (param->read.conn_id != c->get_conn_id()) break;
        this->last_read_status = param->read.status;
        if (param->read.handle == this->dbg_h) {   // diagnostic read
          this->dbg_status = param->read.status;
          ble_probe::hex_dump(this->dbg_val, sizeof(this->dbg_val), "", param->read.value, param->read.value_len);
        }
        if (param->read.status == ESP_GATT_INSUF_AUTHENTICATION || param->read.status == ESP_GATT_INSUF_ENCRYPTION) {
          // Protected value (battery of earbuds...): link encryption asked once
          // ("just works" pairing, no code), the 5 s poll reads it again
          if (!this->enc_asked) {
            this->enc_asked = true;
            esp_ble_set_encryption(c->get_remote_bda(), ESP_BLE_SEC_ENCRYPT_NO_MITM);
            ESP_LOGW("ble_link", "Slot %d: read refused (0x%02X), encryption asked", this->slot + 1,
                     param->read.status);
          }
          break;
        }
        if (param->read.status != ESP_GATT_OK) break;
        this->data_(param->read.handle, param->read.value, param->read.value_len);
        break;
      default:
        break;
    }
  }

  // Periodic requests while connected: K1 fallback read (5 s), battery (60 s)
  void loop() override {
    if (this->proto == P_NONE || !this->parent()->connected()) return;
    uint32_t now = esphome::millis();
    // Detected as K1 but no K1 frame after 8 s, iBBQ characteristics there:
    // an iBBQ under another name -> login and real-time data
    // (never for a device named K1-BT...: a K1 for sure, its first frame can be
    // late with several connections; the 8 s count from the notifications on)
    if (this->proto == P_K1 && !this->k1_seen_ && !this->k1_name_ && this->alt_login_ && this->alt_rt_ &&
        this->alt_cmd_ && now - this->t_k1_ > 8000) {
      ESP_LOGI("ble_link", "Slot %d: no K1 frame, trying iBBQ", this->slot + 1);
      this->proto = P_IBBQ;
      this->h_aux_ = this->h_main_;   // 0xFFF1: battery answers
      this->h_main_ = this->alt_rt_;
      this->h_cmd_ = this->alt_cmd_;
      this->write_(this->alt_login_, IBBQ_LOGIN, sizeof(IBBQ_LOGIN));
      this->started_();
      return;
    }
    // Detected as K1 (0xFFF0 / 0xFFF1) but no K1 frame after 8 s and not an
    // iBBQ either: an unknown device on the same service -> every
    // characteristic to the learner (explore_())
    if (this->proto == P_K1 && !this->k1_seen_ && !this->k1_name_ && now - this->t_k1_ > 8000) {
      ESP_LOGI("ble_link", "Slot %d: no K1 frame, learning the device", this->slot + 1);
      this->explore_();
      if (this->regs_ == 0) this->started_();
      return;
    }
    if (now - this->t_poll_ >= 5000) {
      this->t_poll_ = now;
      if (this->proto == P_K1 && this->h_main_) this->read_(this->h_main_);
      if (this->proto == P_STD || this->proto == P_AUTO)   // readable characteristics
        for (int i = 0; i < this->n_reads_; i++) this->read_(this->reads_[i]);
      if (this->proto == P_IGRILL && this->igrill_auth_)
        for (uint16_t ph : this->igrill_probe_)
          if (ph) this->read_(ph);
    }
    if (now - this->t_bat_ >= 60000) {
      this->t_bat_ = now;
      if (this->proto == P_IBBQ && this->h_cmd_) {
        this->write_(this->h_cmd_, IBBQ_BATTERY_REQ, sizeof(IBBQ_BATTERY_REQ));
      } else if ((this->proto == P_MEATER || this->proto == P_IGRILL) && this->h_bat_) {
        this->read_(this->h_bat_);
      }
    }
  }

 protected:
  uint16_t h_main_ = 0, h_aux_ = 0, h_cmd_ = 0, h_bat_ = 0;
  int regs_ = 0;
  // Standard / unknown devices (explore_)
  static const int MAX_CHARS = 40, MAX_LEARN = 6, MAX_READS = 6;
  uint16_t learn_[MAX_LEARN] = {}, reads_[MAX_READS] = {};
  int n_learn_ = 0, n_reads_ = 0;
  uint16_t h_std_t_ = 0, h_std_h_ = 0, h_std_m_ = 0;
  float std_t_ = NAN, std_h_ = NAN;
  // K1 detected, iBBQ characteristics also there (fallback after 8 s)
  uint16_t alt_login_ = 0, alt_rt_ = 0, alt_cmd_ = 0;
  bool k1_seen_ = false;
  bool k1_name_ = false;   // named K1-BT...: no fallback to iBBQ / learning
  uint32_t t_k1_ = 0;
  // Weber iGrill
  uint16_t igrill_probe_[4] = {0, 0, 0, 0};
  float igrill_t_[4] = {NAN, NAN, NAN, NAN};
  bool igrill_auth_ = false;
  uint32_t t_poll_ = 0, t_bat_ = 0;

  void write_(uint16_t h, uint8_t *d, uint16_t n) {
    auto *c = this->parent();
    esp_ble_gattc_write_char(c->get_gattc_if(), c->get_conn_id(), h, n, d, ESP_GATT_WRITE_TYPE_RSP,
                             ESP_GATT_AUTH_REQ_NONE);
  }
  void read_(uint16_t h) {
    auto *c = this->parent();
    esp_ble_gattc_read_char(c->get_gattc_if(), c->get_conn_id(), h, ESP_GATT_AUTH_REQ_NONE);
  }
  void notify_(uint16_t h) {
    if (h == 0) return;
    if (this->parent()->register_for_notify(h) == ESP_OK) this->regs_++;
  }

  // Services discovered: which protocol?
  void detect_() {
    auto *c = this->parent();
    this->regs_ = 0;
    this->h_main_ = this->h_aux_ = this->h_cmd_ = this->h_bat_ = 0;
    auto h = [](esphome::esp32_ble_client::BLECharacteristic *ch) -> uint16_t { return ch ? ch->handle : 0; };
    // Generic BLE modules often expose the same 0xFFF0 service (0xFFF1-0xFFF5):
    // iBBQ only with its characteristics AND a name of that family
    const char *nm = ble_probe::P[this->slot].saved.name;
    auto has = [](const char *s, const char *w) {   // case-insensitive "contains"
      for (; *s; s++)
        if (strncasecmp(s, w, strlen(w)) == 0) return true;
      return false;
    };
    bool ibbq_name = has(nm, "ibbq") || has(nm, "ibt") || has(nm, "inkbird");
    auto *rt = c->get_characteristic(0xFFF0, 0xFFF4);
    if (rt && ibbq_name && c->get_characteristic(0xFFF0, 0xFFF5)) {
      this->proto = P_IBBQ;
      this->h_main_ = rt->handle;
      this->h_aux_ = h(c->get_characteristic(0xFFF0, 0xFFF1));
      this->h_cmd_ = h(c->get_characteristic(0xFFF0, 0xFFF5));
      if (uint16_t login = h(c->get_characteristic(0xFFF0, 0xFFF2)))
        this->write_(login, IBBQ_LOGIN, sizeof(IBBQ_LOGIN));
      this->notify_(this->h_aux_);
      this->notify_(this->h_main_);
    } else if (auto *k1 = c->get_characteristic(0xFFF0, 0xFFF1)) {
      this->proto = P_K1;
      this->h_main_ = k1->handle;
      this->notify_(this->h_main_);
      // iBBQ characteristics too (clone under another name)? Kept ready: if
      // no K1 frame comes within 8 s, the iBBQ protocol is tried (loop)
      this->alt_login_ = h(c->get_characteristic(0xFFF0, 0xFFF2));
      this->alt_rt_ = h(c->get_characteristic(0xFFF0, 0xFFF4));
      this->alt_cmd_ = h(c->get_characteristic(0xFFF0, 0xFFF5));
      if (this->alt_login_ && this->alt_rt_ && this->alt_cmd_) this->notify_(this->alt_rt_);
      this->k1_seen_ = false;
      this->k1_name_ = has(nm, "k1-bt");
      this->t_k1_ = esphome::millis();
    } else if (auto *mt = c->get_characteristic(espbt::ESPBTUUID::from_raw(MEATER_SVC),
                                                espbt::ESPBTUUID::from_raw(MEATER_TEMP))) {
      this->proto = P_MEATER;
      this->h_main_ = mt->handle;
      this->h_bat_ = h(c->get_characteristic(espbt::ESPBTUUID::from_raw(MEATER_SVC),
                                             espbt::ESPBTUUID::from_raw(MEATER_BAT)));
      this->notify_(this->h_main_);
    } else {
      this->explore_();   // standard services, or learning (P_STD / P_AUTO)
    }
    ESP_LOGI("ble_link", "Slot %d: protocol %s", this->slot + 1, PROTO_NAME[this->proto]);
    // Protocol shown on the probe page at once (any slot), before the first frame
    auto &pr = ble_probe::P[this->slot];
    if (this->proto == P_K1) pr.fmt = "K1";
    else if (this->proto == P_IBBQ) pr.fmt = "iBBQ";
    else if (this->proto == P_MEATER) pr.fmt = "MEATER";
    if (this->regs_ == 0) this->started_();
  }

  // No known protocol: every characteristic of the device is listed (ESP-IDF
  // GATT cache, still there at discovery end).
  //   Standard ones decoded directly: 0x2A1C Temperature Measurement (Health
  //   Thermometer, IEEE-11073 FLOAT), 0x2A6E Temperature (sint16 0.01 °C) and
  //   0x2A6F Humidity (Environmental Sensing), 0x2A19 Battery Level (%).
  //   Device information / GAP ones ignored. All the others: notifications
  //   on, readable ones read every 5 s, every frame to the learner
  //   (ble_learn): the temperature fields are found by themselves.
  void explore_() {
    auto *c = this->parent();
    auto &pr = ble_probe::P[this->slot];
    // Fast Pair device (earbuds, headphones): only its battery is wanted,
    // nothing to learn (its characteristics are not measurements)
    const bool fast_pair = pr.fmt != nullptr && strcmp(pr.fmt, "Fast Pair") == 0;
    // ~1 KB: not on the loop stack, and in PSRAM (internal RAM is scarce)
    EXT_RAM_BSS_ATTR static esp_gattc_char_elem_t el[MAX_CHARS];
    uint16_t count = MAX_CHARS;
    this->n_learn_ = this->n_reads_ = 0;
    this->h_std_t_ = this->h_std_h_ = this->h_std_m_ = 0;
    if (esp_ble_gattc_get_all_char(c->get_gattc_if(), c->get_conn_id(), 0x0001, 0xFFFF, el, &count, 0) != ESP_GATT_OK)
      count = 0;
    // Weber iGrill: authentication characteristics present
    {
      uint16_t app = 0, dev = 0, resp = 0, bat = 0;
      uint16_t probe[4] = {0, 0, 0, 0};
      auto is = [&](int i, const char *u) {
        return el[i].uuid.len == ESP_UUID_LEN_128 && espbt::ESPBTUUID::from_uuid(el[i].uuid) == espbt::ESPBTUUID::from_raw(u);
      };
      for (int i = 0; i < count; i++) {
        if (is(i, IGRILL_APP_CHALLENGE)) app = el[i].char_handle;
        if (is(i, IGRILL_DEV_CHALLENGE)) dev = el[i].char_handle;
        if (is(i, IGRILL_DEV_RESPONSE)) resp = el[i].char_handle;
        for (int k = 0; k < 4; k++)
          if (is(i, IGRILL_PROBE[k])) probe[k] = el[i].char_handle;
        if (el[i].uuid.len == ESP_UUID_LEN_16 && el[i].uuid.uuid.uuid16 == 0x2A19) bat = el[i].char_handle;
      }
      if (app && dev && resp && probe[0]) {
        this->proto = P_IGRILL;
        this->h_aux_ = dev;
        this->h_cmd_ = resp;
        this->h_bat_ = bat;
        for (int k = 0; k < 4; k++) this->igrill_probe_[k] = probe[k];
        this->igrill_auth_ = false;
        static uint8_t zeros[16] = {0};
        this->write_(app, zeros, sizeof(zeros));   // our challenge
        this->read_(dev);                          // the device's challenge
        pr.fmt = "Weber iGrill";
        ESP_LOGI("ble_link", "Slot %d: Weber iGrill, authenticating", this->slot + 1);
        return;
      }
    }
    for (int i = 0; i < count; i++) {
      uint16_t h = el[i].char_handle;
      esp_gatt_char_prop_t pp = el[i].properties;
      bool nt = pp & (ESP_GATT_CHAR_PROP_BIT_NOTIFY | ESP_GATT_CHAR_PROP_BIT_INDICATE);
      bool rd = pp & ESP_GATT_CHAR_PROP_BIT_READ;
      uint16_t u = el[i].uuid.len == ESP_UUID_LEN_16 ? el[i].uuid.uuid.uuid16 : 0;
      if (u == 0x2A1C || u == 0x2A6E || u == 0x2A6F || u == 0x2A19) {
        if (u == 0x2A1C) this->h_std_m_ = h;
        if (u == 0x2A6E) this->h_std_t_ = h;
        if (u == 0x2A6F) this->h_std_h_ = h;
        if (u == 0x2A19) this->h_bat_ = h;
        if (nt) this->notify_(h);
        if (rd && this->n_reads_ < MAX_READS) this->reads_[this->n_reads_++] = h;
        continue;
      }
      // GAP / GATT / device information / time: not values
      if (u && ((u >= 0x2A00 && u <= 0x2A0F) || (u >= 0x2A23 && u <= 0x2A2A) || u == 0x2A50 || u == 0x2A2B)) continue;
      if (fast_pair) continue;
      if (nt && this->n_learn_ < MAX_LEARN) {
        this->learn_[this->n_learn_++] = h;
        this->notify_(h);
      }
      if (rd && this->n_reads_ < MAX_READS) this->reads_[this->n_reads_++] = h;
    }
    if (fast_pair) {   // battery only (standard Battery Level, read every 5 s)
      this->proto = P_STD;
      pr.learning = false;
      ESP_LOGI("ble_link", "Slot %d: Fast Pair, battery %s", this->slot + 1, this->h_bat_ ? "found" : "not exposed");
      return;
    }
    bool is_std = this->h_std_m_ || this->h_std_t_;
    this->proto = is_std ? P_STD : P_AUTO;
    pr.learning = !is_std;
    if (!is_std) {
      snprintf(pr.raw, sizeof(pr.raw), "? %d char.", (int) count);
      pr.raw_changed = true;
      pr.fmt = "Auto (learning)";
    }
    ESP_LOGI("ble_link", "Slot %d: %s, %d characteristics, %d notify, %d read", this->slot + 1,
             is_std ? "standard" : "unknown (learning)", (int) count, this->n_learn_, this->n_reads_);
  }

  // Notifications on: start the device's stream, first reads
  void started_() {
    this->t_poll_ = this->t_bat_ = esphome::millis();
    if (this->proto == P_IBBQ && this->h_cmd_) {
      this->write_(this->h_cmd_, IBBQ_REALTIME_ON, sizeof(IBBQ_REALTIME_ON));
      this->write_(this->h_cmd_, IBBQ_CELSIUS, sizeof(IBBQ_CELSIUS));
      this->write_(this->h_cmd_, IBBQ_BATTERY_REQ, sizeof(IBBQ_BATTERY_REQ));
    } else if (this->proto == P_MEATER) {
      this->read_(this->h_main_);
      if (this->h_bat_) this->read_(this->h_bat_);
    } else if (this->proto == P_K1) {
      this->t_k1_ = this->t_poll_;   // 8 s for a K1 frame from now (notifications on)
      this->read_(this->h_main_);
    } else if (this->proto == P_STD || this->proto == P_AUTO) {
      for (int i = 0; i < this->n_reads_; i++) this->read_(this->reads_[i]);
    }
  }

  // IEEE-11073 32-bit FLOAT (Health Thermometer): 24-bit signed mantissa,
  // 8-bit signed exponent. Special mantissas (NaN, NRes, +/-INF, reserved):
  // 0x7FFFFE..0x7FFFFF and 0x800000..0x800002 (-0x800000..-0x7FFFFE signed).
  static float ieee_float_(const uint8_t *d) {
    int32_t m = d[0] | (d[1] << 8) | (d[2] << 16);
    if (m & 0x800000) m |= ~0xFFFFFF;
    if (m >= 0x7FFFFE || m <= -0x7FFFFE) return NAN;
    return m * powf(10.0f, (int8_t) d[3]);
  }

  void data_(uint16_t h, const uint8_t *d, uint16_t n) {
    auto &pr = ble_probe::P[this->slot];
    if (this->proto == P_K1 && h == this->h_main_) {
      if (n >= 4) this->k1_seen_ = true;
      pr.on_data(d, n);
    } else if (this->proto == P_IBBQ && h == this->h_main_ && n >= 2) {
      auto ch = [&](int k) -> float {
        if (2 * k + 1 >= n) return NAN;
        uint16_t raw = d[2 * k] | (d[2 * k + 1] << 8);
        if (raw == 0xFFF6 || raw == 0xFFFF) return NAN;   // probe unplugged
        return (int16_t) raw / 10.0f;
      };
      ble_adv::Reading rd;
      rd.temp = ch(0);
      rd.temp2 = ch(1);
      rd.caps = ble_probe::CAP_CH;
      rd.fmt = "iBBQ";
      char hx[80];
      ble_probe::hex_dump(hx, sizeof(hx), "FFF4:", d, n);
      pr.on_reading(rd, hx);
    } else if (this->proto == P_IBBQ && h == this->h_aux_ && n >= 5 && d[0] == 0x24) {
      uint16_t cur = d[1] | (d[2] << 8), max = d[3] | (d[4] << 8);
      if (max == 0) max = 6550;
      float p = 100.0f * cur / max;
      pr.battery_pct_reading(p > 100.0f ? 100.0f : p);
    } else if (this->proto == P_MEATER && h == this->h_main_ && n >= 6) {
      int tip = d[0] | (d[1] << 8), ra = d[2] | (d[3] << 8), oa = d[4] | (d[5] << 8);
      float amb = tip + std::max(0.0f, ((ra - std::min(48, oa)) * 16.0f * 589.0f) / 1487.0f);
      ble_adv::Reading rd;
      rd.temp = (tip + 8.0f) / 16.0f;
      rd.temp2 = ((int) amb + 8.0f) / 16.0f;
      rd.caps = ble_probe::CAP_TIP_AMB;
      rd.fmt = "MEATER";
      char hx[80];
      ble_probe::hex_dump(hx, sizeof(hx), "MEATER:", d, n);
      pr.on_reading(rd, hx);
    } else if (this->proto == P_MEATER && h == this->h_bat_ && n >= 2) {
      float p = (d[0] | (d[1] << 8)) * 10.0f;
      pr.battery_pct_reading(p > 100.0f ? 100.0f : p);
    } else if (this->proto == P_IGRILL && h == this->h_aux_ && !this->igrill_auth_) {
      // Device challenge read: written back as our response
      uint8_t buf[32];
      uint16_t m = n > sizeof(buf) ? sizeof(buf) : n;
      memcpy(buf, d, m);
      this->write_(this->h_cmd_, buf, m);
      this->igrill_auth_ = true;
      if (this->h_bat_) this->read_(this->h_bat_);
      ESP_LOGI("ble_link", "Slot %d: Weber iGrill authenticated", this->slot + 1);
    } else if (this->proto == P_IGRILL && n >= 2 && (h == this->igrill_probe_[0] || h == this->igrill_probe_[1] ||
                                                     h == this->igrill_probe_[2] || h == this->igrill_probe_[3])) {
      int k = 0;
      while (k < 3 && this->igrill_probe_[k] != h) k++;
      uint16_t raw = d[0] | (d[1] << 8);
      this->igrill_t_[k] = raw == 63536 ? NAN : (float) (int16_t) raw;   // unplugged / whole °C
      // The first two plugged probes are shown
      float v[2] = {NAN, NAN};
      int j = 0;
      for (int q = 0; q < 4 && j < 2; q++)
        if (!std::isnan(this->igrill_t_[q])) v[j++] = this->igrill_t_[q];
      ble_adv::Reading rd;
      rd.temp = v[0];
      rd.temp2 = v[1];
      rd.caps = ble_probe::CAP_CH;
      rd.fmt = "Weber iGrill";
      char hx[80];
      ble_probe::hex_dump(hx, sizeof(hx), "iGrill:", d, n);
      pr.on_reading(rd, hx);
    } else if ((this->proto == P_STD || this->proto == P_AUTO || this->proto == P_IGRILL) && h == this->h_bat_ && n >= 1) {
      pr.battery_pct_reading(d[0] > 100 ? 100.0f : (float) d[0]);   // standard Battery Level
    } else if (this->proto == P_STD) {
      ble_adv::Reading rd;
      rd.fmt = "Standard";
      if (h == this->h_std_m_ && n >= 5) {          // Temperature Measurement
        float t = ieee_float_(d + 1);
        if (d[0] & 0x01) t = (t - 32.0f) / 1.8f;    // sent in °F
        this->std_t_ = t;
      } else if (h == this->h_std_t_ && n >= 2) {   // Temperature, 0.01 °C
        int16_t v = d[0] | (d[1] << 8);
        this->std_t_ = v == (int16_t) 0x8000 ? NAN : v / 100.0f;
      } else if (h == this->h_std_h_ && n >= 2) {   // Humidity, 0.01 %
        this->std_h_ = (d[0] | (d[1] << 8)) / 100.0f;
      } else {
        return;
      }
      rd.temp = this->std_t_;
      rd.hum = this->std_h_;   // caps from the humidity, if any
      if (std::isnan(this->std_h_)) {
        rd.caps = ble_probe::CAP_TIP_AMB;
        rd.temp2 = NAN;
      }
      char hx[80];
      ble_probe::hex_dump(hx, sizeof(hx), "STD:", d, n);
      pr.on_reading(rd, hx);
    } else if (this->proto == P_AUTO) {
      char pre[16];
      snprintf(pre, sizeof(pre), "H%04X:", h);
      pr.learn_frame(h, d, n, pre);   // learner: temperature fields found by themselves
    }
  }
};

static ProbeLink links[ble_probe::N_PROBES];

// Boot: one link per slot client (cl = probe_client, probe_client2, ...)
static inline void attach(esphome::ble_client::BLEClient *const *cl) {
  for (int i = 0; i < ble_probe::N_PROBES; i++) {
    links[i].slot = i;
    cl[i]->register_ble_node(&links[i]);
  }
}

}  // namespace ble_link
