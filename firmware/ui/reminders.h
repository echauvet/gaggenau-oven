// Reminders sent through the API (MCP server, Home Assistant): "turn the
// chicken over in 20 min". Kept on the oven (an assistant cannot wake up by
// itself later), in RAM only: a restart forgets them. Scheduling shows the
// remote order window; when due, the 1 s interval of four.yaml shows the
// message over any page and rings until the screen is touched.
// A reminder leaves the list only when its message is touched: if another
// message replaces it on the screen (tip alarm), it shows again afterwards.
//
// Optional picture at the right of the message (MCP notify tool, image
// argument): a still image or an animation, uploaded first in parts
// (notify_image action, base64) then attached by notify_pic. Kept in PSRAM,
// LVGL RGB565A8 frames (RGB565 little-endian plane, then alpha plane).
#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include "esp_heap_caps.h"
#include "mbedtls/base64.h"
#include "lvgl.h"
#include "lvgl_private.h"   // lv_image_cache_drop(), lv_image_header_cache_drop()
#include "esphome/core/hal.h"   // millis()
#include "esphome/core/log.h"
#include "anim_step.h"   // utf8_copy()
#include "mem_guard.h"   // PSRAM reserve

namespace reminders {

static constexpr int MAX = 4;                 // pending at once
static constexpr size_t LEN = 64;             // bytes: two lines of the message card
static constexpr uint32_t MAX_DELAY_S = 86400;   // 24 h (millis() differences stay valid)

// Pictures: side, frames and PSRAM budget (one picture, all pictures)
static constexpr int PIC_SIDE = 112;
static constexpr int PIC_FRAMES = 16;
static constexpr size_t PIC_MAX_BYTES = 192 * 1024;
static constexpr size_t PIC_BUDGET = 384 * 1024;

// A picture: one PSRAM block holding the frame descriptors, then the pixels
struct Pic {
  uint8_t *block;          // nullptr = no picture
  size_t bytes;            // pixel bytes (all frames)
  uint8_t frames;
  uint16_t delay_ms;       // time per frame (animation)
  lv_image_dsc_t *dsc;     // frames[], in the block
};

static inline void pic_free(Pic &p) {
  if (p.block == nullptr) return;
  for (int i = 0; i < p.frames; i++) {   // LVGL caches keyed by the descriptor address
    lv_image_cache_drop(&p.dsc[i]);
    lv_image_header_cache_drop(&p.dsc[i]);
  }
  heap_caps_free(p.block);
  p = {};
}

struct Item {
  bool used;
  bool shown;        // message on the screen, not touched yet
  bool cancelled;    // cancelled while shown: freed when its message goes
  uint32_t seq;      // identifies the reminder once on the screen (done())
  uint32_t due_ms;
  char text[LEN];
  Pic pic;
};
static Item items_[MAX] = {};
static uint32_t seq_ = 0;
static char last_[LEN] = "";   // latest scheduled: text and delay in minutes (order window)
static int last_min_ = 0;
static bool last_ok_ = false;  // latest notify call accepted (its API response)
static uint32_t showing_ = 0;  // reminder whose message is on the screen (0: none)
static uint32_t ring_at_ = 0;  // its next ring (millis)

// Picture being uploaded (notify_image), attached by the next notify_pic
static Pic stage_ = {};
static size_t stage_got_ = 0;

static inline size_t pic_bytes_used_() {
  size_t n = stage_.bytes;
  for (auto &r : items_)
    if (r.used) n += r.pic.bytes;
  return n;
}

static inline void release_(Item &r) {
  pic_free(r.pic);
  r.used = r.shown = r.cancelled = false;
}

// Upload, part 1: a new picture of w x h pixels, `frames` frames of delay_ms.
// Any picture being uploaded is dropped. False when too big or over budget.
static inline bool pic_begin(int w, int h, int frames, int delay_ms) {
  pic_free(stage_);
  stage_got_ = 0;
  if (w < 1 || h < 1 || w > PIC_SIDE || h > PIC_SIDE || frames < 1 || frames > PIC_FRAMES) return false;
  const size_t frame = (size_t) w * h * 3, bytes = frame * frames;
  if (bytes > PIC_MAX_BYTES || pic_bytes_used_() + bytes > PIC_BUDGET) return false;
  const size_t head = sizeof(lv_image_dsc_t) * frames;
  if (!mem_guard::psram_room(head + bytes, "reminder picture")) return false;
  auto *block = (uint8_t *) heap_caps_malloc(head + bytes, MALLOC_CAP_SPIRAM);
  if (block == nullptr) return false;
  stage_ = {block, bytes, (uint8_t) frames, (uint16_t) (delay_ms < 20 ? 20 : delay_ms > 5000 ? 5000 : delay_ms),
            (lv_image_dsc_t *) block};
  for (int i = 0; i < frames; i++) {
    lv_image_dsc_t &d = stage_.dsc[i];
    memset(&d, 0, sizeof(d));
    d.header.magic = LV_IMAGE_HEADER_MAGIC;
    d.header.cf = LV_COLOR_FORMAT_RGB565A8;
    d.header.w = w;
    d.header.h = h;
    d.header.stride = w * 2;   // of the RGB565 plane; the alpha plane follows it
    d.data_size = frame;
    d.data = block + head + i * frame;
  }
  return true;
}

// Upload, part 2: base64 bytes at offset (in order). Returns the bytes received
// so far, or -1 on error (the picture is dropped).
static inline int pic_part(size_t offset, const char *b64, size_t len) {
  if (stage_.block == nullptr || offset != stage_got_) {
    pic_free(stage_);
    return -1;
  }
  uint8_t *dst = (uint8_t *) stage_.dsc[0].data + offset;
  size_t out = 0;
  if (mbedtls_base64_decode(dst, stage_.bytes - offset, &out, (const unsigned char *) b64, len) != 0) {
    pic_free(stage_);
    return -1;
  }
  stage_got_ += out;
  return (int) stage_got_;
}

// Adds a reminder due in delay_s seconds (clamped to 24 h), with the uploaded
// picture if with_pic (complete upload required). Spaces around the text are
// trimmed. False when empty, or MAX are pending (the one on the screen counts).
static inline bool schedule(const std::string &message, int32_t delay_s, bool with_pic) {
  size_t a = message.find_first_not_of(" \t\r\n");
  if (a == std::string::npos) return false;
  std::string text = message.substr(a, message.find_last_not_of(" \t\r\n") - a + 1);
  if (with_pic && (stage_.block == nullptr || stage_got_ != stage_.bytes)) {
    ESP_LOGW("notify", "picture missing or incomplete: \"%s\" ignored", text.c_str());
    return false;
  }
  uint32_t d = delay_s < 0 ? 0 : (uint32_t) delay_s < MAX_DELAY_S ? (uint32_t) delay_s : MAX_DELAY_S;
  for (auto &r : items_)
    if (!r.used) {
      r.used = true;
      r.shown = r.cancelled = false;
      r.seq = ++seq_;
      r.due_ms = esphome::millis() + d * 1000u;
      utf8_copy(r.text, LEN, text.c_str());
      utf8_copy(last_, LEN, text.c_str());
      last_min_ = (int) ((d + 59) / 60);
      if (with_pic) {
        r.pic = stage_;   // the picture moves to the reminder
        stage_ = {};
        stage_got_ = 0;
      }
      ESP_LOGI("notify", "reminder in %u s%s: %s", (unsigned) d, with_pic ? " (picture)" : "", r.text);
      return true;
    }
  ESP_LOGW("notify", "%d reminders already pending: \"%s\" ignored", MAX, text.c_str());
  return false;
}

// Reminders kept: waiting, or on the screen and not touched yet.
static inline int pending() {
  int n = 0;
  for (auto &r : items_) n += r.used && !r.cancelled;
  return n;
}

// Every reminder dropped, and the picture being uploaded. A message on the
// screen keeps its picture until it goes (off_screen()).
static inline void clear() {
  pic_free(stage_);
  stage_got_ = 0;
  for (auto &r : items_) {
    if (!r.used) continue;
    if (r.shown) r.cancelled = true;
    else release_(r);
  }
}

// Earliest reminder due at now_ms: its text copied to out and its id to seq.
// It stays in the list until done(seq) (message touched).
static inline bool next_due(uint32_t now_ms, char *out, size_t n, uint32_t *seq) {
  Item *best = nullptr;
  for (auto &r : items_)
    if (r.used && !r.cancelled && (int32_t) (now_ms - r.due_ms) >= 0 &&
        (best == nullptr || (int32_t) (r.due_ms - best->due_ms) < 0))
      best = &r;
  if (best == nullptr) return false;
  utf8_copy(out, n, best->text);
  *seq = best->seq;
  return true;
}

static inline Item *find_(uint32_t seq) {
  for (auto &r : items_)
    if (r.used && r.seq == seq) return &r;
  return nullptr;
}

// Picture of reminder seq (nullptr: none), marked as on the screen
static inline const Pic *on_screen(uint32_t seq) {
  Item *r = find_(seq);
  if (r == nullptr) return nullptr;
  r->shown = true;
  showing_ = seq;
  return r->pic.block != nullptr ? &r->pic : nullptr;
}
// Message of reminder seq gone (touched or replaced): freed if cancelled meanwhile
static inline void off_screen(uint32_t seq) {
  if (showing_ == seq) showing_ = 0;
  Item *r = find_(seq);
  if (r == nullptr) return;
  r->shown = false;
  if (r->cancelled) release_(*r);
}
// Message of reminder seq touched: removed with its picture
static inline void done(uint32_t seq) {
  Item *r = find_(seq);
  if (r != nullptr) release_(*r);
}

}  // namespace reminders
