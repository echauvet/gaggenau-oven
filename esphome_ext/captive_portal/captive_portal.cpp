// LOCAL OVERRIDE (four.yaml, esphome_ext/captive_portal), copy of ESPHome
// 2026.11.2's captive_portal with:
//   - the page of the oven (www/index.html -> captive_index.h, make_index.py),
//   - the network saved through on_save_ (four.yaml: the oven's own list of
//     remembered networks, wifi_ui.h) instead of ESPHome's single saved one.
// Checked against 2026.12.1 (upstream __init__.py ported: plain HTTP, IPv4).
// To be checked again when ESPHome is updated.
#include "captive_portal.h"
#ifdef USE_CAPTIVE_PORTAL
#include <cstdlib>
#include "esphome/core/log.h"
#include "esphome/core/application.h"
#include "esphome/core/helpers.h"
#include "esphome/core/string_ref.h"
#include "esphome/components/wifi/scan_list.h"
#include "esphome/components/wifi/wifi_component.h"
#include "captive_index.h"

namespace esphome::captive_portal {

std::function<void(const std::string &, const std::string &)> on_save_;
std::function<std::string()> name_get_;
std::function<void(const std::string &)> on_name_;
std::function<int()> lang_get_;
std::function<void(int)> on_lang_;

ESPHOME_LOG_TAG(TAG, "captive_portal");

void CaptivePortal::handle_config(AsyncWebServerRequest *request) {
  AsyncResponseStream *stream = request->beginResponseStream(ESPHOME_F("application/json"));
  stream->addHeader(ESPHOME_F("cache-control"), ESPHOME_F("public, max-age=0, must-revalidate"));
  char mac_s[MAC_ADDRESS_PRETTY_BUFFER_SIZE];
  const char *mac_str = get_mac_address_pretty_into_buffer(mac_s);
#ifdef USE_ESP8266
  stream->print(ESPHOME_F("{\"mac\":\""));
  stream->print(mac_str);
  stream->print(ESPHOME_F("\",\"name\":\""));
  stream->print(App.get_name().c_str());
  stream->print(ESPHOME_F("\",\"aps\":[{}"));
#else
  {
    // Oven name (given by the user, 24 bytes at most: oven_name.h), JSON-escaped
    // like the SSIDs; cut to the buffer's 32 bytes anyway
    char esc_name[32 * JSON_ESCAPE_MAX_EXPANSION + 1];
    std::string oven = name_get_ ? name_get_() : std::string();
    if (oven.size() > 32) oven.resize(32);
    json_escape_into_buffer(esc_name, StringRef(oven));
    int lang = lang_get_ ? lang_get_() : -1;
    stream->printf(R"({"mac":"%s","name":"%s","oven":"%s","lang":%d,"aps":[{})", mac_str, App.get_name().c_str(),
                   esc_name, lang);
  }
#endif

  // An SSID can contain a " or \ that would break the JSON, so escape it before writing it out. An SSID is at most
  // 32 bytes (IEEE 802.11), so this is large enough that nothing is ever dropped. Reused for every scan result.
  char escaped_ssid[32 * JSON_ESCAPE_MAX_EXPANSION + 1];
  {
    // Invariant: only bounded in-memory work under the lock; the network send
    // happens later in request->send()
    wifi::ScanResultsLock lock(wifi::global_wifi_component);
    const auto &results = wifi::global_wifi_component->get_scan_result();
    for (const auto &scan : results) {
      bool with_auth = false;
      if (!wifi::should_show_scan_entry(results, scan, with_auth))
        continue;

      json_escape_into_buffer(escaped_ssid, scan.get_ssid());
#ifdef USE_ESP8266
      stream->print(ESPHOME_F(",{\"ssid\":\""));
      stream->print(escaped_ssid);
      stream->print(ESPHOME_F("\",\"rssi\":"));
      stream->print(scan.get_rssi());
      stream->print(ESPHOME_F(",\"lock\":"));
      stream->print(with_auth);
      stream->print(ESPHOME_F("}"));
#else
      stream->printf(R"(,{"ssid":"%s","rssi":%d,"lock":%d})", escaped_ssid, scan.get_rssi(), with_auth);
#endif
    }
  }
  stream->print(ESPHOME_F("]}"));
  request->send(stream);
}
void CaptivePortal::handle_wifisave(AsyncWebServerRequest *request) {
  const auto &ssid = request->arg(ESPHOME_F("ssid"));
  const auto &psk = request->arg(ESPHOME_F("psk"));
  const auto &oven = request->arg(ESPHOME_F("name"));   // oven name (optional field)
  const auto &lang = request->arg(ESPHOME_F("lang"));   // oven language: "0" French, "1" English
  ESP_LOGI(TAG,
           "Requested WiFi Settings Change:\n"
           "  SSID='%s'\n"
           "  Password=" LOG_SECRET("'%s'"),
           ssid.c_str(), psk.c_str());
#ifdef USE_ESP8266
  // ESP8266 is single-threaded, call directly
  wifi::global_wifi_component->save_wifi_sta(ssid.c_str(), psk.c_str());
#else
  // Defer save to main loop thread to avoid NVS operations from HTTP thread
  this->defer([ssid, psk, oven, lang]() {
    if (on_lang_ && lang.size() > 0) on_lang_(atoi(lang.c_str()));
    if (on_name_ && oven.size() > 0) {
      // mDNS-compatible characters only (the page filters them too): letters,
      // digits, hyphen; spaces / underscores become a hyphen, others dropped
      std::string n;
      for (const char *p = oven.c_str(); *p && n.size() < 24; p++) {
        char ch = *p;
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-') n += ch;
        else if ((ch == ' ' || ch == '_') && !n.empty() && n.back() != '-') n += '-';
      }
      if (!n.empty()) on_name_(n);
    }
    if (on_save_) on_save_(std::string(ssid.c_str()), std::string(psk.c_str()));   // oven: wifi_ui.h
    else wifi::global_wifi_component->save_wifi_sta(ssid.c_str(), psk.c_str());
  });
#endif
  request->send(200, ESPHOME_F("text/plain"), ESPHOME_F("Saved. Connecting..."));
}

void CaptivePortal::setup() {
  // Disable loop by default - will be enabled when captive portal starts
  this->disable_loop();
}
void CaptivePortal::start() {
  // Each start takes a web server reference that end() returns once
  if (this->active_)
    return;
  this->base_->init();
  if (!this->initialized_) {
    this->base_->add_handler_without_auth(this);
  }

  this->dns_.start(wifi::global_wifi_component->wifi_soft_ap_ip());

  this->initialized_ = true;
  this->active_ = true;

  // Enable loop() now that captive portal is active
  this->enable_loop();

  ESP_LOGV(TAG, "Captive portal started");
}

void CaptivePortal::handleRequest(AsyncWebServerRequest *req) {
#ifdef USE_ESP32
  char url_buf[AsyncWebServerRequest::URL_BUF_SIZE];
  StringRef url = req->url_to(url_buf);
#else
  const auto &url = req->url();
#endif
  if (url == ESPHOME_F("/config.json")) {
    this->handle_config(req);
    return;
  } else if (url == ESPHOME_F("/wifisave")) {
    this->handle_wifisave(req);
    return;
  }

  // All other requests get the captive portal page
  // This includes OS captive portal detection endpoints which will trigger
  // the captive portal when they don't receive their expected responses
  auto *response = req->beginResponse(200, ESPHOME_F("text/html"), INDEX_GZ, sizeof(INDEX_GZ));
#ifdef USE_CAPTIVE_PORTAL_GZIP
  response->addHeader(ESPHOME_F("Content-Encoding"), ESPHOME_F("gzip"));
#else
  response->addHeader(ESPHOME_F("Content-Encoding"), ESPHOME_F("br"));
#endif
  req->send(response);
}

CaptivePortal::CaptivePortal(web_server_base::WebServerBase *base) : base_(base) { global_captive_portal = this; }
float CaptivePortal::get_setup_priority() const {
  // Before WiFi
  return setup_priority::WIFI + 1.0f;
}
void CaptivePortal::dump_config() { ESP_LOGCONFIG(TAG, "Captive Portal:"); }

CaptivePortal *global_captive_portal = nullptr;  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

}  // namespace esphome::captive_portal

#endif
