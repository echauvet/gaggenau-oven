// Bluetooth devices the oven CONNECTS to (one link per slot, registered on
// the slot's ble_client at boot): the protocol is found by itself from the
// services the device exposes once connected, never from its name.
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
// Unknown services: the slot stays "connected" without values; its raw data
// line tells what is there (to add the protocol).
#pragma once
#include "esphome/components/ble_client/ble_client.h"
#include "ble_scan.h"

namespace ble_link {

namespace espbt = esphome::esp32_ble_tracker;

enum Proto : uint8_t { P_NONE, P_K1, P_IBBQ, P_MEATER };

static const char *const MEATER_SVC = "a75cc7fc-c956-488f-ac2a-2dbc08b63a04";
static const char *const MEATER_TEMP = "7edda774-045e-4bbf-909b-45d1991a2876";
static const char *const MEATER_BAT = "2adb4877-68d8-4884-bd3c-d83853bf27b8";

class ProbeLink : public esphome::ble_client::BLEClientNode {
 public:
  int slot = 0;
  Proto proto = P_NONE;

  void gattc_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if,
                           esp_ble_gattc_cb_param_t *param) override {
    auto *c = this->parent();
    switch (event) {
      case ESP_GATTC_DISCONNECT_EVT:
        this->proto = P_NONE;
        this->h_main_ = this->h_aux_ = this->h_cmd_ = this->h_bat_ = 0;
        this->regs_ = 0;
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
        this->data_(param->notify.handle, param->notify.value, param->notify.value_len);
        break;
      case ESP_GATTC_READ_CHAR_EVT:
        if (param->read.conn_id != c->get_conn_id() || param->read.status != ESP_GATT_OK) break;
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
    if (now - this->t_poll_ >= 5000) {
      this->t_poll_ = now;
      if (this->proto == P_K1 && this->h_main_) this->read_(this->h_main_);
    }
    if (now - this->t_bat_ >= 60000) {
      this->t_bat_ = now;
      if (this->proto == P_IBBQ && this->h_cmd_) {
        static uint8_t bat[] = {0x08, 0x24, 0x00, 0x00, 0x00, 0x00};
        this->write_(this->h_cmd_, bat, sizeof(bat));
      } else if (this->proto == P_MEATER && this->h_bat_) {
        this->read_(this->h_bat_);
      }
    }
  }

 protected:
  uint16_t h_main_ = 0, h_aux_ = 0, h_cmd_ = 0, h_bat_ = 0;
  int regs_ = 0;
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
      if (uint16_t login = h(c->get_characteristic(0xFFF0, 0xFFF2))) {
        static uint8_t cred[] = {0x21, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01,
                                 0xB8, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00};
        this->write_(login, cred, sizeof(cred));
      }
      this->notify_(this->h_aux_);
      this->notify_(this->h_main_);
    } else if (auto *k1 = c->get_characteristic(0xFFF0, 0xFFF1)) {
      this->proto = P_K1;
      this->h_main_ = k1->handle;
      this->notify_(this->h_main_);
    } else if (auto *mt = c->get_characteristic(espbt::ESPBTUUID::from_raw(MEATER_SVC),
                                                espbt::ESPBTUUID::from_raw(MEATER_TEMP))) {
      this->proto = P_MEATER;
      this->h_main_ = mt->handle;
      this->h_bat_ = h(c->get_characteristic(espbt::ESPBTUUID::from_raw(MEATER_SVC),
                                             espbt::ESPBTUUID::from_raw(MEATER_BAT)));
      this->notify_(this->h_main_);
    } else {
      this->proto = P_NONE;
      ESP_LOGW("ble_link", "Slot %d: protocole inconnu (services non reconnus)", this->slot + 1);
      auto &pr = ble_probe::P[this->slot];
      snprintf(pr.raw, sizeof(pr.raw), "?");
      pr.raw_changed = true;
    }
    ESP_LOGI("ble_link", "Slot %d: protocol %d", this->slot + 1, (int) this->proto);
    if (this->regs_ == 0) this->started_();
  }

  // Notifications on: start the device's stream, first reads
  void started_() {
    this->t_poll_ = this->t_bat_ = esphome::millis();
    if (this->proto == P_IBBQ && this->h_cmd_) {
      static uint8_t realtime[] = {0x0B, 0x01, 0x00, 0x00, 0x00, 0x00};
      static uint8_t celsius[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x00};
      static uint8_t bat[] = {0x08, 0x24, 0x00, 0x00, 0x00, 0x00};
      this->write_(this->h_cmd_, realtime, sizeof(realtime));
      this->write_(this->h_cmd_, celsius, sizeof(celsius));
      this->write_(this->h_cmd_, bat, sizeof(bat));
    } else if (this->proto == P_MEATER) {
      this->read_(this->h_main_);
      if (this->h_bat_) this->read_(this->h_bat_);
    } else if (this->proto == P_K1) {
      this->read_(this->h_main_);
    }
  }

  static void hex_(char *out, size_t sz, const char *pre, const uint8_t *d, size_t n) {
    size_t k = snprintf(out, sz, "%s", pre);
    for (size_t i = 0; i < n && k + 4 < sz; i++) k += snprintf(out + k, sz - k, " %02X", d[i]);
  }

  void data_(uint16_t h, const uint8_t *d, uint16_t n) {
    auto &pr = ble_probe::P[this->slot];
    if (this->proto == P_K1 && h == this->h_main_) {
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
      hex_(hx, sizeof(hx), "FFF4:", d, n);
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
      hex_(hx, sizeof(hx), "MEATER:", d, n);
      pr.on_reading(rd, hx);
    } else if (this->proto == P_MEATER && h == this->h_bat_ && n >= 2) {
      float p = (d[0] | (d[1] << 8)) * 10.0f;
      pr.battery_pct_reading(p > 100.0f ? 100.0f : p);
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
