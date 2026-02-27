#pragma once

#include <stdint.h>

void streaming_rgb2ycbcr(int8_t* out, const int8_t* in, int cols);

void streaming_rgb2ycbcr_ref(int8_t* out, const int8_t* in, int cols);
