// System helpers used by the Settings > Info page (four.yaml, update_info script).
#pragma once
#include <cstdio>
#include <cstring>
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "i18n.h"

// Cause of the last reboot, in plain words
static inline const char *info_reset_reason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return tr(S_RST_POWERON);
    case ESP_RST_SW:        return tr(S_RST_SW);
    case ESP_RST_PANIC:     return tr(S_RST_PANIC);
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return tr(S_RST_WDT);
    case ESP_RST_BROWNOUT:  return tr(S_RST_BROWNOUT);
    case ESP_RST_DEEPSLEEP: return tr(S_RST_DEEPSLEEP);
    case ESP_RST_EXT:       return tr(S_RST_EXT);
    default:                return tr(S_RST_UNKNOWN);
  }
}

// Bytes -> "12.3 MB" / "85 KB" (formats and units from i18n.h)
static inline void info_size(char *b, size_t n, size_t bytes) {
  if (bytes >= 1024 * 1024)
    snprintf(b, n, tr(S_FMT_SIZE_MB), bytes / (1024.0 * 1024.0));
  else
    snprintf(b, n, tr(S_FMT_SIZE_KB), (unsigned) (bytes / 1024));
}

// ---- CPU load of the two cores ---------------------------------------------
// Load = 100 % minus the share of time given to the core's FreeRTOS idle task,
// measured between two samples (FreeRTOS run-time stats, esp_timer clock in
// µs, 64-bit counter: CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS in four.yaml).
// cpu_sample() is called every 2 s by four.yaml (always, so the value is
// right as soon as the Info page opens); cpu_load[] holds the last result.
static int cpu_load[2] = {-1, -1};

static inline void cpu_sample() {
  static uint64_t prev_idle[2] = {0, 0};
  static int64_t prev_t = 0;
  int64_t now = esp_timer_get_time();
  for (int c = 0; c < 2; c++) {
    uint64_t idle = ulTaskGetIdleRunTimeCounterForCore(c);
    if (prev_t != 0 && now > prev_t) {
      double share = (double) (idle - prev_idle[c]) / (double) (now - prev_t);
      int load = (int) (100.0 - share * 100.0 + 0.5);
      cpu_load[c] = load < 0 ? 0 : (load > 100 ? 100 : load);
    }
    prev_idle[c] = idle;
  }
  prev_t = now;
}

// "12 % / 34 %" (core 0 / core 1), "-" before the first measurement
static inline void cpu_text(char *b, size_t n) {
  if (cpu_load[0] < 0) snprintf(b, n, "-");
  else snprintf(b, n, "%d %% / %d %%", cpu_load[0], cpu_load[1]);
}

#include "instrumentation.h"

// ---- CPU per task (Settings > Info) ----------------------------------------
#if FW_INSTRUMENTED
// FreeRTOS run-time counters (µs) of every task, sampled every 2 s with
// cpu_sample(): share of ONE core used by each task over the last window.
// The ESPHome loop (loopTask, core 1) runs LVGL too: LVGL's refresh time
// (layout + drawing + sending to the panel, LV_EVENT_REFR_START -> READY) is
// timed separately and shown under it, so loopTask = LVGL + the rest.
// Diagnostic instrumentation: compiled only with FW_INSTRUMENTED (instrumentation.h).
#include <algorithm>
#include "esp_attr.h"
#include "freertos/idf_additions.h"

// LVGL profile (defined below, after task_stats)
static inline void lvprof_main_task(TaskHandle_t h);
static inline void lvprof_roll();

namespace task_stats {

static constexpr int MAX = 48;   // uxTaskGetSystemState() returns 0 if too small
struct Prev { TaskHandle_t h; configRUN_TIME_COUNTER_TYPE rt; };
struct Row { char name[configMAX_TASK_NAME_LEN + 1]; int core; float pct; bool loop; };
EXT_RAM_BSS_ATTR static TaskStatus_t st_[MAX];   // in PSRAM
EXT_RAM_BSS_ATTR static Prev prev_[MAX];
EXT_RAM_BSS_ATTR static Row rows_[MAX];
static int n_prev_ = 0, n_rows_ = 0;
static int64_t t_prev_ = 0;
static float lvgl_pct_ = -1.0f;

// LVGL refresh timing
static int64_t lv_t0_ = 0;
static uint64_t lv_busy_ = 0, lv_busy_prev_ = 0;
// Page(s) shown during the measurement window
static lv_obj_t *scr_ = nullptr, *win_scr_ = nullptr;
static bool scr_mixed_ = false;
static inline lv_obj_t *window_screen() { return win_scr_; }
// Pixels invalidated (to be redrawn), before LVGL joins the areas
static uint64_t lv_px_ = 0, lv_px_prev_ = 0;
static uint32_t lv_px_s_ = 0;   // last window, pixels per second
// Smoothness: frames that really drew something, the longest of them and
// the longest gap between two of them (a "hitch" in an animation)
static uint64_t frame_px_mark_ = 0;     // lv_px_ at the previous refresh
static bool frame_draws_ = false;        // the refresh in progress draws
static int64_t frame_last_start_ = 0;    // start of the previous drawn frame
static uint32_t frames_ = 0, frame_max_us_ = 0, gap_max_us_ = 0;
struct Smooth { float fps; float frame_max_ms; float gap_max_ms; };
static Smooth smooth_{0, 0, 0};
// Same, since a mark (diag_ui "mark"): measures exactly one animation
static int64_t mark_t0_ = 0;
static uint32_t m_frames_ = 0, m_frame_max_us_ = 0, m_gap_max_us_ = 0;
static inline void mark() {
  mark_t0_ = esp_timer_get_time();
  m_frames_ = m_frame_max_us_ = m_gap_max_us_ = 0;
  frame_last_start_ = 0;   // no gap counted across the mark
}
static inline Smooth since_mark() {
  float dt = (float) (esp_timer_get_time() - mark_t0_);
  return {dt > 0 ? m_frames_ * 1e6f / dt : 0.0f, m_frame_max_us_ / 1000.0f, m_gap_max_us_ / 1000.0f};
}
static void lv_event_(lv_event_t *e) {
  if (lv_event_get_code(e) == LV_EVENT_REFR_START) {
    lv_t0_ = esp_timer_get_time();
    lv_obj_t *s = lv_screen_active();
    if (scr_ == nullptr) scr_ = s;
    else if (s != scr_) scr_mixed_ = true;
    frame_draws_ = lv_px_ != frame_px_mark_;   // something invalidated since the last refresh
    frame_px_mark_ = lv_px_;
    if (frame_draws_) {
      if (frame_last_start_ != 0) {
        uint32_t gap = (uint32_t) (lv_t0_ - frame_last_start_);
        if (gap < 1000000 && gap > gap_max_us_) gap_max_us_ = gap;   // > 1 s: animation idle, not a hitch
        if (gap > m_gap_max_us_) m_gap_max_us_ = gap;
      }
      frame_last_start_ = lv_t0_;
      frames_++;
      m_frames_++;
    }
  } else if (lv_t0_ != 0) {
    uint32_t d = (uint32_t) (esp_timer_get_time() - lv_t0_);
    lv_busy_ += d;
    if (frame_draws_ && d > frame_max_us_) frame_max_us_ = d;
    if (frame_draws_ && d > m_frame_max_us_) m_frame_max_us_ = d;
    lv_t0_ = 0;
  }
}
// Most redrawn areas (same rectangle invalidated again and again), to find
// which widget makes LVGL redraw: 8 slots, the least used one is recycled
struct Hot { lv_area_t a; uint32_t n; };
static Hot hot_[8], hot_last_[3];
static int hot_last_n_ = 0;
static void lv_inv_(lv_event_t *e) {
  const lv_area_t *a = (const lv_area_t *) lv_event_get_param(e);
  if (a == nullptr) return;
  lv_px_ += (uint64_t) lv_area_get_width(a) * lv_area_get_height(a);
  int lo = 0;
  for (int i = 0; i < 8; i++) {
    if (hot_[i].n != 0 && memcmp(&hot_[i].a, a, sizeof(lv_area_t)) == 0) { hot_[i].n++; return; }
    if (hot_[i].n < hot_[lo].n) lo = i;
  }
  hot_[lo] = {*a, 1};
}
// Takes the 3 biggest (pixels x times) of the window, then starts a new one
static inline void hot_roll_() {
  hot_last_n_ = 0;
  for (int k = 0; k < 3; k++) {
    int best = -1;
    uint64_t bv = 0;
    for (int i = 0; i < 8; i++) {
      uint64_t v = (uint64_t) hot_[i].n * lv_area_get_width(&hot_[i].a) * lv_area_get_height(&hot_[i].a);
      if (hot_[i].n > 1 && v > bv) { bv = v; best = i; }
    }
    if (best < 0) break;
    hot_last_[hot_last_n_++] = hot_[best];
    hot_[best].n = 0;
  }
  for (auto &h : hot_) h.n = 0;
}
// Called once at boot, after LVGL's setup
static inline void hook_lvgl() {
  lv_display_t *d = lv_display_get_default();
  if (d == nullptr) return;
  lv_display_add_event_cb(d, lv_event_, LV_EVENT_REFR_START, nullptr);
  lv_display_add_event_cb(d, lv_event_, LV_EVENT_REFR_READY, nullptr);
  lv_display_add_event_cb(d, lv_inv_, LV_EVENT_INVALIDATE_AREA, nullptr);
  lvprof_main_task(xTaskGetCurrentTaskHandle());   // LVGL profile: loop task only
}

// One measurement window (every 2 s)
static inline void sample() {
  int n = (int) uxTaskGetSystemState(st_, MAX, nullptr);
  int64_t now = esp_timer_get_time();
  float dt = (float) (now - t_prev_);
  bool valid = t_prev_ != 0 && dt > 0;
  n_rows_ = 0;
  for (int i = 0; i < n && valid; i++) {
    configRUN_TIME_COUNTER_TYPE before = 0;   // new task: counted from 0
    for (int k = 0; k < n_prev_; k++)
      if (prev_[k].h == st_[i].xHandle) { before = prev_[k].rt; break; }
    Row &r = rows_[n_rows_++];
    snprintf(r.name, sizeof(r.name), "%s", st_[i].pcTaskName);
    BaseType_t c = xTaskGetCoreID(st_[i].xHandle);
    r.core = (c == 0 || c == 1) ? (int) c : -1;
    r.pct = 100.0f * (float) (st_[i].ulRunTimeCounter - before) / dt;
    r.loop = strcmp(r.name, "loopTask") == 0;
  }
  if (valid) {
    lvgl_pct_ = 100.0f * (float) (lv_busy_ - lv_busy_prev_) / dt;
    lv_px_s_ = (uint32_t) ((double) (lv_px_ - lv_px_prev_) * 1e6 / dt);
    smooth_ = {frames_ * 1e6f / dt, frame_max_us_ / 1000.0f, gap_max_us_ / 1000.0f};
  }
  frames_ = frame_max_us_ = gap_max_us_ = 0;
  lv_busy_prev_ = lv_busy_;
  lv_px_prev_ = lv_px_;
  hot_roll_();
  lvprof_roll();
  // Page shown during the window (nullptr: page changed meanwhile)
  win_scr_ = scr_mixed_ ? nullptr : (scr_ != nullptr ? scr_ : lv_screen_active());
  scr_ = nullptr;
  scr_mixed_ = false;
  n_prev_ = 0;
  for (int i = 0; i < n; i++) prev_[n_prev_++] = {st_[i].xHandle, st_[i].ulRunTimeCounter};
  t_prev_ = now;
  std::sort(rows_, rows_ + n_rows_, [](const Row &a, const Row &b) { return a.pct > b.pct; });
}

// Three columns (name / core / %), at most `lines` tasks, busiest first.
// Idle tasks are left out: core 0/1 load = 100 % - their share.
static inline void text(char *names, size_t nn, char *cores, size_t nc, char *pcts, size_t np, int lines) {
  snprintf(names, nn, "%s", tr(S_INFO_TASK_COL_NAME));
  snprintf(cores, nc, "%s", tr(S_INFO_TASK_COL_CORE));
  snprintf(pcts, np, "%s", tr(S_INFO_TASK_COL_CPU));
  if (n_rows_ == 0) return;
  int shown = 0;
  for (int i = 0; i < n_rows_ && shown < lines; i++) {
    const Row &r = rows_[i];
    if (strncmp(r.name, "IDLE", 4) == 0) continue;
    auto add = [&](const char *nm, const char *co, float p) {
      size_t a = strlen(names), b = strlen(cores), c = strlen(pcts);
      if (a + 1 < nn) {   // "\n" + name, cut to the space left
        names[a] = '\n';
        size_t l = std::min(strlen(nm), nn - a - 2);
        memcpy(names + a + 1, nm, l);
        names[a + 1 + l] = 0;
      }
      snprintf(cores + b, nc - b, "\n%s", co);
      snprintf(pcts + c, np - c, p < 0.05f ? "\n0" : "\n%.1f", p);
    };
    add(r.name, r.core == 0 ? "0" : (r.core == 1 ? "1" : "0/1"), r.pct);
    shown++;
    if (r.loop && lvgl_pct_ >= 0 && shown < lines) {
      char nm[48];
      snprintf(nm, sizeof(nm), "   %s", tr(S_INFO_TASK_LVGL));
      add(nm, "1", lvgl_pct_);
      snprintf(nm, sizeof(nm), "   %s", tr(S_INFO_TASK_REST));
      add(nm, "1", std::max(0.0f, r.pct - lvgl_pct_));
      shown += 2;
    }
  }
}

// One line for Home Assistant (diagnostic text sensor, max 255 chars):
// "loopTask 34.5 (LVGL 30.1, 812 kpx/s) | wifi 3.2 | ..."
static inline void summary(char *b, size_t n) {
  b[0] = 0;
  size_t len = 0;
  for (int i = 0; i < n_rows_ && len + 40 < n; i++) {
    const Row &r = rows_[i];
    if (strncmp(r.name, "IDLE", 4) == 0 || r.pct < 0.5f) continue;
    if (r.loop)
      len += snprintf(b + len, n - len, "%s%s %.1f (LVGL %.1f, %u kpx/s)", len ? " | " : "", r.name, r.pct,
                      lvgl_pct_, (unsigned) (lv_px_s_ / 1000));
    else
      len += snprintf(b + len, n - len, "%s%s %.1f", len ? " | " : "", r.name, r.pct);
    if (len >= n) break;   // truncated (snprintf returns the full length)
  }
  // Most redrawn rectangles: "x,y wxh *count" over the last 2 s
  for (int i = 0; i < hot_last_n_ && len + 40 < n; i++) {
    const lv_area_t &a = hot_last_[i].a;
    len += snprintf(b + len, n - len, " | %d,%d %dx%d *%u", (int) a.x1, (int) a.y1, (int) lv_area_get_width(&a),
                    (int) lv_area_get_height(&a), (unsigned) hot_last_[i].n);
  }
}

}  // namespace task_stats

// ---- LVGL profile (LV_PROFILER points, lv_prof_hooks.h) --------------------
// Inclusive time of each LVGL function / tag in the loop task (outermost
// call only when it recurses), over the same 2 s window as task_stats.
namespace lvprof {
struct Entry { const char *tag; uint64_t us; uint32_t n; int depth; int64_t t0; };
static constexpr int MAX = 48;
static Entry e_[MAX];
static int n_ = 0;
static TaskHandle_t main_ = nullptr;   // LVGL's task (loopTask)
struct Last { const char *tag; float pct; float per_s; };
EXT_RAM_BSS_ATTR static Last last_[MAX];   // report, every 2 s: PSRAM
static int n_last_ = 0;
static int64_t t_win_ = 0;

static inline Entry *find_(const char *tag) {
  for (int i = 0; i < n_; i++)
    if (e_[i].tag == tag) return &e_[i];
  if (n_ >= MAX) return nullptr;
  e_[n_] = {tag, 0, 0, 0, 0};
  return &e_[n_++];
}
// Window end (every 2 s, from task_stats::sample)
static inline void roll() {
  int64_t now = esp_timer_get_time();
  float dt = (float) (now - t_win_);
  n_last_ = 0;
  if (t_win_ != 0 && dt > 0)
    for (int i = 0; i < n_; i++)
      if (e_[i].n > 0) last_[n_last_++] = {e_[i].tag, 100.0f * e_[i].us / dt, e_[i].n * 1e6f / dt};
  for (int i = 0; i < n_; i++) { e_[i].us = 0; e_[i].n = 0; }
  t_win_ = now;
  std::sort(last_, last_ + n_last_, [](const Last &a, const Last &b) { return a.pct > b.pct; });
}
// "lv_display_refr_timer 25.1%@45 | layout 3.0%@45 | ..." (% of a core, calls/s)
static inline void summary(char *b, size_t n) {
  b[0] = 0;
  size_t len = 0;
  for (int i = 0; i < n_last_ && len + 48 < n; i++) {
    if (last_[i].pct < 0.2f) break;
    len += snprintf(b + len, n - len, "%s%s %.1f%%@%.0f", len ? " | " : "", last_[i].tag, last_[i].pct,
                    last_[i].per_s);
    if (len >= n) break;
  }
}
}  // namespace lvprof

// ---- Drawing time per object (LV_EVENT_DRAW_MAIN_BEGIN -> _END) ------------
// Time the loop task spends preparing the drawing of each object (its own
// part, children excluded), to find which widget makes a refresh expensive.
// attach() hooks every object of a page tree (once, at boot).
namespace objprof {
struct Entry { lv_obj_t *o; uint64_t us; uint32_t n; };
static constexpr int MAX = 64;
static Entry e_[MAX];
static int n_ = 0;
static int64_t t0_ = 0;
static lv_obj_t *cur_ = nullptr;
struct Last { lv_obj_t *o; float pct; float per_s; };
EXT_RAM_BSS_ATTR static Last last_[MAX];   // report, every 2 s: PSRAM
static int n_last_ = 0;
static int64_t t_win_ = 0;

static void cb_(lv_event_t *e) {
  lv_obj_t *o = (lv_obj_t *) lv_event_get_current_target(e);
  if (lv_event_get_code(e) == LV_EVENT_DRAW_MAIN_BEGIN) {
    cur_ = o;
    t0_ = esp_timer_get_time();
    return;
  }
  if (o != cur_) return;
  uint64_t dt = (uint64_t) (esp_timer_get_time() - t0_);
  cur_ = nullptr;
  for (int i = 0; i < n_; i++)
    if (e_[i].o == o) { e_[i].us += dt; e_[i].n++; return; }
  if (n_ < MAX) e_[n_++] = {o, dt, 1};
}
// An object deleted (boot animation...) leaves the tables: no pointer to
// freed memory is read afterwards
static void deleted_(lv_event_t *e) {
  lv_obj_t *o = (lv_obj_t *) lv_event_get_current_target(e);
  for (int i = 0; i < n_; i++)
    if (e_[i].o == o) e_[i] = e_[--n_];
  for (int i = 0; i < n_last_; i++)
    if (last_[i].o == o) last_[i].o = nullptr;
  if (cur_ == o) cur_ = nullptr;
}
static inline void attach(lv_obj_t *root) {
  lv_obj_add_event_cb(root, cb_, LV_EVENT_DRAW_MAIN_BEGIN, nullptr);
  lv_obj_add_event_cb(root, cb_, LV_EVENT_DRAW_MAIN_END, nullptr);
  lv_obj_add_event_cb(root, deleted_, LV_EVENT_DELETE, nullptr);
  for (uint32_t i = 0; i < lv_obj_get_child_count(root); i++) attach(lv_obj_get_child(root, i));
}
static inline void roll() {
  int64_t now = esp_timer_get_time();
  float dt = (float) (now - t_win_);
  n_last_ = 0;
  if (t_win_ != 0 && dt > 0)
    for (int i = 0; i < n_; i++)
      if (e_[i].n > 0) last_[n_last_++] = {e_[i].o, 100.0f * e_[i].us / dt, e_[i].n * 1e6f / dt};
  n_ = 0;   // objects re-registered at their next draw
  t_win_ = now;
  std::sort(last_, last_ + n_last_, [](const Last &a, const Last &b) { return a.pct > b.pct; });
}
// "arc 8,8 236x236 3.1%@40 | ..." (class, screen area, % of a core, draws/s)
static inline void summary(char *b, size_t n) {
  b[0] = 0;
  size_t len = 0;
  for (int i = 0; i < n_last_ && len + 56 < n; i++) {
    if (last_[i].pct < 0.1f) break;
    lv_obj_t *o = last_[i].o;
    if (o == nullptr) continue;   // deleted since
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    // (lv_obj_class_t is private in LVGL 9: known classes compared instead)
    const char *cls = lv_obj_check_type(o, &lv_label_class)    ? "label"
                      : lv_obj_check_type(o, &lv_image_class)  ? "image"
                      : lv_obj_check_type(o, &lv_arc_class)    ? "arc"
                      : lv_obj_check_type(o, &lv_bar_class)    ? "bar"
                      : lv_obj_check_type(o, &lv_button_class) ? "button"
                      : lv_obj_check_type(o, &lv_obj_class)    ? "obj"
                                                               : "other";
    len += snprintf(b + len, n - len, "%s%s %d,%d %dx%d %.1f%%@%.0f", len ? " | " : "", cls,
                    (int) a.x1, (int) a.y1, (int) lv_area_get_width(&a), (int) lv_area_get_height(&a),
                    last_[i].pct, last_[i].per_s);
    if (len >= n) break;
  }
}
}  // namespace objprof

static inline void lvprof_main_task(TaskHandle_t h) { lvprof::main_ = h; }
static inline void lvprof_roll() {
  lvprof::roll();
  objprof::roll();
}

extern "C" void lvprof_begin(const char *tag) {
  if (lvprof::main_ == nullptr || xTaskGetCurrentTaskHandle() != lvprof::main_) return;
  lvprof::Entry *e = lvprof::find_(tag);
  if (e != nullptr && e->depth++ == 0) e->t0 = esp_timer_get_time();
}
extern "C" void lvprof_end(const char *tag) {
  if (lvprof::main_ == nullptr || xTaskGetCurrentTaskHandle() != lvprof::main_) return;
  lvprof::Entry *e = lvprof::find_(tag);
  if (e == nullptr || e->depth == 0) return;
  if (--e->depth == 0) {
    e->us += (uint64_t) (esp_timer_get_time() - e->t0);
    e->n++;
  }
}

#else
// Without instrumentation: same calls, doing nothing
namespace task_stats {
static inline void hook_lvgl() {}
static inline void sample() {}
static inline void text(char *names, size_t, char *cores, size_t, char *pcts, size_t, int) {
  names[0] = cores[0] = pcts[0] = 0;
}
static inline void summary(char *b, size_t) { b[0] = 0; }
static inline lv_obj_t *window_screen() { return nullptr; }
}  // namespace task_stats
#endif  // FW_INSTRUMENTED
