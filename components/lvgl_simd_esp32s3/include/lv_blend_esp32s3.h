/*
 * Glue between LVGL 9.6 and Espressif's ESP32-S3 SIMD drawing routines
 * (esp_lvgl_port 2.9.2).
 *
 * Included by LVGL through LV_DRAW_SW_ASM_CUSTOM_INCLUDE (see the build flags
 * in four.yaml). Espressif only hooks these routines up for LVGL 9.1.x; in 9.6
 * the hooks kept the same contract (called only without a mask, at full
 * opacity, in normal blend mode), the fields used kept their names and the
 * strides are still in bytes. Only this glue file is rewritten: the macros
 * pass the fields one by one, because the LVGL structures are not complete
 * yet where this file is included.
 *
 * Only RGB565 operations (the display's format) are accelerated:
 *   - fill with a plain color (backgrounds, cards, buttons, bars);
 *   - RGB565 -> RGB565 image copy.
 *   - plain color through a mask, rows of 32+ pixels (anti-aliased edges;
 *     lv_simd_mask.c, lv_simd_mask_mix_esp32s3.S).
 * Every other case (transparency, images with alpha) stays in C.
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Descriptor expected by the assembly code (same as esp_lvgl_port_lv_blend.h) */
typedef struct {
    uint32_t opa;
    void *dst_buf;
    uint32_t dst_w;
    uint32_t dst_h;
    uint32_t dst_stride;
    const void *src_buf;
    uint32_t src_stride;
    const uint8_t *mask_buf;
    uint32_t mask_stride;
} lv_simd_asm_dsc_t;

extern int lv_color_blend_to_rgb565_esp(lv_simd_asm_dsc_t *asm_dsc);
extern int lv_rgb565_blend_normal_to_rgb565_esp(lv_simd_asm_dsc_t *asm_dsc);

/* Fill: color points to an lv_color_t (blue, green, red) */
static inline int lv_simd_fill_rgb565(void *dst, int32_t w, int32_t h, int32_t stride, const void *color)
{
    lv_simd_asm_dsc_t d = {
        .opa = 0, .dst_buf = dst, .dst_w = (uint32_t) w, .dst_h = (uint32_t) h,
        .dst_stride = (uint32_t) stride, .src_buf = color, .src_stride = 0,
        .mask_buf = 0, .mask_stride = 0,
    };
    return lv_color_blend_to_rgb565_esp(&d);
}

/* RGB565 -> RGB565 image copy */
static inline int lv_simd_copy_rgb565(void *dst, int32_t w, int32_t h, int32_t stride,
                                      const void *src, int32_t src_stride)
{
    lv_simd_asm_dsc_t d = {
        .opa = 0, .dst_buf = dst, .dst_w = (uint32_t) w, .dst_h = (uint32_t) h,
        .dst_stride = (uint32_t) stride, .src_buf = src, .src_stride = (uint32_t) src_stride,
        .mask_buf = 0, .mask_stride = 0,
    };
    return lv_rgb565_blend_normal_to_rgb565_esp(&d);
}

#define LV_DRAW_SW_COLOR_BLEND_TO_RGB565(dsc) \
    ((lv_result_t) lv_simd_fill_rgb565((dsc)->dest_buf, (dsc)->dest_w, (dsc)->dest_h, \
                                       (dsc)->dest_stride, &(dsc)->color))

#define LV_DRAW_SW_RGB565_BLEND_NORMAL_TO_RGB565(dsc) \
    ((lv_result_t) lv_simd_copy_rgb565((dsc)->dest_buf, (dsc)->dest_w, (dsc)->dest_h, \
                                       (dsc)->dest_stride, (dsc)->src_buf, (dsc)->src_stride))

/* Plain color through an A8 mask (anti-aliased edges, text), see
 * src/lv_simd_mask.c. Returns 0 (LV_RESULT_INVALID) when LVGL's own C code
 * should do it (areas narrower than 32 pixels). */
int lv_simd_mask_fill(void *dst, int32_t w, int32_t h, int32_t stride, const uint8_t *mask, int32_t mask_stride,
                      const void *color);

#define LV_DRAW_SW_COLOR_BLEND_TO_RGB565_WITH_MASK(dsc) \
    ((lv_result_t) lv_simd_mask_fill((dsc)->dest_buf, (dsc)->dest_w, (dsc)->dest_h, (dsc)->dest_stride, \
                                     (dsc)->mask_buf, (dsc)->mask_stride, &(dsc)->color))

#ifdef __cplusplus
}
#endif
