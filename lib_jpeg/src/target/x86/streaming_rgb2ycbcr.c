#include <stdint.h>

#include "jpeg.h"

#if !defined(__VX4B__) && !defined(__XS3A__)

void streaming_rgb2ycbcr(int8_t* out, const int8_t* in, int cols){
    streaming_rgb2ycbcr_ref(out, in, cols);
}

#endif
