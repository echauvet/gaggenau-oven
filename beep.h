// End-of-preheat sound: a plain oven beep, "bip  biiiiip".
//   short beep 0.12 s, silence 0.12 s, long beep 0.70 s, at 2 kHz.
// Synthesized live (no stored samples), 16 kHz, mono, 16-bit, with 5 ms
// fade-in / fade-out on each beep so they don't click. Same interface as the
// former chime (chime.h, kept): reset(), feed(speaker), done().
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include "esp_attr.h"

class Beep {
 public:
  static constexpr int SR = 16000;
  static constexpr float FREQ = 2000.0f;    // beep pitch (Hz)
  static constexpr float LEVEL = 0.55f;     // full scale = 1 (volume applied by the speaker)
  // Beeps: start and length in seconds
  struct Tone { float t0, len; };
  static constexpr Tone TONES[2] = {{0.00f, 0.12f}, {0.24f, 0.70f}};
  // End of the last beep + a short tail of silence
  static constexpr int N_SAMPLES = (int) ((TONES[1].t0 + TONES[1].len + 0.05f) * SR);
  static constexpr int FADE = SR * 5 / 1000;                                // 5 ms

  // Prepares a new playback from the start
  void reset() {
    this->pos_ = 0;
    this->off_ = this->len_ = 0;
  }

  bool finished() const { return this->pos_ >= N_SAMPLES; }
  // Everything has been synthesized AND sent to the speaker
  bool done() const { return this->finished() && this->off_ >= this->len_; }

  // Sends the speaker as much sound as it accepts (non-blocking)
  template<typename SP> void feed(SP *sp) {
    for (;;) {
      if (this->off_ >= this->len_) {
        if (this->finished()) return;
        this->len_ = this->fill(this->buffer_, BUFFER) * 2;
        this->off_ = 0;
      }
      size_t n = sp->play(reinterpret_cast<const uint8_t *>(this->buffer_) + this->off_, this->len_ - this->off_);
      this->off_ += n;
      if (n == 0) return;   // speaker buffer full: resume later
    }
  }

  // Fills buf with at most max samples; returns the number written
  int fill(int16_t *buf, int max) {
    int n = 0;
    while (n < max && this->pos_ < N_SAMPLES) {
      float v = 0.0f;
      for (const auto &t : TONES) {
        int s0 = (int) (t.t0 * SR), len = (int) (t.len * SR);
        int i = this->pos_ - s0;
        if (i < 0 || i >= len) continue;
        float env = 1.0f;
        if (i < FADE) env = (float) i / FADE;
        else if (i > len - FADE) env = (float) (len - i) / FADE;
        float ph = 2.0f * (float) M_PI * FREQ * i / SR;
        // Sine with a little third harmonic: the slightly "buzzy" oven beep
        v = env * (0.85f * sinf(ph) + 0.15f * sinf(3.0f * ph));
      }
      buf[n++] = (int16_t) (v * LEVEL * 32767.0f);
      this->pos_++;
    }
    return n;
  }

 private:
  static constexpr int BUFFER = 512;   // samples synthesized at a time
  int16_t buffer_[BUFFER];
  int pos_ = 0;                // next sample to synthesize
  size_t off_ = 0, len_ = 0;   // in bytes, within buffer_
};

// In PSRAM: the speaker copies the samples (play()), no DMA on this buffer
EXT_RAM_BSS_ATTR static Beep BEEP;
