/**
 * @file dct8x8_ref.c
 * @brief Reference C implementation of 8x8 DCT (for non-XCORE platforms)
 * 
 * These functions match the output of the VPU-optimized assembly versions.
 * The DCT is computed in two stages with a transpose between them.
 */
#if !defined(__XS3A__)

#include <stdint.h>

/**
 * Stage A: 8x8 DCT on int8 input, produces transposed int16 output.
 * 
 * For each row of input x, compute: out_col = matrix * x_row
 * The output is transposed (rows become columns).
 * Right-shift by 10 bits (matching VPU saturation).
 */
int dct8x8_stageA(int16_t* y, const int8_t* x, const int16_t matrix[8][16])
{
    int16_t tmp[8][8];
    
    // Compute DCT: for each row of x, multiply by matrix rows
    for (int row = 0; row < 8; row++) {
        for (int k = 0; k < 8; k++) {
            int32_t acc = 0;
            for (int col = 0; col < 8; col++) {
                acc += (int32_t)matrix[k][col] * (int32_t)x[row * 8 + col];
            }
            // Right-shift 10 bits (VPU uses vlsat with value 10)
            tmp[row][k] = (int16_t)((acc + (1 << 9)) >> 10);
        }
    }
    
    // Transpose: tmp[row][col] -> y[col][row]
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            y[col * 8 + row] = tmp[row][col];
        }
    }
    
    return 0;  // Return value matches ASM (headroom indicator, not used)
}

/**
 * Stage B: 8x8 DCT on int16 input, produces transposed int16 output.
 * 
 * For each row of input x, compute: out_col = matrix * x_row
 * The output is transposed (rows become columns).
 * Right-shift by 20 bits (matching VPU saturation).
 */
int dct8x8_stageB_16bit(int16_t* y, const int16_t* x, const int16_t matrix[8][16])
{
    int16_t tmp[8][8];
    
    // Compute DCT: for each row of x, multiply by matrix rows
    for (int row = 0; row < 8; row++) {
        for (int k = 0; k < 8; k++) {
            int64_t acc = 0;
            for (int col = 0; col < 8; col++) {
                acc += (int64_t)matrix[k][col] * (int64_t)x[row * 8 + col];
            }
            // Right-shift 20 bits (VPU uses vlsat with value 20)
            tmp[row][k] = (int16_t)((acc + (1 << 19)) >> 20);
        }
    }
    
    // Transpose: tmp[row][col] -> y[col][row]
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            y[col * 8 + row] = tmp[row][col];
        }
    }
    
    return 0;
}

#endif // !defined(__XS3A__)
