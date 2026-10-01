// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#pragma once

#include <stdint.h>

void streaming_rgb2ycbcr(int8_t* out, const int8_t* in, int cols);

void streaming_rgb2ycbcr_ref(int8_t* out, const int8_t* in, int cols);
