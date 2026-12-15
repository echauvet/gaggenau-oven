/*
 * Plain color through an A8 mask into RGB565 (anti-aliased edges, text):
 * LVGL's LV_DRAW_SW_COLOR_BLEND_TO_RGB565_WITH_MASK hook.
 *
 * Rows of 32+ pixels go through the ESP32-S3 vector unit, 8 pixels per step
 * (lv_simd_mask_mix_esp32s3.S); narrower areas (glyphs) are left to LVGL's C
 * code, where the scalar head / tail around the vector part costs more than
 * it saves. Measured on the device (1.2.53-1.2.56 bench, 6 variants): wide
 * edges 36 -> 15 ns/px, fully mixed areas 98 -> 53 ns/px, glyphs unchanged.
 *
 * Same pixels as LVGL, bit for bit: per channel
 * out = (fg * m5 + bg * (32 - m5)) >> 5 with m5 = (mask + 4) >> 3, which is
 * what LV_COLOR_MIX_16_TO_16_PREPARED computes; mask 0 keeps the pixel and
 * mask >= 253 (LV_OPA_MAX) stores the color.
 */
#include "lv_blend_esp32s3.h"

#define OPA_MAX 253      /* LV_OPA_MAX */
#define MIN_VECTOR_W 32  /* narrower areas: LVGL's C code */

extern void lv_simd_mask_mix8(uint16_t *dst, const uint8_t *mask, uint32_t groups, const uint16_t *k);

/* One pixel, as LVGL's RGB565_MASK_FILL_PX */
static inline void px(uint16_t *d, uint32_t m, uint16_t color, uint32_t fg_prep) {
    if (m == 0) return;
    if (m >= OPA_MAX) {
        *d = color;
        return;
    }
    uint32_t bg_prep = ((uint32_t) *d | ((uint32_t) *d << 16)) & 0x07E0F81Fu;
    uint32_t m5 = (m + 4) >> 3;
    uint32_t r = ((((fg_prep - bg_prep) * m5) >> 5) + bg_prep) & 0x07E0F81Fu;
    *d = (uint16_t) ((r >> 16) | r);
}

int lv_simd_mask_fill(void *dst_buf, int32_t w, int32_t h, int32_t stride, const uint8_t *mask,
                      int32_t mask_stride, const void *color) {
    if (w < MIN_VECTOR_W) return 0;
    const uint8_t *c = (const uint8_t *) color;   /* lv_color_t: blue, green, red */
    const uint16_t color16 = (uint16_t) (((c[2] & 0xF8) << 8) | ((c[1] & 0xFC) << 3) | (c[0] >> 3));
    const uint32_t fg_prep = ((uint32_t) color16 | ((uint32_t) color16 << 16)) & 0x07E0F81Fu;
    /* constants of the vector code: color channels, color, 4, 32, 63, 31 */
    const uint16_t k[8] __attribute__((aligned(16))) = {
        (uint16_t) (color16 >> 11), (uint16_t) ((color16 >> 5) & 63), (uint16_t) (color16 & 31), color16, 4, 32, 63, 31};
    uint16_t *dst = (uint16_t *) dst_buf;
    for (int32_t y = 0; y < h; y++) {
        /* scalar up to a 16-byte aligned pixel, groups of 8, scalar tail */
        int32_t x = 0, head = (int32_t) (((16 - ((uintptr_t) dst & 15)) & 15) >> 1);
        for (; x < head; x++) px(&dst[x], mask[x], color16, fg_prep);
        uint32_t groups = (uint32_t) (w - x) >> 3;
        lv_simd_mask_mix8(dst + x, mask + x, groups, k);
        x += (int32_t) groups * 8;
        for (; x < w; x++) px(&dst[x], mask[x], color16, fg_prep);
        dst = (uint16_t *) ((uint8_t *) dst + stride);
        mask += mask_stride;
    }
    return 1;
}
