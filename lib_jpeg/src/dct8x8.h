#pragma once
 
#include <stdint.h>

/** Forward 8x8 DCT: int8 input -> int16 output */
void dct8x8_forward_16bit(int16_t* y, int8_t* x);
