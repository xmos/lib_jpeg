// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <stdint.h>

#include "jpeg.h"
#include "dct8x8.h"

#if !defined(__VX4B__) && !defined(__XS3A__)

void dct8x8_forward_16bit(int16_t* y, int8_t* x){
    dct8x8_forward_16bit_ref(y, x);
}

#endif
