// OTA progress display (four.yaml, ota: on_begin / on_progress / on_end).
//
// ESPHome blocks its main loop for the whole OTA data transfer and calls
// on_progress about once per second: each report redraws the bar and the
// percentage directly, then forces an immediate refresh (lv_refr_now).
//
// No smoothing task any more: it needed a 16 kB stack in internal RAM, and
// once the Bluetooth stack was running that allocation failed silently, so
// nothing redrew the screen and the progress stayed at 00 %.
//
// Versions: "current to new" line under the title. The new version is not
// sent by the OTA protocol, so every firmware carries a tag in its read-only
// data, in the first part of the image (~665 kB, 1.2.95):
//     "\x01FOURG-VERSION:1.1.19|Dec  1 2026 02:35:12|1\x02"
//      version | compile date and time | diagnostic instrumentation (0/1)
// Firmwares 1.1.14-1.1.18 only had the version. The image is written
// sequentially (the rest of the partition still holds older data), so the
// first SCAN_BYTES of the target partition are read back once SCAN_PCT is
// received.
//
// Confirmation: at that point nothing is installed yet (the boot partition
// only changes at the very end; the running firmware is untouched), so the
// transfer is paused for 5 s on a panel showing both versions with their
// compile date, whether the new one holds diagnostic instrumentation, a
// countdown and a CANCEL button. The OTA client waits (its data timeout is
// over 100 s). Cancel = the ESPHome OTA backend is aborted: its next write
// fails, ESPHome ends the update with an error (on_error, shown as
// "cancelled"), no reboot, the old firmware stays.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "esp_attr.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esphome/core/application.h"
#include "esphome/core/defines.h"
#include "esphome/core/hal.h"
#include "esphome/components/esphome/ota/ota_esphome.h"
#include "lvgl.h"
#include "i18n.h"
#include "anim_step.h"   // label_set()

// Diagnostic instrumentation built into THIS firmware (FW_INSTRUMENTED,
// instrumentation.h: one switch in four.yaml), announced on the confirmation
// screen when this firmware is the one being installed.
#include "instrumentation.h"
#define FW_STR2(x) #x
#define FW_STR(x) FW_STR2(x)

// Version tag of this firmware (kept by the linker: read through tag_ptr_)
extern "C" __attribute__((used)) const char FOURG_VERSION_TAG[] =
    "\x01" "FOURG-VERSION:" ESPHOME_PROJECT_VERSION "|" __DATE__ " " __TIME__ "|" FW_STR(FW_INSTRUMENTED) "\x02";

namespace ota_view {

// ---- Private member access: ESPHomeOTAComponent::backend_ (cancel) ---------
// Same standard explicit-instantiation idiom as pid_autotune.h.
struct TagBackend {
  using type = esphome::ota::OTABackendPtr esphome::ESPHomeOTAComponent::*;
  friend type access(TagBackend);
};
template<typename Tag, typename Tag::type M> struct OtaStealer {
  friend typename Tag::type access(Tag) { return M; }
};
template struct OtaStealer<TagBackend, &esphome::ESPHomeOTAComponent::backend_>;

struct FwInfo {
  char ver[16];
  char when[20];    // "01/12/2026 02:35"
  bool instr;
};

static lv_obj_t *bar_ = nullptr, *label_ = nullptr, *ver_ = nullptr;
static int shown_pct_ = -1;
// Search of the new version's tag. Its place moves as the firmware grows ("?"
// shown when it is beyond SCAN_BYTES). SCAN_PCT must cover SCAN_BYTES even if
// the progress counts the compressed bytes (45 % of 2.0 MB = 900 kB), so that
// the older data left in the partition is never read.
static constexpr float SCAN_PCT = 45.0f;
static constexpr size_t SCAN_BYTES = 800 * 1024;
static int scan_step_ = 0;        // 0: not searched yet, 1: searched
static FwInfo cur_{}, new_{};
static bool new_known_ = false;
// Volatile pointer: a real reference to the tag, so the linker keeps it
static const char *volatile tag_ptr_ = FOURG_VERSION_TAG;

// Confirmation panel (four.yaml, page_ota) and hooks
static lv_obj_t *c_panel_ = nullptr, *c_cur_ = nullptr, *c_new_ = nullptr, *c_instr_ = nullptr,
                *c_count_ = nullptr;
static esphome::ESPHomeOTAComponent *ota_ = nullptr;
static void (*poll_)() = nullptr;   // runs the touch screen (main loop is blocked)
static volatile bool cancel_req_ = false;
static bool cancelled_ = false;

// "Dec  1 2026" + "02:35:12" -> "01/12/2026 02:35"
static inline void fmt_when(const char *date, const char *time, char *out, size_t n) {
  static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
  int m = 0;
  for (int i = 0; i < 12; i++)
    if (strncmp(date, months + i * 3, 3) == 0) m = i + 1;
  int d = atoi(date + 4), y = atoi(date + 7);
  snprintf(out, n, "%02d/%02d/%04d %.5s", d, m, y, time);
}

// "1.1.19|Dec  1 2026 02:35:12|1" (or only "1.1.18") -> FwInfo
static inline void parse(const char *p, size_t len, FwInfo &f) {
  f = FwInfo{};
  char tmp[64];
  if (len >= sizeof(tmp)) len = sizeof(tmp) - 1;
  memcpy(tmp, p, len);
  tmp[len] = 0;
  char *bar1 = strchr(tmp, '|');
  if (bar1) *bar1 = 0;
  snprintf(f.ver, sizeof(f.ver), "%.*s", (int) sizeof(f.ver) - 1, tmp[0] ? tmp : "?");
  if (bar1 == nullptr) return;
  char *dt = bar1 + 1;
  char *bar2 = strchr(dt, '|');
  if (bar2) {
    *bar2 = 0;
    f.instr = bar2[1] == '1';
  }
  if (strlen(dt) >= 20) {   // "Mmm dd yyyy hh:mm:ss"
    dt[11] = 0;
    fmt_when(dt, dt + 12, f.when, sizeof(f.when));
  }
}

static inline void show_versions() {
  if (ver_ == nullptr) return;
  // Nothing until the new version is read back (SCAN_PCT received): no
  // "Version x to ?" in the meantime
  if (!new_known_) {
    label_set(ver_, "");
    return;
  }
  char b[80];
  snprintf(b, sizeof(b), tr(S_FMT_OTA_VERSIONS), cur_.ver, new_.ver);
  label_set(ver_, b);
}

// Searches the first `limit` bytes of the partition being written for the tag
static inline bool find_new_version(size_t limit) {
  const esp_partition_t *p = esp_ota_get_next_update_partition(nullptr);
  if (p == nullptr) return false;
  if (limit > p->size) limit = p->size;
  static const char key[] = "FOURG-VERSION:";
  const size_t kl = sizeof(key) - 1;
  EXT_RAM_BSS_ATTR static uint8_t buf[4096 + 64];   // in PSRAM
  size_t keep = 0;   // bytes carried over from the previous block
  for (size_t off = 0; off < limit; off += 4096) {
    if (esp_partition_read(p, off, buf + keep, 4096) != ESP_OK) return false;
    size_t n = keep + 4096;
    for (size_t i = 1; i + kl < n; i++) {
      if (buf[i - 1] != 0x01 || memcmp(buf + i, key, kl) != 0) continue;
      size_t j = i + kl, k = 0;
      while (j < n && buf[j] != 0x02 && k < 60 && buf[j] >= 0x20 && buf[j] < 0x7F) { j++; k++; }
      if (j < n && buf[j] == 0x02 && k > 0) {
        parse((const char *) buf + i + kl, k, new_);
        return true;
      }
    }
    keep = 64;   // tag cut across two blocks
    memmove(buf, buf + n - keep, keep);
  }
  return false;
}

// Confirmation widgets and hooks (on_begin, before start())
static inline void set_confirm(lv_obj_t *panel, lv_obj_t *cur, lv_obj_t *nw, lv_obj_t *instr, lv_obj_t *count,
                               esphome::ESPHomeOTAComponent *ota, void (*poll)()) {
  c_panel_ = panel;
  c_cur_ = cur;
  c_new_ = nw;
  c_instr_ = instr;
  c_count_ = count;
  ota_ = ota;
  poll_ = poll;
}

// CANCEL button of the confirmation panel
static inline void cancel() { cancel_req_ = true; }
// The update ended because the user cancelled it (on_error)
static inline bool cancelled() { return cancelled_; }

// 5 s pause with both versions, countdown and CANCEL. The main loop is
// blocked by the OTA: the touch screen and LVGL are run here by hand.
static inline void confirm() {
  if (c_panel_ == nullptr) return;
  char b[96];
  snprintf(b, sizeof(b), tr(S_FMT_OTA_CURRENT), cur_.ver, cur_.when);
  label_set(c_cur_, b);
  snprintf(b, sizeof(b), tr(S_FMT_OTA_NEW), new_known_ ? new_.ver : "?", new_known_ ? new_.when : "");
  label_set(c_new_, b);
  if (new_known_ && new_.instr) lv_obj_set_hidden(c_instr_, false);
  else                          lv_obj_set_hidden(c_instr_, true);
  lv_obj_set_hidden(c_panel_, false);
  lv_obj_move_foreground(c_panel_);
  cancel_req_ = false;
  uint32_t t0 = esphome::millis();
  int shown = -1;
  while (!cancel_req_) {
    uint32_t el = esphome::millis() - t0;
    if (el >= 5000) break;
    int left = 5 - (int) (el / 1000);
    if (left != shown) {
      shown = left;
      char c[4];
      snprintf(c, sizeof(c), "%d", left);
      label_set(c_count_, c);
    }
    if (poll_) poll_();
    lv_timer_handler();
    esphome::App.feed_wdt();
    esphome::delay(15);
  }
  lv_obj_set_hidden(c_panel_, true);
  lv_refr_now(nullptr);
  if (cancel_req_ && ota_ != nullptr) {
    cancelled_ = true;
    auto &backend = ota_->*access(TagBackend{});
    if (backend) backend->abort();   // next write fails -> on_error
  }
}

// on_begin, after the OTA page is shown: bar in 1/1000 (0..1000)
static inline void start(lv_obj_t *bar, lv_obj_t *label, lv_obj_t *ver) {
  bar_ = bar;
  label_ = label;
  ver_ = ver;
  shown_pct_ = -1;
  scan_step_ = 0;
  new_known_ = false;
  cancelled_ = false;
  // Current version: from this firmware's own tag
  const char *t = tag_ptr_;
  const char *c = strchr(t, ':');
  const char *e = c ? strchr(c, '\x02') : nullptr;
  if (c && e) parse(c + 1, (size_t) (e - c - 1), cur_);
  show_versions();
}

// on_progress (about once per second, main loop): direct redraw
static inline void report(float pct) {
  if (bar_ == nullptr || cancelled_) return;
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  lv_bar_set_value(bar_, (int32_t) (pct * 10.0f), LV_ANIM_OFF);
  int p = (int) pct;
  if (p != shown_pct_) {
    shown_pct_ = p;
    char buf[8];
    snprintf(buf, sizeof(buf), "%02d%%", p);
    label_set(label_, buf);
  }
  lv_refr_now(nullptr);
  // New version read back, then the 5 s confirmation (CANCEL possible)
  if (scan_step_ == 0 && pct >= SCAN_PCT) {
    scan_step_ = 1;
    new_known_ = find_new_version(SCAN_BYTES);
    show_versions();
    confirm();
  }
}


}  // namespace ota_view
