// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <stdint.h>

#include "jpeg.h"
#include "dct8x8.h"

/**
 * @file dct.c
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



/* ref */
void dct8x8_forward_16bit_ref(int16_t* y, int8_t* x);

/* xcore */
#if defined(__XS3A__)
    static inline void dct8x8_forward_16bit_xs3(int16_t* y, int8_t* x);
#elif defined(__VX4B__)
    static inline void dct8x8_forward_16bit_vx4(int16_t* y, int8_t* x);
#endif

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

void dct8x8_forward_16bit_ref_single_loop(int16_t* y, int8_t* x)
{
    const int32_t* coeff = &dct8_matrix_precomputed[0][0];
    int64_t acc = 0;
    int in = 0;
    int out = 0;
    for (int i = 0; i < 4096; i++) {
        acc += (int64_t)coeff[i] * x[in];
        if (in++ == 63) {
            y[out++] = (int16_t)((acc + (1 << 29)) >> 30);
            acc = 0;
            in = 0;
        }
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
