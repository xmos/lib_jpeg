// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#pragma once
 
#include <stdint.h>

void dct8x8_forward_16bit(int16_t* y, int8_t* x);

void dct8x8_forward_16bit_ref(int16_t* y, int8_t* x);
