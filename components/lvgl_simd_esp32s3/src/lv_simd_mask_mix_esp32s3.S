// RGB565 fill of one color through an A8 mask (text glyphs, anti-aliased
// edges), 8 pixels at a time with the ESP32-S3 PIE (ee.*) instructions.
//
// Bit-exact with LVGL 9.6 (LV_COLOR_MIX_16_TO_16_PREPARED): per channel
//     out = (fg * m5 + bg * (32 - m5)) >> 5,   m5 = (mask + 4) >> 3
// (checked on 300 000 random cases against LVGL's packed formula; mask 0
// keeps the pixel, mask >= 253 gives the color).
//
// void lv_simd_mask_mix8(uint16_t *dst, const uint8_t *mask, uint32_t groups,
//                        const uint16_t *k);
//   dst    16-byte aligned, `groups` x 8 pixels
//   mask   any alignment (read by aligned 16-byte blocks: up to 31 bytes
//          past the last group are read, never written)
//   k      u16 constants: fg red (5 bits), fg green (6), fg blue (5),
//          color (RGB565), 4, 32, 63, 31
// Groups of 8 all-0 masks are skipped, all-255 ones stored as the color.

// One group: q0 = mask bytes (16, the first 8 used) -> 8 mixed pixels at a2.
// a7..a14 point to the k constants (fr, fg, fb, color, 4, 32, 63, 31).
.macro MIX8_BODY
    ee.zero.q       q1
    ee.vzip.8       q0,  q1                 // q0 = 8 x u16 mask
    ee.vldbc.16     q2,  a11                // 4
    ee.vadds.s16    q0,  q0,  q2
    ssai            3
    ee.vsr.32       q0,  q0
    ee.vldbc.16     q6,  a13                // 63
    ee.andq         q0,  q0,  q6            // q0 = m5 (0..32)
    ee.vldbc.16     q1,  a12                // 32
    ee.vsubs.s16    q1,  q1,  q0            // q1 = 32 - m5
    ee.vld.128.ip   q2,  a2,  0             // q2 = destination pixels
    ee.vldbc.16     q3,  a14                // 31
    // blue
    ee.andq         q4,  q2,  q3
    ssai            0
    ee.vmul.u16     q4,  q4,  q1
    ee.vldbc.16     q5,  a9                 // fg blue
    ee.vmul.u16     q5,  q5,  q0
    ee.vadds.s16    q4,  q4,  q5
    ssai            5
    ee.vsr.32       q4,  q4
    ee.andq         q4,  q4,  q3            // q4 = blue
    // green
    ee.vsr.32       q5,  q2                 // SAR = 5
    ee.andq         q5,  q5,  q6
    ssai            0
    ee.vmul.u16     q5,  q5,  q1
    ee.vldbc.16     q7,  a8                 // fg green
    ee.vmul.u16     q7,  q7,  q0
    ee.vadds.s16    q5,  q5,  q7
    ssai            5
    ee.vsr.32       q5,  q5
    ee.andq         q5,  q5,  q6
    ee.vsl.32       q5,  q5                 // green << 5
    ee.orq          q4,  q4,  q5
    // red
    ssai            11
    ee.vsr.32       q5,  q2
    ee.andq         q5,  q5,  q3
    ssai            0
    ee.vmul.u16     q5,  q5,  q1
    ee.vldbc.16     q7,  a7                 // fg red
    ee.vmul.u16     q7,  q7,  q0
    ee.vadds.s16    q5,  q5,  q7
    ssai            5
    ee.vsr.32       q5,  q5
    ee.andq         q5,  q5,  q3
    ssai            11
    ee.vsl.32       q5,  q5                 // red << 11
    ee.orq          q4,  q4,  q5
    ee.vst.128.ip   q4,  a2,  16
.endm

// Mask bytes of the group at a3 (unaligned) into q0; a3 += 8
.macro LOAD_MASK8
    mov             a6,  a3
    ee.ld.128.usar.ip q0, a6, 16
    ee.vld.128.ip   q1,  a6,  0
    ee.src.q        q0,  q0,  q1
    addi            a3,  a3,  8
.endm

.macro PROLOGUE
    entry           a1,  32
    addi            a7,  a5,  0             // fr
    addi            a8,  a5,  2             // fg
    addi            a9,  a5,  4             // fb
    addi            a10, a5,  6             // color
    addi            a11, a5,  8             // 4
    addi            a12, a5,  10            // 32
    addi            a13, a5,  12            // 63
    addi            a14, a5,  14            // 31
.endm

// ---- 8 pixels per step, 0 / 255 groups skipped -------------------------
    .section .text
    .align  4
    .global lv_simd_mask_mix8
    .type   lv_simd_mask_mix8, @function
lv_simd_mask_mix8:
    PROLOGUE
1:
    beqz            a4,  9f
    LOAD_MASK8
    ee.movi.32.a    q0,  a6,  0
    ee.movi.32.a    q0,  a15, 1
    or              a5,  a6,  a15
    beqz            a5,  2f                 // 8 transparent pixels
    and             a5,  a6,  a15
    addi            a5,  a5,  1
    beqz            a5,  3f                 // 8 opaque pixels (0xFFFFFFFF + 1 = 0)
    MIX8_BODY
    addi            a4,  a4,  -1
    j               1b
2:  addi            a2,  a2,  16
    addi            a4,  a4,  -1
    j               1b
3:  ee.vldbc.16     q4,  a10
    ee.vst.128.ip   q4,  a2,  16
    addi            a4,  a4,  -1
    j               1b
9:  retw
    .size   lv_simd_mask_mix8, . - lv_simd_mask_mix8
