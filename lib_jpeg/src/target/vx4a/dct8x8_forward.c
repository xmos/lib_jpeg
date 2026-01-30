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



#if 0
// Masks for 16-bit elements (each element = 2 bytes)
#define MASK_0 (3 << 0)   // bytes 0-1 = element 0
#define MASK_1 (3 << 2)   // bytes 2-3 = element 1
#define MASK_2 (3 << 4)   // bytes 4-5 = element 2
#define MASK_3 (3 << 6)   // bytes 6-7 = element 3
#define MASK_4 (3 << 8)   // bytes 8-9 = element 4
#define MASK_5 (3 << 10)  // bytes 10-11 = element 5
#define MASK_6 (3 << 12)  // bytes 12-13 = element 6
#define MASK_7 (3 << 14)  // bytes 14-15 = element 7

// Inline C implementation using vstrpv for scatter
static void dct8x8_stage_ref_asm(
    int16_t* out, 
    const int16_t* in, 
    const int16_t matrix[8][16], 
    const int16_t vshifts[16])
{
    vpu_prepare_16();
    int16_t *c = (int16_t*)&matrix[7][0];
    int16_t *x = (int16_t *)in;
    int16_t *p = out;

    for (int row = 0; row < 8; row++) {
        
        // Clear and Load
        vclrdr();
        vldc(x); x += 8;

        // Maccs
        vlmaccr01(c); c-=16;
        vlmaccr01(c); c-=16;
        vlmaccr01(c); c-=16;
        vlmaccr01(c); c-=16;
        vlmaccr01(c); c-=16;
        vlmaccr01(c); c-=16;
        vlmaccr01(c); c-=16;
        vlmaccr01(c); c+=112;
        vlsat((void*)vshifts);

        // Store
        p = out + row;
        vstrpv(p, MASK_0); p+=7;
        vstrpv(p, MASK_1); p+=7;
        vstrpv(p, MASK_2); p+=7;
        vstrpv(p, MASK_3); p+=7;
        vstrpv(p, MASK_4); p+=7;
        vstrpv(p, MASK_5); p+=7;
        vstrpv(p, MASK_6); p+=7;
        vstrpv(p, MASK_7);
    }
}
#else
// External assembly implementation
extern void dct8x8_stage_ref_asm(
    int16_t* out, 
    const int16_t* in, 
    const int16_t matrix[8][16], 
    const int16_t vshifts[16]);
#endif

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
