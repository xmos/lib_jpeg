// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

/**
 * @file test_rgb2ycbcr.c
 * @brief Unit tests for RGB to YCbCr conversion
 */

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "unity_fixture.h"
#include "jpeg.h"
#include "streaming_rgb2ycbcr.h"

#define TEST_COLS 16
#define TOLERANCE 2  // Allow small rounding differences

/* Unity test group */
TEST_GROUP(rgb2ycbcr);
TEST_SETUP(rgb2ycbcr) { fflush(stdout); printf("\n--- rgb2ycbcr ---\n"); }
TEST_TEAR_DOWN(rgb2ycbcr) {}

TEST_GROUP_RUNNER(rgb2ycbcr) {
    RUN_TEST_CASE(rgb2ycbcr, black);
    RUN_TEST_CASE(rgb2ycbcr, white);
    RUN_TEST_CASE(rgb2ycbcr, red);
    RUN_TEST_CASE(rgb2ycbcr, green);
    RUN_TEST_CASE(rgb2ycbcr, blue);
    RUN_TEST_CASE(rgb2ycbcr, gray);
}

/* Helper: create RGB row with single color */
static void fill_rgb(int8_t* buf, int cols, int8_t r, int8_t g, int8_t b)
{
    for (int i = 0; i < cols; i++) {
        buf[i * 3 + 0] = r;
        buf[i * 3 + 1] = g;
        buf[i * 3 + 2] = b;
    }
}

/* Test cases */

TEST(rgb2ycbcr, black)
{
    int8_t rgb[TEST_COLS * 3];
    int8_t ycbcr[TEST_COLS * 3];
    
    // Black: RGB = (0,0,0) in unsigned = (-128,-128,-128) in signed
    fill_rgb(rgb, TEST_COLS, -128, -128, -128);
    streaming_rgb2ycbcr(ycbcr, rgb, TEST_COLS);
    
    // Y should be -128 (0 in unsigned), Cb and Cr should be ~0
    printf("Black: Y=%d, Cb=%d, Cr=%d\n", ycbcr[0], ycbcr[1], ycbcr[2]);
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, -128, ycbcr[0]);  // Y
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, 0, ycbcr[1]);     // Cb
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, 0, ycbcr[2]);     // Cr
}

TEST(rgb2ycbcr, white)
{
    int8_t rgb[TEST_COLS * 3];
    int8_t ycbcr[TEST_COLS * 3];
    
    // White: RGB = (255,255,255) in unsigned = (127,127,127) in signed
    fill_rgb(rgb, TEST_COLS, 127, 127, 127);
    streaming_rgb2ycbcr(ycbcr, rgb, TEST_COLS);
    
    // Y should be 127 (255 in unsigned), Cb and Cr should be ~0
    printf("White: Y=%d, Cb=%d, Cr=%d\n", ycbcr[0], ycbcr[1], ycbcr[2]);
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, 127, ycbcr[0]);   // Y
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, 0, ycbcr[1]);     // Cb
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, 0, ycbcr[2]);     // Cr
}

TEST(rgb2ycbcr, red)
{
    int8_t rgb[TEST_COLS * 3];
    int8_t ycbcr[TEST_COLS * 3];
    
    // Pure red: RGB = (255,0,0) unsigned = (127,-128,-128) signed
    fill_rgb(rgb, TEST_COLS, 127, -128, -128);
    streaming_rgb2ycbcr(ycbcr, rgb, TEST_COLS);
    
    // Red should produce positive Cr, negative Cb
    printf("Red: Y=%d, Cb=%d, Cr=%d\n", ycbcr[0], ycbcr[1], ycbcr[2]);
    TEST_ASSERT_TRUE(ycbcr[2] > 50);   // Cr should be strongly positive
    TEST_ASSERT_TRUE(ycbcr[1] < -20);  // Cb should be negative
}

TEST(rgb2ycbcr, green)
{
    int8_t rgb[TEST_COLS * 3];
    int8_t ycbcr[TEST_COLS * 3];
    
    // Pure green: RGB = (0,255,0) unsigned = (-128,127,-128) signed
    fill_rgb(rgb, TEST_COLS, -128, 127, -128);
    streaming_rgb2ycbcr(ycbcr, rgb, TEST_COLS);
    
    // Green has high Y (luminance), negative Cb and Cr
    printf("Green: Y=%d, Cb=%d, Cr=%d\n", ycbcr[0], ycbcr[1], ycbcr[2]);
    TEST_ASSERT_TRUE(ycbcr[0] > 0);    // Y should be positive (green has high luminance)
    TEST_ASSERT_TRUE(ycbcr[1] < 0);    // Cb should be negative
    TEST_ASSERT_TRUE(ycbcr[2] < 0);    // Cr should be negative
}

TEST(rgb2ycbcr, blue)
{
    int8_t rgb[TEST_COLS * 3];
    int8_t ycbcr[TEST_COLS * 3];
    
    // Pure blue: RGB = (0,0,255) unsigned = (-128,-128,127) signed
    fill_rgb(rgb, TEST_COLS, -128, -128, 127);
    streaming_rgb2ycbcr(ycbcr, rgb, TEST_COLS);
    
    // Blue should produce positive Cb, negative Cr
    printf("Blue: Y=%d, Cb=%d, Cr=%d\n", ycbcr[0], ycbcr[1], ycbcr[2]);
    TEST_ASSERT_TRUE(ycbcr[1] > 50);   // Cb should be strongly positive
    TEST_ASSERT_TRUE(ycbcr[2] <= -20); // Cr should be negative
}

TEST(rgb2ycbcr, gray)
{
    int8_t rgb[TEST_COLS * 3];
    int8_t ycbcr[TEST_COLS * 3];
    
    // Mid gray: RGB = (128,128,128) unsigned = (0,0,0) signed
    fill_rgb(rgb, TEST_COLS, 0, 0, 0);
    streaming_rgb2ycbcr(ycbcr, rgb, TEST_COLS);
    
    // Gray should have Y=0 (128 unsigned), Cb=Cr=0
    printf("Gray: Y=%d, Cb=%d, Cr=%d\n", ycbcr[0], ycbcr[1], ycbcr[2]);
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, 0, ycbcr[0]);   // Y
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, 0, ycbcr[1]);   // Cb
    TEST_ASSERT_INT8_WITHIN(TOLERANCE, 0, ycbcr[2]);   // Cr
}
