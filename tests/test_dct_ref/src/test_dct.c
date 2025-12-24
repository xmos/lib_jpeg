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

/* Test vectors - known DCT results for verification */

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

/* Unity test group */
TEST_GROUP(dct);
TEST_SETUP(dct) { fflush(stdout); printf("\n--- dct ---\n"); }
TEST_TEAR_DOWN(dct) {}

TEST_GROUP_RUNNER(dct) {
    RUN_TEST_CASE(dct, stageA_zeros);
    RUN_TEST_CASE(dct, stageA_dc_only);
    RUN_TEST_CASE(dct, stageA_gradient);
    RUN_TEST_CASE(dct, full_dct_zeros);
    RUN_TEST_CASE(dct, full_dct_dc_only);
    RUN_TEST_CASE(dct, full_dct_gradient);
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

TEST(dct, full_dct_zeros)
{
    int16_t intermediate[64];
    int16_t result[64];
    
    dct8x8_stageA(intermediate, test_zeros, dct8_matrix_16bit);
    dct8x8_stageB_16bit(result, intermediate, dct8_matrix_16bit);
    
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_EQUAL_INT16(0, result[i]);
    }
    printf("full_dct_zeros: PASS\n");
}

TEST(dct, full_dct_dc_only)
{
    int16_t intermediate[64];
    int16_t result[64];
    
    dct8x8_stageA(intermediate, test_dc_only, dct8_matrix_16bit);
    dct8x8_stageB_16bit(result, intermediate, dct8_matrix_16bit);
    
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
    int16_t intermediate[64];
    int16_t result[64];
    
    dct8x8_stageA(intermediate, test_gradient, dct8_matrix_16bit);
    dct8x8_stageB_16bit(result, intermediate, dct8_matrix_16bit);
    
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
