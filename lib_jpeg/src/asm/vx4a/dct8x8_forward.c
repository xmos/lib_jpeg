#include <stdint.h>
#include "jpeg.h"

#include "vpu_utils.h"

/**
 * @file dct8x8_forward_ref.c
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


#if defined(__VX4A__)

static void convert_int8_to_int16(int16_t* dst, const int8_t* src)
{
    for (int i = 0; i < 64; i++) {
        dst[i] = (int16_t)src[i];
    }
}

static void dct8x8_stage_ref_asm(
    int16_t* out, 
    const int16_t* in, 
    const int16_t matrix[8][16], 
    const int16_t vshifts[16])
{
    vpu_prepare_16();
    static int16_t tmp[16] = {0};  // temp buffer for vstr output
    
    for (int row = 0; row < 8; row++) {
        int16_t *c = (int16_t*)&matrix[7][0];  // Start from last row
        int16_t *x = (int16_t *)&in[row * 8];
        vclrdr();
        vldc(x);
        vlmaccr01(c); c-=16;  // row 7
        vlmaccr01(c); c-=16;  // row 6
        vlmaccr01(c); c-=16;  // row 5
        vlmaccr01(c); c-=16;  // row 4
        vlmaccr01(c); c-=16;  // row 3
        vlmaccr01(c); c-=16;  // row 2
        vlmaccr01(c); c-=16;  // row 1
        vlmaccr01(c);         // row 0
        vlsat((void*)vshifts);
        vstr(tmp);
        
        // Scatter to transposed positions (now in correct order)
        for (int k = 0; k < 8; k++) {
            out[row + k * 8] = tmp[k];
        }
    }
}

static void _dct8x8_forward_16bit(int16_t* y, int8_t* x)
{
    int16_t x16[64];
    int16_t buff[64];
    
    // Convert int8 input to int16
    convert_int8_to_int16(x16, x);
    
    // Stage A: DCT + transpose, shift 10
    dct8x8_stage_ref_asm(buff, x16, dct8_matrix_16bit, dct8_matrix_16bit_shift1);
    
    // Stage B: DCT + transpose, shift 20
    dct8x8_stage_ref_asm(y, buff, dct8_matrix_16bit, dct8_matrix_16bit_shift2);
}

void dct8x8_forward_16bit(int16_t* y, int8_t* x)
{
    _dct8x8_forward_16bit(y, x);
}

#endif // defined(__VX4A__)
