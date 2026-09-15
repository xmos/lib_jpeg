// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <stdint.h>

#if !defined(__VX4B__) && !defined(__XS3A__)

#include "jpeg.h"
#include "streaming_rgb2ycbcr.h"


void streaming_rgb2ycbcr(int8_t* out, const int8_t* in, int cols){
    streaming_rgb2ycbcr_ref(out, in, cols);
}

#endif
