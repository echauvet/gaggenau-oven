// Touch feedback click, smartphone-keyboard style (four.yaml).
// Not a note: a very short "tick" (~15 ms) = high-pass filtered noise +
// a small damped resonance around 3.2 kHz, 0.3 ms attack, ~2 ms decay.
// Computed once at startup (16 kHz, mono, 16-bit, 30 ms including a silent
// tail that lets I2S drain cleanly).
#pragma once
#include "esp_attr.h"
#include <cmath>
#include <cstdint>
#include <cstddef>

class Click {
 public:
  static constexpr int SR = 16000;
  static constexpr int NB = SR * 30 / 1000;   // 30 ms

  const uint8_t *data() {
    if (!this->ready_) this->compute_();
    return reinterpret_cast<const uint8_t *>(this->samples_);
  }
  static constexpr size_t SIZE = NB * sizeof(int16_t);

 private:
  void compute_() {
    uint32_t rng = 0x12345678u;     // reproducible pseudo-random noise
    float prev_state = 0.0f, spk = 0.0f;
    // damped resonance (complex rotation), same as the chime
    const float w = 2.0f * (float) M_PI * 3200.0f / SR;
    const float d = expf(-1.0f / (0.0016f * SR));
    float re = 1.0f, im = 0.0f;
    const float wr = d * cosf(w), wi = d * sinf(w);
    for (int i = 0; i < NB; i++) {
      float t = (float) i / SR;
      rng = rng * 1664525u + 1013904223u;
      float noise = ((int32_t) (rng >> 8) - (1 << 23)) / (float) (1 << 23);
      spk = 0.6f * (spk + noise - prev_state);            // high-pass: dry breath
      prev_state = noise;
      float env = (t < 0.0003f) ? t / 0.0003f : expf(-(t - 0.0003f) / 0.0021f);
      float nr = re * wr - im * wi;
      im = re * wi + im * wr;
      re = nr;
      float v = env * (0.55f * spk) + 0.45f * im;
      this->samples_[i] = (int16_t) lroundf(std::fmax(-1.0f, std::fmin(1.0f, v)) * 26000.0f);
    }
    this->ready_ = true;
  }

  int16_t samples_[NB];
  bool ready_ = false;
};

// In PSRAM: the speaker copies the samples (play()), no DMA on this buffer
EXT_RAM_BSS_ATTR static Click CLICK;
