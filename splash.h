// Boot animation ("splash"), in the spirit of a Gaggenau start-up screen:
// black screen, the wordmark revealed by a soft wipe, a brushed-steel shine
// running over the letters, a thin light line, "SINCE 1683", the firmware
// version in the bottom-right corner, the oven model bottom-left, then a fade to the first page.
// With a synthesized sound (whoosh, warm chord strike, shimmer). 5 s in all.
//
// ===== ON / OFF =============================================================
// BOOT_SPLASH_ENABLED 0: no animation and no sound at boot (silent boot).
// Set in four.yaml, BUILD SETTINGS at the top (boot_splash). Everything else
// (image, script) can stay: four.yaml only calls splash::build() /
// play_splash when it's 1.
#ifndef BOOT_SPLASH_ENABLED
#define BOOT_SPLASH_ENABLED 1
#endif
// ============================================================================
//
// Timeline (ms from splash::run(), called when the speaker is running so the
// picture and the sound start together):
//      0-1000  whoosh rising                    250-1450  logo wipe reveal
//   1000       chord strike (logo revealed)     600-1900  light line opens
//   1600-2700  shimmer                         1600-2650  shine on the letters
//   4100-4800  sound fades out                 2100-2900  tagline, version
//                                               4000-4300  backlight down (bl_fade.h)
//                                               4300-4650  page shown, backlight up
//                                               4550-5000  page fades in
//
// Layers: the letters are a steel plate (logo_box background) seen through
// a stencil (icons/logo_stencil.png, gen_logo.py: black, letters cut out).
// The shine band slides on the plate *under* the stencil, so it only lights
// the letters. The wipe cover (black, soft left edge) slides over it all.
// Everything lives on LVGL's top layer, above every page; the splash is
// clickable so a touch during the animation can't press anything below.
#pragma once
#include <functional>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include "esp_attr.h"
#include "esphome/core/defines.h"
#include "lvgl.h"
#include "i18n.h"
#include "bl_fade.h"

namespace splash {

static constexpr bool ENABLED = BOOT_SPLASH_ENABLED != 0;

// ---- Picture ---------------------------------------------------------------
static constexpr int EDGE = 80;          // soft edge of the wipe (px)
static constexpr int BAND = 46;          // half width of the shine (px)
static constexpr uint32_t STEEL = 0xB4B8C0;

static lv_obj_t *root_ = nullptr, *box_ = nullptr, *cover_ = nullptr, *shine_l_ = nullptr,
                *shine_r_ = nullptr, *line_ = nullptr, *tag_ = nullptr, *ver_ = nullptr, *model_ = nullptr,
                *fade_ = nullptr;
static int logo_w_ = 0, line_w_ = 0;
// Boot hold: the splash stays (logo shown) until boot_ready_() says the
// device is ready (network time, or no hope of it); meanwhile a line under
// the logo tells the current step (boot_status_()). Both set by four.yaml;
// unset: the splash ends after its 5 s as before.
static std::function<bool()> boot_ready_;
static std::function<std::string()> boot_status_;
// Called in the dark, just before the splash is removed (first page choice)
static std::function<void()> on_end_;
static lv_obj_t *status_ = nullptr;
// Called once the first frame of the animation is on the panel (four.yaml:
// the backlight goes on then, never on an older picture)
static std::function<void()> on_first_frame_;
static void first_frame_cb_(lv_event_t *e) {
  lv_display_remove_event_cb_with_user_data(lv_display_get_default(), first_frame_cb_, nullptr);
  if (on_first_frame_) {
    auto f = on_first_frame_;
    on_first_frame_ = nullptr;
    f();
  }
}
// Idle splash ("time not set"): the finished splash shown again, still, with
// a message; a touch fades it out (on_end_ then picks the page)
static bool idle_ = false;
static std::string idle_text_;
static const lv_image_dsc_t *stencil_ = nullptr;
static const lv_font_t *font_ = nullptr;
static lv_timer_t *hold_timer_ = nullptr;
static bool running_ = false;

static void no_input_(lv_obj_t *o) {
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *rect_(lv_obj_t *parent, uint32_t color) {
  lv_obj_t *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  no_input_(o);
  return o;
}

// Horizontal gradient of one color, opacity from a to b
static void hgrad_(lv_obj_t *o, uint32_t color, lv_opa_t a, lv_opa_t b, uint8_t stop_a = 0, uint8_t stop_b = 255) {
  lv_obj_set_style_bg_grad_color(o, lv_color_hex(color), LV_PART_MAIN);
  lv_obj_set_style_bg_grad_dir(o, LV_GRAD_DIR_HOR, LV_PART_MAIN);
  lv_obj_set_style_bg_main_opa(o, a, LV_PART_MAIN);
  lv_obj_set_style_bg_grad_opa(o, b, LV_PART_MAIN);
  lv_obj_set_style_bg_main_stop(o, stop_a, LV_PART_MAIN);
  lv_obj_set_style_bg_grad_stop(o, stop_b, LV_PART_MAIN);
}

// Builds the (still) first frame: black screen, logo hidden by the cover.
// Called right after LVGL's setup (on_boot priority 370), then drawn at
// once (show_first_frame) before the backlight is switched on.
static inline void build(const lv_image_dsc_t *stencil, const lv_font_t *font, uint8_t lang) {
  if (!ENABLED || root_ != nullptr) return;
  // (the saved language is only applied by set_language later: the tagline
  // takes it from the table, i18n_lang is left alone, otherwise set_language
  // would think the pages already translated)
  if (lang >= LANG_COUNT) lang = 0;
  stencil_ = stencil;
  font_ = font;
  logo_w_ = stencil->header.w;
  int logo_h = stencil->header.h;
  root_ = rect_(lv_layer_top(), 0x000000);
  lv_obj_add_flag(root_, LV_OBJ_FLAG_CLICKABLE);   // swallows touches meanwhile
  lv_obj_remove_flag(root_, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_set_size(root_, LV_PCT(100), LV_PCT(100));

  // Logo: steel plate + shine + stencil + wipe cover, clipped to the plate
  box_ = rect_(root_, STEEL);
  lv_obj_set_size(box_, logo_w_, logo_h);
  lv_obj_align(box_, LV_ALIGN_CENTER, 0, -22);
  shine_l_ = rect_(box_, 0xFFFFFF);
  shine_r_ = rect_(box_, 0xFFFFFF);
  lv_obj_set_size(shine_l_, BAND, logo_h);
  lv_obj_set_size(shine_r_, BAND, logo_h);
  hgrad_(shine_l_, 0xFFFFFF, LV_OPA_TRANSP, 230);
  hgrad_(shine_r_, 0xFFFFFF, 230, LV_OPA_TRANSP);
  lv_obj_set_pos(shine_l_, -2 * BAND, 0);
  lv_obj_set_pos(shine_r_, -BAND, 0);
  lv_obj_t *img = lv_image_create(box_);
  lv_image_set_src(img, stencil);
  lv_obj_set_pos(img, 0, 0);
  no_input_(img);
  // Cover: soft edge (transparent -> black over EDGE px) then solid black
  cover_ = rect_(box_, 0x000000);
  lv_obj_set_size(cover_, logo_w_ + EDGE, logo_h);
  hgrad_(cover_, 0x000000, LV_OPA_TRANSP, LV_OPA_COVER, 0, (uint8_t) (255 * EDGE / (logo_w_ + EDGE)));
  lv_obj_set_pos(cover_, -EDGE, 0);

  // Thin light line under the logo, opening from the center
  line_w_ = logo_w_ + 20;
  line_ = rect_(root_, 0xFFFFFF);
  lv_obj_set_size(line_, 0, 1);
  lv_obj_align(line_, LV_ALIGN_CENTER, 0, -22 + logo_h / 2 + 18);   // stays centered while it widens

  // "SINCE 1683", wide letter spacing, then the version in the corner
  tag_ = lv_label_create(root_);
  lv_label_set_text(tag_, I18N_TABLES[lang][S_SPLASH_TAGLINE]);
  lv_obj_set_style_text_font(tag_, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(tag_, lv_color_hex(0x8A8F98), LV_PART_MAIN);
  lv_obj_set_style_text_letter_space(tag_, 7, LV_PART_MAIN);
  lv_obj_set_style_text_opa(tag_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_align(tag_, LV_ALIGN_CENTER, 0, -22 + logo_h / 2 + 40);
  no_input_(tag_);
  ver_ = lv_label_create(root_);
  lv_label_set_text(ver_, "v" ESPHOME_PROJECT_VERSION);
  lv_obj_set_style_text_font(ver_, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(ver_, lv_color_hex(0x5A606C), LV_PART_MAIN);
  lv_obj_set_style_text_opa(ver_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_align(ver_, LV_ALIGN_BOTTOM_RIGHT, -10, -8);
  no_input_(ver_);
  // Oven model in the opposite corner (a reference, not translated)
  model_ = lv_label_create(root_);
  lv_label_set_text(model_, "EB 838-120");
  lv_obj_set_style_text_font(model_, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(model_, lv_color_hex(0x5A606C), LV_PART_MAIN);
  lv_obj_set_style_text_letter_space(model_, 2, LV_PART_MAIN);
  lv_obj_set_style_text_opa(model_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_align(model_, LV_ALIGN_BOTTOM_LEFT, 10, -8);
  no_input_(model_);

  // Current boot step (only when the splash has to wait)
  status_ = lv_label_create(root_);
  lv_label_set_text(status_, "");
  lv_obj_set_style_text_font(status_, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(status_, lv_color_hex(0x8A8F98), LV_PART_MAIN);
  lv_obj_set_style_text_align(status_, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
  lv_label_set_long_mode(status_, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_width(status_, 400);
  lv_obj_set_style_text_opa(status_, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_align(status_, LV_ALIGN_BOTTOM_MID, 0, -40);
  no_input_(status_);

  // Final fade to black (in front of everything)
  fade_ = rect_(root_, 0x000000);
  lv_obj_set_size(fade_, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_opa(fade_, LV_OPA_TRANSP, LV_PART_MAIN);
}

// ---- Animation callbacks ----------------------------------------------------
static void x_cb_(void *o, int32_t v) { lv_obj_set_x((lv_obj_t *) o, v); }
// Labels fade in with their TEXT opacity: the object opacity drew each of
// them through an intermediate layer at every frame
static void opa_cb_(void *o, int32_t v) { lv_obj_set_style_text_opa((lv_obj_t *) o, (lv_opa_t) v, LV_PART_MAIN); }
static void bg_opa_cb_(void *o, int32_t v) { lv_obj_set_style_bg_opa((lv_obj_t *) o, (lv_opa_t) v, LV_PART_MAIN); }
static void line_cb_(void *o, int32_t v) {
  lv_obj_set_width((lv_obj_t *) o, v);
  // Brightens while it opens
  lv_obj_set_style_bg_color((lv_obj_t *) o, lv_color_mix(lv_color_hex(0x9EA3AC), lv_color_hex(0x30343B),
                                                         (uint8_t) (255 * v / std::max(1, line_w_))), LV_PART_MAIN);
}
static void shine_cb_(void *, int32_t v) {
  lv_obj_set_x(shine_l_, v);
  lv_obj_set_x(shine_r_, v + BAND);
}

static void anim_(void *var, lv_anim_exec_xcb_t cb, int32_t a, int32_t b, uint32_t delay, uint32_t dur,
                  lv_anim_path_cb_t path, lv_anim_completed_cb_t done = nullptr) {
  lv_anim_t an;
  lv_anim_init(&an);
  lv_anim_set_var(&an, var);
  lv_anim_set_exec_cb(&an, cb);
  lv_anim_set_values(&an, a, b);
  lv_anim_set_delay(&an, delay);
  lv_anim_set_duration(&an, dur);
  lv_anim_set_path_cb(&an, path);
  if (done != nullptr) lv_anim_set_completed_cb(&an, done);
  lv_anim_start(&an);
}

// End: the root is deleted, the page underneath is now visible
static void end_cb_(lv_anim_t *) {
  if (on_end_) on_end_();
  lv_obj_delete_async(root_);
  root_ = box_ = cover_ = shine_l_ = shine_r_ = line_ = tag_ = ver_ = model_ = fade_ = status_ = nullptr;
  running_ = false;
  idle_ = false;
}

// Black reached: hides the logo (not deleted here: we are inside the
// callback of fade_'s own animation), then lets the page appear through
// the root's fading background
static void black_cb_(lv_anim_t *) {
  for (lv_obj_t *o : {box_, line_, tag_, ver_, model_, fade_, status_}) lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
  anim_(root_, bg_opa_cb_, LV_OPA_COVER, LV_OPA_TRANSP, 0, 450, lv_anim_path_ease_in, end_cb_);
}

// End with the backlight (bl_fade.h): a pixel fade of the whole screen took
// ~110 ms per frame (measured), the backlight costs nothing. Dark: the
// splash is removed at once, then the backlight comes back up.
static float bl_level_ = 1.0f;
static void one_shot_(lv_timer_cb_t cb, uint32_t ms) {
  lv_timer_t *t = lv_timer_create(cb, ms, nullptr);
  lv_timer_set_repeat_count(t, 1);
}
// End fade: SPLASH_FADE_MS in all (half down, half up; fade_splash_out_ms
// at the top of four.yaml)
#ifndef SPLASH_FADE_MS
#define SPLASH_FADE_MS 1000
#endif
static void bl_down_(lv_timer_t *) {
  bl_level_ = bl_fade::take_level();
  bl_fade::set_(bl_fade::DARK, SPLASH_FADE_MS / 2);
  one_shot_([](lv_timer_t *) {
    end_cb_(nullptr);
    bl_fade::set_(bl_level_, SPLASH_FADE_MS / 2);
  }, SPLASH_FADE_MS / 2 + 20);
}

// End of the animation (4 s): fade out now if ready, else hold the logo
// and show the boot step, checked every 200 ms
static void end_now_() {
  if (bl_fade::ready()) bl_down_(nullptr);   // end with the backlight
  else anim_(fade_, bg_opa_cb_, LV_OPA_TRANSP, LV_OPA_COVER, 0, 550, lv_anim_path_ease_in, black_cb_);
}
static void hold_tick_(lv_timer_t *) {
  if (root_ == nullptr) return;
  if (!boot_ready_ || boot_ready_()) {
    if (hold_timer_ != nullptr) {
      lv_timer_delete(hold_timer_);
      hold_timer_ = nullptr;
    }
    end_now_();
    return;
  }
  if (hold_timer_ == nullptr) {   // first wait: the step line fades in
    hold_timer_ = lv_timer_create(hold_tick_, 200, nullptr);
    anim_(status_, opa_cb_, LV_OPA_TRANSP, LV_OPA_COVER, 0, 400, lv_anim_path_ease_out);
  }
  std::string s = boot_status_ ? boot_status_() : std::string();
  if (s != lv_label_get_text(status_)) lv_label_set_text(status_, s.c_str());
}

// Starts the animation (once the speaker runs, so picture and sound match)
static inline void run() {
  if (root_ == nullptr || running_) return;
  running_ = true;
  anim_(cover_, x_cb_, -EDGE, logo_w_, 250, 1200, lv_anim_path_ease_in_out);
  anim_(line_, line_cb_, 0, line_w_, 600, 1300, lv_anim_path_ease_out);
  anim_(shine_l_, shine_cb_, -2 * BAND, logo_w_, 1600, 1050, lv_anim_path_ease_in_out);
  anim_(tag_, opa_cb_, LV_OPA_TRANSP, LV_OPA_COVER, 2100, 800, lv_anim_path_ease_out);
  anim_(ver_, opa_cb_, LV_OPA_TRANSP, LV_OPA_COVER, 2300, 600, lv_anim_path_ease_out);
  anim_(model_, opa_cb_, LV_OPA_TRANSP, LV_OPA_COVER, 2300, 600, lv_anim_path_ease_out);
  one_shot_(hold_tick_, 4000);   // end (or hold until boot is ready)
  // End of the next screen refresh: the animation's first frame is out
  if (on_first_frame_) lv_display_add_event_cb(lv_display_get_default(), first_frame_cb_, LV_EVENT_REFR_READY, nullptr);
}

static inline bool active() { return root_ != nullptr; }
static inline bool idle() { return idle_; }

// ---- Idle splash ---------------------------------------------------------------
// Fades out (backlight) then the page chosen by on_end_
static inline void finish_idle() {
  if (!idle_ || root_ == nullptr) return;
  idle_ = false;
  end_now_();
}
static void idle_click_(lv_event_t *) { finish_idle(); }
// The splash in its final state, at once (no animation)
static void idle_build_() {
  build(stencil_, font_, i18n_lang);
  if (root_ == nullptr) return;
  running_ = true;   // no run() on it
  idle_ = true;
  lv_obj_set_x(cover_, logo_w_);   // logo fully revealed
  line_cb_(line_, line_w_);
  shine_cb_(nullptr, logo_w_);     // shine out of the plate
  for (lv_obj_t *o : {tag_, ver_, model_, status_}) lv_obj_set_style_text_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  lv_label_set_text(status_, idle_text_.c_str());
  lv_obj_add_event_cb(root_, idle_click_, LV_EVENT_CLICKED, nullptr);
}
// Shows the idle splash with a message, with a backlight fade
static inline void show_idle(const char *text) {
  if (!ENABLED || stencil_ == nullptr) return;
  idle_text_ = text;
  if (root_ != nullptr) {
    if (idle_) lv_label_set_text(status_, text);
    return;
  }
  if (!bl_fade::ready()) {
    idle_build_();
    return;
  }
  bl_level_ = bl_fade::take_level();
  bl_fade::set_(bl_fade::DARK, 300);
  one_shot_([](lv_timer_t *) {
    idle_build_();
    bl_fade::set_(bl_level_, 350);
  }, 320);
}

// Pushes the current frame (the splash's black screen) to the panel now,
// before the backlight goes on: its RAM held random pixels since power-up
static inline void show_first_frame() {
  lv_obj_invalidate(lv_screen_active());
  lv_refr_now(nullptr);
}

// ---- Sound ----------------------------------------------------------------
// Synthesized live, 16 kHz mono 16-bit, same interface as beep.h
// (reset / feed / done). Small speaker: nothing useful under ~200 Hz, so the
// "weight" comes from the 220 Hz chord and its harmonics, not from a bass.
// Sine partials use rotating phasors (4 multiplications per sample, no sinf).
class Sound {
 public:
  static constexpr int SR = 16000;
  static constexpr float LEN = 4.8f;
  static constexpr int N_SAMPLES = (int) (LEN * SR);
  static constexpr float T_HIT = 1.00f;            // chord strike (logo revealed)
  static constexpr float T_SH0 = 1.60f, T_SH1 = 2.70f;   // shimmer (shine)
  static constexpr float T_REL = 4.10f;            // final fade-out start
  static constexpr float LEVEL = 0.85f;

  void reset() {
    pos_ = 0;
    off_ = len_ = 0;
    lp1_ = lp2_ = 0.0f;
    rnd_ = 0x1234567u;
    sweep_ph_ = 0.0f;
    sweep_ = {1.0f, 0.0f, 1.0f, 0.0f};
    // Chord strike: A major add9 around A3, with a slightly detuned double of
    // the root for warmth, and a short metallic "ping" on top
    static const float P[][3] = {
        // freq (Hz), amplitude, decay time constant (s)
        {220.00f, 0.26f, 2.20f}, {220.90f, 0.14f, 2.20f}, {277.18f, 0.18f, 2.60f}, {329.63f, 0.17f, 2.60f},
        {440.00f, 0.20f, 2.00f}, {493.88f, 0.08f, 1.60f}, {554.37f, 0.10f, 1.60f}, {659.26f, 0.10f, 1.70f},
        {880.00f, 0.08f, 1.10f}, {1318.5f, 0.05f, 0.60f}, {2637.0f, 0.07f, 0.12f},
    };
    static const float S[][2] = {{1760.0f, 0.045f}, {2217.5f, 0.040f}, {2793.8f, 0.035f}, {3520.0f, 0.025f}};
    n_hit_ = sizeof(P) / sizeof(P[0]);
    for (int i = 0; i < n_hit_; i++) {
      osc_init_(hit_[i], P[i][0]);
      hit_amp_[i] = P[i][1];
      hit_dec_[i] = expf(-1.0f / (P[i][2] * SR));
    }
    n_sh_ = sizeof(S) / sizeof(S[0]);
    for (int i = 0; i < n_sh_; i++) {
      osc_init_(sh_[i], S[i][0]);
      sh_amp_[i] = S[i][1];
    }
  }

  bool finished() const { return pos_ >= N_SAMPLES; }
  bool done() const { return finished() && off_ >= len_; }

  // Sends the speaker what it accepts, but at most 2 slices of 512 samples
  // (64 ms of sound, a few ms of computing) per call: called every 20 ms,
  // that is still 3x real time, and the loop (hence the animation) is never
  // held up long. Filling the 500 ms speaker buffer at once (8000 samples)
  // blocked the loop for tens of ms: hitches in the boot animation.
  template<typename SP> void feed(SP *sp) {
    int slices = 0;
    for (;;) {
      if (off_ >= len_) {
        if (finished() || slices >= 2) return;
        len_ = fill(buffer_, BUFFER) * 2;
        off_ = 0;
        slices++;
      }
      size_t n = sp->play(reinterpret_cast<const uint8_t *>(buffer_) + off_, len_ - off_);
      off_ += n;
      if (n == 0) return;   // speaker buffer full: resume later
    }
  }

  // Slowly varying parameters (envelopes, filter coefficients, sweep
  // frequency), computed every 32 samples (2 ms) instead of every sample:
  // the expf / powf / sinf calls were most of the synthesis time
  struct Ctl { float w_env, a1, sweep_amp, sh_env, rel, click; };
  Ctl ctl_{};
  void control_(float t) {
    Ctl &c = ctl_;
    c.w_env = c.a1 = c.sweep_amp = c.sh_env = 0.0f;
    if (t < T_HIT + 0.4f) {
      float r = t < T_HIT ? t / T_HIT : 1.0f;
      c.w_env = t < T_HIT ? r * r : expf(-(t - T_HIT) * 14.0f);
      float fc = 200.0f + 3500.0f * r * r;
      c.a1 = 1.0f - expf(-2.0f * (float) M_PI * fc / SR);
      if (t < T_HIT) {
        float f = 220.0f * powf(2.0f, r);
        osc_init_keep_(sweep_, f);   // new frequency, same phase
        c.sweep_amp = 0.10f * r * r;
      }
    }
    if (t >= T_SH0 && t < T_SH1) {
      float x = sinf((float) M_PI * (t - T_SH0) / (T_SH1 - T_SH0));
      c.sh_env = x * x * (1.0f + 0.3f * sinf(2.0f * (float) M_PI * 7.0f * t));
    }
    c.rel = t > T_REL ? 0.5f + 0.5f * cosf((float) M_PI * (t - T_REL) / (LEN - T_REL)) : 1.0f;
    float dt = t - T_HIT;
    c.click = (dt >= 0.0f && dt < 0.03f) ? 0.30f * expf(-dt / 0.006f) : 0.0f;
  }

  int fill(int16_t *buf, int max) {
    int n = 0;
    static const float A2 = 1.0f - expf(-2.0f * (float) M_PI * 180.0f / SR);
    while (n < max && pos_ < N_SAMPLES) {
      float t = (float) pos_ / SR, v = 0.0f;
      if ((pos_ & 31) == 0) control_(t);
      const Ctl &c = ctl_;

      // 1. Whoosh: noise through a low-pass opening up (200 Hz -> 3.7 kHz)
      //    over the first second (logo being revealed),
      //    minus a slow low-pass (removes the rumble), crescendo then quick decay
      if (c.w_env > 0.0f) {
        float w = noise_();
        lp1_ += c.a1 * (w - lp1_);
        lp2_ += A2 * (lp1_ - lp2_);
        v += 0.55f * c.w_env * (lp1_ - lp2_);
        // Rising tone under the whoosh (220 -> 440 Hz), with its octave
        // (rotating phasor: sin(2x) = 2 sin x cos x)
        if (c.sweep_amp > 0.0f) {
          float sn = osc_step_(sweep_);
          v += c.sweep_amp * (sn + sn * sweep_.c);
        }
      }

      // 2. Chord strike: 4 ms attack, each partial decays at its own rate,
      //    plus a 15 ms noise click for the "impact"
      if (t >= T_HIT) {
        float dt = t - T_HIT;
        float att = dt < 0.004f ? dt / 0.004f : 1.0f;
        float s = 0.0f;
        for (int i = 0; i < n_hit_; i++) {
          s += hit_amp_[i] * osc_step_(hit_[i]);
          hit_amp_[i] *= hit_dec_[i];
        }
        v += att * s;
        if (c.click > 0.0f) v += c.click * noise_();
      }

      // 3. Shimmer while the shine runs over the letters: high partials,
      //    bell-shaped envelope, 7 Hz tremolo
      if (c.sh_env > 0.0f) {
        float s = 0.0f;
        for (int i = 0; i < n_sh_; i++) s += sh_amp_[i] * osc_step_(sh_[i]);
        v += c.sh_env * s;
      }

      // Final fade-out (raised cosine) and soft saturation (tanh approximation)
      v *= c.rel;
      v = std::fmax(-3.0f, std::fmin(3.0f, v));
      v = v * (27.0f + v * v) / (27.0f + 9.0f * v * v);
      buf[n++] = (int16_t) (v * LEVEL * 32767.0f);
      pos_++;
      if ((pos_ & 1023) == 0) renorm_();
    }
    return n;
  }

 private:
  struct Osc { float c, s, cw, sw; };
  Osc sweep_{1.0f, 0.0f, 1.0f, 0.0f};   // rising tone (frequency changed every 2 ms)
  static void osc_init_keep_(Osc &o, float f) {
    o.cw = cosf(2.0f * (float) M_PI * f / SR);
    o.sw = sinf(2.0f * (float) M_PI * f / SR);
  }
  static void osc_init_(Osc &o, float f) {
    o.c = 1.0f;
    o.s = 0.0f;
    o.cw = cosf(2.0f * (float) M_PI * f / SR);
    o.sw = sinf(2.0f * (float) M_PI * f / SR);
  }
  // Rotates the phasor by one sample, returns the sine
  static float osc_step_(Osc &o) {
    float c = o.c * o.cw - o.s * o.sw;
    o.s = o.s * o.cw + o.c * o.sw;
    o.c = c;
    return o.s;
  }
  // Keeps the phasors on the unit circle (float rounding drifts slowly)
  void renorm_() {
    auto fix = [](Osc &o) {
      float k = 1.5f - 0.5f * (o.c * o.c + o.s * o.s);
      o.c *= k;
      o.s *= k;
    };
    for (int i = 0; i < n_hit_; i++) fix(hit_[i]);
    for (int i = 0; i < n_sh_; i++) fix(sh_[i]);
    fix(sweep_);
  }
  float noise_() {   // xorshift32, -1..1
    rnd_ ^= rnd_ << 13;
    rnd_ ^= rnd_ >> 17;
    rnd_ ^= rnd_ << 5;
    return (float) (int32_t) rnd_ / 2147483648.0f;
  }

  static constexpr int BUFFER = 512;
  int16_t buffer_[BUFFER];
  int pos_ = 0;
  size_t off_ = 0, len_ = 0;
  float lp1_ = 0, lp2_ = 0, sweep_ph_ = 0;
  uint32_t rnd_ = 1;
  Osc hit_[12], sh_[4];
  float hit_amp_[12], hit_dec_[12], sh_amp_[4];
  int n_hit_ = 0, n_sh_ = 0;
};

}  // namespace splash

// In PSRAM: the speaker copies the samples (play()), no DMA on this buffer
EXT_RAM_BSS_ATTR static splash::Sound SPLASH_SOUND;

// ---- Sound synthesis on core 0 ---------------------------------------------
// The ESPHome loop task (core 1) also runs LVGL: computing the sound there
// slowed the animation down. A small task pinned to core 0 (where only
// Wi-Fi / Bluetooth run, ~5 %) synthesizes and feeds the speaker instead;
// the loop only starts it and waits for its end. Stack in PSRAM (no flash
// access in this task).
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include "esphome/components/speaker/speaker.h"

namespace splash {
static volatile bool sound_busy_ = false;
static esphome::speaker::Speaker *sound_spk_ = nullptr;

static void sound_task_(void *) {
  while (!SPLASH_SOUND.done() && sound_spk_->is_running()) {
    SPLASH_SOUND.feed(sound_spk_);
    vTaskDelay(pdMS_TO_TICKS(15));
  }
  sound_busy_ = false;
  vTaskDeleteWithCaps(nullptr);
}

// Starts the synthesis task (speaker already running); false if impossible
static inline bool sound_start(esphome::speaker::Speaker *spk) {
  if (sound_busy_) return true;
  sound_spk_ = spk;
  sound_busy_ = true;
  if (xTaskCreatePinnedToCoreWithCaps(sound_task_, "splash_snd", 4096, nullptr, 2, nullptr, 0,
                                      MALLOC_CAP_SPIRAM) != pdPASS) {
    sound_busy_ = false;
    return false;
  }
  return true;
}
static inline bool sound_busy() { return sound_busy_; }
}  // namespace splash
