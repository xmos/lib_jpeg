// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <stdint.h>
#include "jpeg.h"

#if defined(__XS3A__)

extern int dct8x8_stageA(
    int16_t* y, const int8_t* x, const int16_t matrix[8][16]
);
extern int dct8x8_stageB_16bit(
    int16_t* y, const int16_t* x, const int16_t matrix[8][16]
);
extern void dct8x8_forward_16bit_ref(int16_t* y, int8_t* x);

void dct8x8_forward_16bit(int16_t* y, int8_t* x)
{
    // Assembly implementation (comment out ref above to use)
    int16_t buff[8][8];
    dct8x8_stageA((int16_t*)buff, (const int8_t*)x, dct8_matrix_16bit);
    dct8x8_stageB_16bit((int16_t*)y, (const int16_t*)buff, dct8_matrix_16bit);
}

#endif // defined(__XS3A__)
