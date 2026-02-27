#pragma once
 
#include <stdint.h>

void dct8x8_forward_16bit(int16_t* y, int8_t* x);

void dct8x8_forward_16bit_ref(int16_t* y, int8_t* x);
