// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#if defined(__xcore__) || defined(__riscv_xxcore)
#include <xcore/hwtimer.h>
#define GET_TIME_FUNC get_reference_time
#else
#include <time.h>
#define GET_TIME_FUNC (unsigned)clock
#endif

#include "jpeg.h"
#include "jpeg_stream.h"
#include "streaming_rgb2ycbcr.h"

#include "unity_fixture.h"

/* Unity test group */
TEST_GROUP(ycbcr);
TEST_SETUP(ycbcr) { fflush(stdout); printf("\n--- ycbcr ---\n"); }
TEST_TEAR_DOWN(ycbcr) {}

TEST_GROUP_RUNNER(ycbcr)
{
    RUN_TEST_CASE(ycbcr, ref_vs_fw);
}

#define NPX 64
#define SIZE (NPX * 3)


// -----------------------------------------------------------

static
void print_array(int8_t* array, unsigned size)
{
    for (unsigned i = 0; i < size; ++i) {
        printf("%d ", array[i]);
        if ((i + 1) % 16 == 0) {
            printf("\n");
        }
    }
    printf("\n");
}

static
void rand_array(int8_t* array, unsigned size)
{
    for (unsigned i = 0; i < size; i++)
    {
        array[i] = (int8_t)((rand() % 255) - 127);
    }
}

static
float compute_mse(int8_t* arr1, int8_t* arr2, unsigned size)
{
    const float inv_size = 1.0f / (float)size;
    float mse = 0.0f;
    for (unsigned i = 0; i < size; i++) {
        float tmp = arr1[i] - arr2[i];
        tmp *= tmp;
        mse += tmp;
    }
    return mse * inv_size;
}


TEST(ycbcr, ref_vs_fw)
{
    static int8_t in_arr[SIZE] = { 0 };
    static int8_t out_ref[SIZE] = { 0 };
    static int8_t out_fw[SIZE] = { 0 };
    rand_array(in_arr, SIZE);
    unsigned t0 = GET_TIME_FUNC();
    streaming_rgb2ycbcr_ref(out_ref, in_arr, NPX);
    unsigned t1 = GET_TIME_FUNC();
    streaming_rgb2ycbcr(out_fw, in_arr, NPX);
    unsigned t2 = GET_TIME_FUNC();
    print_array(out_ref, SIZE);
    print_array(out_fw, SIZE);
    float mse = compute_mse(out_ref, out_fw, SIZE);
    printf("mse : %f\n", mse);
    printf("ref time: %u\n", t1 - t0);
    printf("fw time: %u\n", t2 - t1);
}
