// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <stdint.h>

#include "jpeg.h"
#include "_utils.h"

/**
 * @file dct8x8.c
 * @brief Reference C implementation of 8x8 forward DCT using row-column decomposition.
 *
 * WARNING: Stage B uses int32 accumulator which has ~2x headroom for real images.
 * Worst-case theoretical inputs (all ±32767) could overflow. Testing with real
 * images showed max |acc| of ~1.01 billion vs int32 max of ~2.15 billion.
 *
 * Next steps to improve robustness:
 * 1. Use int64 for Stage B accumulator (safest, slight performance cost)
 * 2. Split accumulation: sum 4 products, shift, then sum remaining 4 (no int64 needed)
 * 3. Use 14-bit DCT matrix for Stage B to guarantee int32 fits
 * 4. Add runtime overflow detection in debug builds
 * 5. Accept ~2x margin as sufficient for real-world JPEG images
 */

/*
 dct8x8 ref implementation
*/
static
void dct8x8_vlmaccr(
    int16_t* out,
    int16_t a[16],
    int16_t b[16],
    int16_t shift)
{
    int32_t acc = 0;
    int32_t round = 1 << (shift - 1);
    for (unsigned i = 0; i < 16; i++) {
        acc += (int32_t)(a[i] * b[i]);
    }
    acc = (acc + round) >> shift;
    *out = (int16_t)acc;
}

static
void dct8x8_stage_ref(
    int16_t* out,
    const int16_t* in,
    const int16_t matrix[8][16],
    int16_t shift)
{
    for (int row = 0; row < 8; row++) {
        int16_t* c = (int16_t*)&matrix[0][0];
        int16_t* x = (int16_t*)&in[row * 8];
        int16_t* y = (int16_t*)&out[row];
        for (int k = 0; k < 8; k++) {
            dct8x8_vlmaccr(y, x, c, shift);
            c += 16;
            y += 8;
        }
    }
}

static
void convert_int8_to_int16(int16_t* dst, const int8_t* src)
{
    for (int i = 0; i < 64; i++) {
        dst[i] = (int16_t)src[i];
    }
}

void dct8x8_forward_16bit_ref(int16_t* y, int8_t* x)
{
    int16_t x16[64];
    int16_t buff[64];

    // Convert int8 input to int16
    convert_int8_to_int16(x16, x);

    // Stage A: DCT + transpose, shift 10
    dct8x8_stage_ref(buff, x16, dct8_matrix_16bit, 10);

    // Stage B: DCT + transpose, shift 20
    dct8x8_stage_ref(y, buff, dct8_matrix_16bit, 20);
}


/*
 dct8x8 XS3 implementation
*/
#if defined(__XS3A__)

extern int dct8x8_stageA_xs3_asm(
    int16_t* y, const int8_t* x, const int16_t matrix[8][16]
);
extern int dct8x8_stageB_xs3_asm(
    int16_t* y, const int16_t* x, const int16_t matrix[8][16]
);

void dct8x8_forward_16bit_xs3(int16_t* y, int8_t* x)
{
    // Assembly implementation (comment out ref above to use)
    int16_t buff[8][8];
    dct8x8_stageA_xs3_asm((int16_t*)buff, (const int8_t*)x, dct8_matrix_16bit);
    dct8x8_stageB_xs3_asm((int16_t*)y, (const int16_t*)buff, dct8_matrix_16bit);
}

#endif // defined(__XS3A__)


/*
 dct8x8 VX4 implementation
*/
#if defined(__VX4B__)

// External assembly implementation
extern void dct8x8_stage_vx4_asm(
    int16_t* out,
    const int16_t* in,
    const int16_t matrix[8][16],
    const int16_t vshifts[16]);

void dct8x8_forward_16bit_vx4(int16_t* y, int8_t* x)
{
    int16_t x16[64];
    int16_t buff[64];

    // Convert int8 input to int16
    convert_int8_to_int16(x16, x);

    // Stage A: DCT + transpose, shift 10
    dct8x8_stage_vx4_asm(buff, x16, dct8_matrix_16bit, dct8_matrix_16bit_shift1);

    // Stage B: DCT + transpose, shift 20
    dct8x8_stage_vx4_asm(y, buff, dct8_matrix_16bit, dct8_matrix_16bit_shift2);
}

#endif // defined(__VX4B__)

void dct8x8_forward_16bit(int16_t* y, int8_t* x)
{
    #if defined(__XS3A__)
        dct8x8_forward_16bit_xs3(y, x);
    #elif defined(__VX4B__)
        dct8x8_forward_16bit_vx4(y, x);
    #else // referance
        dct8x8_forward_16bit_ref(y, x);
    #endif
}