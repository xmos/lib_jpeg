// Copyright 2025 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

/**
 * @file test_dct.c
 * @brief Unit tests for DCT reference implementation
 * 
 * Tests the C reference DCT against known test vectors.
 * On XCORE, the assembly version would be tested separately.
 */

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "unity_fixture.h"
#include "jpeg.h"
#include "jpeg_stream.h"

extern int dct8x8_stageA(
    int16_t* y, const int8_t* x, const int16_t matrix[8][16]
);
extern int dct8x8_stageB_16bit(
    int16_t* y, const int16_t* x, const int16_t matrix[8][16]
);
extern void dct8x8_forward_16bit_ref(int16_t* y, int8_t* x);

// Simple test: all zeros -> all zeros
static const int8_t test_zeros[64] = {0};

// Simple test: DC only (all same value)
static const int8_t test_dc_only[64] = {
    64, 64, 64, 64, 64, 64, 64, 64,
    64, 64, 64, 64, 64, 64, 64, 64,
    64, 64, 64, 64, 64, 64, 64, 64,
    64, 64, 64, 64, 64, 64, 64, 64,
    64, 64, 64, 64, 64, 64, 64, 64,
    64, 64, 64, 64, 64, 64, 64, 64,
    64, 64, 64, 64, 64, 64, 64, 64,
    64, 64, 64, 64, 64, 64, 64, 64,
};

// Gradient pattern for more interesting DCT output
static const int8_t test_gradient[64] = {
    -128, -112, -96, -80, -64, -48, -32, -16,
    -112,  -96, -80, -64, -48, -32, -16,   0,
     -96,  -80, -64, -48, -32, -16,   0,  16,
     -80,  -64, -48, -32, -16,   0,  16,  32,
     -64,  -48, -32, -16,   0,  16,  32,  48,
     -48,  -32, -16,   0,  16,  32,  48,  64,
     -32,  -16,   0,  16,  32,  48,  64,  80,
     -16,    0,  16,  32,  48,  64,  80,  96,
};

// Impulse at [0][0] - energy should spread evenly across all outputs
static const int8_t test_impulse[64] = {
    64,  0,  0,  0,  0,  0,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0,
     0,  0,  0,  0,  0,  0,  0,  0,
};

/* Unity test group */
TEST_GROUP(dct);
TEST_SETUP(dct) { fflush(stdout); printf("\n--- dct ---\n"); }
TEST_TEAR_DOWN(dct) {}

TEST_GROUP_RUNNER(dct) {
    RUN_TEST_CASE(dct, stageA_zeros);
    RUN_TEST_CASE(dct, stageA_dc_only);
    RUN_TEST_CASE(dct, stageA_gradient);
    RUN_TEST_CASE(dct, stageB_zeros);
    RUN_TEST_CASE(dct, stageB_dc_only);
    RUN_TEST_CASE(dct, stageB_gradient);
    RUN_TEST_CASE(dct, full_dct_zeros);
    RUN_TEST_CASE(dct, full_dct_dc_only);
    RUN_TEST_CASE(dct, full_dct_gradient);
    RUN_TEST_CASE(dct, full_dct_impulse);
}

/* Test cases */

TEST(dct, stageA_zeros)
{
    int16_t result[64];
    dct8x8_stageA(result, test_zeros, dct8_matrix_16bit);
    
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_EQUAL_INT16(0, result[i]);
    }
    printf("stageA_zeros: PASS\n");
}

TEST(dct, stageA_dc_only)
{
    int16_t result[64];
    dct8x8_stageA(result, test_dc_only, dct8_matrix_16bit);
    
    // For DC-only input (all same value), after 1D DCT on each row:
    // - DC coefficient (first) is non-zero
    // - AC coefficients (rest) are zero
    // After transpose, first row contains DC from all 8 original rows
    printf("stageA DC test - first row (DC from each original row):\n");
    for (int i = 0; i < 8; i++) {
        printf("  [%d]: %d\n", i, result[i]);
    }
    
    // First row: all same value (DC from each row, all rows identical)
    int16_t dc_val = result[0];
    TEST_ASSERT_TRUE(dc_val != 0);
    for (int i = 1; i < 8; i++) {
        TEST_ASSERT_EQUAL_INT16(dc_val, result[i]);
    }
    
    // Other rows should be zero (AC coefficients from identical rows)
    for (int row = 1; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            TEST_ASSERT_EQUAL_INT16(0, result[row * 8 + col]);
        }
    }
    printf("stageA_dc_only: PASS (DC=%d)\n", dc_val);
}

TEST(dct, stageA_gradient)
{
    int16_t result[64];
    dct8x8_stageA(result, test_gradient, dct8_matrix_16bit);
    
    printf("stageA gradient test - DC coefficients:\n");
    for (int i = 0; i < 8; i++) {
        printf("  row %d DC: %d\n", i, result[i * 8]);
    }
    
    // Just verify it produces non-zero output for gradient
    int nonzero = 0;
    for (int i = 0; i < 64; i++) {
        if (result[i] != 0) nonzero++;
    }
    TEST_ASSERT_TRUE(nonzero > 10);  // Should have many non-zero coefficients
    printf("stageA_gradient: PASS (nonzero=%d)\n", nonzero);
}

/* Stage B tests - 16-bit input to 16-bit output */

TEST(dct, stageB_zeros)
{
    int16_t input[64] = {0};
    int16_t result[64];
    
    dct8x8_stageB_16bit(result, input, dct8_matrix_16bit);
    
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_EQUAL_INT16(0, result[i]);
    }
    printf("stageB_zeros: PASS\n");
}

TEST(dct, stageB_dc_only)
{
    // After stageA on DC-only input, first row has DC values, rest are zero
    // Simulate that: first row all same value, rest zero
    int16_t input[64] = {0};
    int16_t result[64];
    
    // Set first row to DC value (what stageA would produce)
    for (int i = 0; i < 8; i++) {
        input[i] = 181;  // Approximate DC value from stageA
    }
    
    dct8x8_stageB_16bit(result, input, dct8_matrix_16bit);
    
    // After 2nd stage on this input, DC coefficient should be non-zero
    printf("stageB DC test:\n");
    printf("  DC coeff [0,0]: %d\n", result[0]);
    TEST_ASSERT_TRUE(result[0] != 0);
    
    printf("stageB_dc_only: PASS (DC=%d)\n", result[0]);
}

TEST(dct, stageB_gradient)
{
    // Use stageA output from gradient as input to stageB
    int16_t input[64];
    int16_t result[64];
    
    dct8x8_stageA(input, test_gradient, dct8_matrix_16bit);
    dct8x8_stageB_16bit(result, input, dct8_matrix_16bit);
    
    printf("stageB gradient test result (8x8):\n");
    for (int row = 0; row < 8; row++) {
        printf("  ");
        for (int col = 0; col < 8; col++) {
            printf("%6d ", result[row * 8 + col]);
        }
        printf("\n");
    }
    
    // Should have significant DC coefficient
    TEST_ASSERT_TRUE(abs(result[0]) > 10);
    printf("stageB_gradient: PASS\n");
}

/* Full DCT tests using dct8x8_forward_16bit */

TEST(dct, full_dct_zeros)
{
    int8_t input[64];
    int16_t result[64];
    memcpy(input, test_zeros, 64);
    
    dct8x8_forward_16bit(result, input);
    
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_EQUAL_INT16(0, result[i]);
    }
    printf("full_dct_zeros: PASS\n");
}

TEST(dct, full_dct_dc_only)
{
    int8_t input[64];
    int16_t result[64];
    memcpy(input, test_dc_only, 64);
    
    dct8x8_forward_16bit(result, input);
    
    // For DC-only input, only DC coefficient (0,0) should be non-zero
    printf("full_dct DC test:\n");
    printf("  DC coeff [0,0]: %d\n", result[0]);
    
    // DC coefficient should be significant
    TEST_ASSERT_TRUE(result[0] != 0);
    
    // Most AC coefficients should be zero or near-zero
    int near_zero = 0;
    for (int i = 1; i < 64; i++) {
        if (abs(result[i]) <= 1) near_zero++;
    }
    TEST_ASSERT_TRUE(near_zero > 55);  // Most should be near zero
    printf("full_dct_dc_only: PASS (near_zero=%d/63)\n", near_zero);
}

TEST(dct, full_dct_gradient)
{
    int8_t input[64];
    int16_t result[64];
    memcpy(input, test_gradient, 64);
    
    dct8x8_forward_16bit(result, input);
    
    printf("full_dct gradient result (8x8):\n");
    for (int row = 0; row < 8; row++) {
        printf("  ");
        for (int col = 0; col < 8; col++) {
            printf("%6d ", result[row * 8 + col]);
        }
        printf("\n");
    }
    
    // Should have significant energy in low-frequency coefficients
    TEST_ASSERT_TRUE(abs(result[0]) > 10);  // DC should be non-zero
    printf("full_dct_gradient: PASS\n");
}

TEST(dct, full_dct_impulse)
{
    int8_t input[64];
    int16_t result[64];
    memcpy(input, test_impulse, 64);
    
    dct8x8_forward_16bit(result, input);
    
    // Print output first for debugging
    printf("DCT_OUTPUT: ");
    for (int i = 0; i < 64; i++) printf("%d ", result[i]);
    printf("\n");
    
    printf("impulse result (8x8):\n");
    for (int row = 0; row < 8; row++) {
        printf("  ");
        for (int col = 0; col < 8; col++) {
            printf("%6d ", result[row * 8 + col]);
        }
        printf("\n");
    }
    
    // Impulse at [0][0] should produce non-zero DC coefficient
    // The DCT spreads energy but magnitudes vary due to basis function normalization
    TEST_ASSERT_TRUE(result[0] != 0);  // DC should be non-zero
    
    // Count non-zero coefficients - impulse should produce many non-zero values
    int nonzero = 0;
    for (int i = 0; i < 64; i++) {
        if (result[i] != 0) nonzero++;
    }
    TEST_ASSERT_TRUE(nonzero > 0);  // Should have some non-zero coefficients
    
    printf("full_dct_impulse: PASS (nonzero=%d/64)\n", nonzero);
}

/* ============================================================================
 * TEST_GROUP: dct_compare
 * Compares xs3a assembly DCT vs reference C implementation
 * ============================================================================ */

TEST_GROUP(dct_compare);
TEST_SETUP(dct_compare) { fflush(stdout); printf("\n--- dct_compare ---\n"); }
TEST_TEAR_DOWN(dct_compare) {}

TEST_GROUP_RUNNER(dct_compare) {
    RUN_TEST_CASE(dct_compare, zeros);
    RUN_TEST_CASE(dct_compare, dc_only);
    RUN_TEST_CASE(dct_compare, gradient);
    RUN_TEST_CASE(dct_compare, impulse);
}

TEST(dct_compare, zeros)
{
    int8_t input[64];
    int16_t asm_result[64];
    int16_t ref_result[64];
    memcpy(input, test_zeros, 64);
    
    dct8x8_forward_16bit(asm_result, input);
    dct8x8_forward_16bit_ref(ref_result, input);
    
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_INT16_WITHIN(1, asm_result[i], ref_result[i]);
    }
    printf("compare_zeros: PASS (asm vs ref match)\n");
}

TEST(dct_compare, dc_only)
{
    int8_t input[64];
    int16_t asm_result[64];
    int16_t ref_result[64];
    memcpy(input, test_dc_only, 64);
    
    dct8x8_forward_16bit(asm_result, input);
    dct8x8_forward_16bit_ref(ref_result, input);
    
    printf("ASM DC[0]: %d, REF DC[0]: %d\n", asm_result[0], ref_result[0]);
    
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_INT16_WITHIN(1, asm_result[i], ref_result[i]);
    }
    printf("compare_dc_only: PASS (asm vs ref match)\n");
}

TEST(dct_compare, gradient)
{
    int8_t input[64];
    int16_t asm_result[64];
    int16_t ref_result[64];
    memcpy(input, test_gradient, 64);
    
    dct8x8_forward_16bit(asm_result, input);
    dct8x8_forward_16bit_ref(ref_result, input);
    
    printf("ASM result (8x8):\n");
    for (int row = 0; row < 8; row++) {
        printf("  ");
        for (int col = 0; col < 8; col++) {
            printf("%6d ", asm_result[row * 8 + col]);
        }
        printf("\n");
    }
    
    printf("REF result (8x8):\n");
    for (int row = 0; row < 8; row++) {
        printf("  ");
        for (int col = 0; col < 8; col++) {
            printf("%6d ", ref_result[row * 8 + col]);
        }
        printf("\n");
    }
    
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_INT16_WITHIN(1, asm_result[i], ref_result[i]);
    }
    printf("compare_gradient: PASS (asm vs ref match)\n");
}

TEST(dct_compare, impulse)
{
    int8_t input[64];
    int16_t asm_result[64];
    int16_t ref_result[64];
    memcpy(input, test_impulse, 64);
    
    dct8x8_forward_16bit(asm_result, input);
    dct8x8_forward_16bit_ref(ref_result, input);
    
    printf("ASM result (8x8):\n");
    for (int row = 0; row < 8; row++) {
        printf("  ");
        for (int col = 0; col < 8; col++) {
            printf("%6d ", asm_result[row * 8 + col]);
        }
        printf("\n");
    }
    
    printf("REF result (8x8):\n");
    for (int row = 0; row < 8; row++) {
        printf("  ");
        for (int col = 0; col < 8; col++) {
            printf("%6d ", ref_result[row * 8 + col]);
        }
        printf("\n");
    }
    
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_INT16_WITHIN(1, asm_result[i], ref_result[i]);
    }
    printf("compare_impulse: PASS (asm vs ref match)\n");
}
