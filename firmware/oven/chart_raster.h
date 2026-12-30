// Draws the curves of the Info charts straight into their RGB565 canvas
// (opaque: copied to the screen by the SIMD routine while the page scrolls).
// LVGL makes one draw task per line segment (~0.4 ms each): while cooking, the
// square wave of the relays has hundreds of them, and the Info page blocked the
// loop (touch included) for 0.1-0.5 s every 2 s (measured on 1.2.118).
// Plain C++ without LVGL: also built on a PC to be checked.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

struct ChartRaster {
  uint8_t *buf;      // RGB565, opaque
  int w, h, stride;  // stride in bytes

  // One pixel of color rgb, opacity a (0..255), over what is already there
  void blend(int x, int y, uint32_t rgb, int a) {
    if (a <= 0 || x < 0 || y < 0 || x >= w || y >= h) return;
    uint16_t *p = (uint16_t *) (buf + y * stride) + x;
    int r = (rgb >> 19) & 0x1F, g = (rgb >> 10) & 0x3F, b = (rgb >> 3) & 0x1F;
    if (a < 255) {
      const int k = 255 - a;
      r = (r * a + (*p >> 11) * k + 127) / 255;
      g = (g * a + ((*p >> 5) & 0x3F) * k + 127) / 255;
      b = (b * a + (*p & 0x1F) * k + 127) / 255;
    }
    *p = (uint16_t) (r << 11 | g << 5 | b);
  }

  // Filled rectangle, bounds included
  void rect(int x1, int y1, int x2, int y2, uint32_t rgb, int a) {
    x1 = std::max(x1, 0); y1 = std::max(y1, 0);
    x2 = std::min(x2, w - 1); y2 = std::min(y2, h - 1);
    for (int y = y1; y <= y2; y++)
      for (int x = x1; x <= x2; x++) blend(x, y, rgb, a);
  }

  // Anti-aliased segment with round ends (x1 <= x2): the opacity of a pixel
  // comes from its distance to the segment
  void segment(float x1, float y1, float x2, float y2, float width, uint32_t rgb) {
    const float dx = x2 - x1, dy = y2 - y1, len2 = dx * dx + dy * dy, r = width / 2 + 0.5f;
    // Rows to look at in each column: around the line, never the whole box
    const float slope = dx > 0.01f ? dy / dx : 0.0f;
    const float reach = dx > 0.01f ? r * std::sqrt(1.0f + slope * slope) : (float) h;
    const float top = std::min(y1, y2) - r, bottom = std::max(y1, y2) + r;
    const int c1 = std::max(0, (int) std::floor(x1 - r)), c2 = std::min(w - 1, (int) std::ceil(x2 + r));
    for (int x = c1; x <= c2; x++) {
      const float yc = y1 + slope * ((float) x - x1);
      const int r1 = std::max(0, (int) std::floor(std::max(top, yc - reach)));
      const int r2 = std::min(h - 1, (int) std::ceil(std::min(bottom, yc + reach)));
      for (int y = r1; y <= r2; y++) {
        float t = len2 > 0.0f ? (((float) x - x1) * dx + ((float) y - y1) * dy) / len2 : 0.0f;
        t = std::max(0.0f, std::min(1.0f, t));
        const float ex = (float) x - (x1 + t * dx), ey = (float) y - (y1 + t * dy);
        blend(x, y, rgb, (int) (std::min(1.0f, r - std::sqrt(ex * ex + ey * ey)) * 255.0f));
      }
    }
  }
};
