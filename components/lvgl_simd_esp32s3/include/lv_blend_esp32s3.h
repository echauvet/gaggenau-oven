/*
 * Liaison LVGL 9.6 <-> routines SIMD ESP32-S3 d'Espressif (esp_lvgl_port 2.9.2).
 *
 * Inclus par LVGL via LV_DRAW_SW_ASM_CUSTOM_INCLUDE (voir build_flags de four.yaml).
 * Espressif ne branche ces routines que pour LVGL 9.1.x ; en 9.6 les points
 * d'accroche ont gardé le même contrat (appelés seulement sans masque, opacité
 * pleine, mode normal), les champs utiles ont les mêmes noms et les pas de
 * ligne sont toujours en octets. Seul ce fichier de liaison est réécrit :
 * les macros passent les champs un par un, car les structures LVGL ne sont
 * pas encore complètes à l'endroit où ce fichier est inclus.
 *
 * Seules les opérations RGB565 sont accélérées (format de l'écran) :
 *   - remplissage d'une couleur unie (fonds, cartes, boutons, barres) ;
 *   - copie d'image RGB565 -> RGB565.
 * Les autres cas (masques, transparence, polices) restent en C.
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Descripteur attendu par l'assembleur (identique à esp_lvgl_port_lv_blend.h) */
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

/* Remplissage : color pointe sur un lv_color_t (bleu, vert, rouge) */
static inline int lv_simd_fill_rgb565(void *dst, int32_t w, int32_t h, int32_t stride, const void *color)
{
    lv_simd_asm_dsc_t d = {
        .opa = 0, .dst_buf = dst, .dst_w = (uint32_t) w, .dst_h = (uint32_t) h,
        .dst_stride = (uint32_t) stride, .src_buf = color, .src_stride = 0,
        .mask_buf = 0, .mask_stride = 0,
    };
    return lv_color_blend_to_rgb565_esp(&d);
}

/* Copie d'image RGB565 -> RGB565 */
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

#ifdef __cplusplus
}
#endif
