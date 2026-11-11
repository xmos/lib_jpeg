// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

/**
 * @file test_profile.c
 * @brief Encoder timing per image size, full and streaming mode.
 *
 * Only measures running time, the image content is a fixed pattern.
 * instr = time * THREAD_MIPS (xcore.ai: 600 MHz / 5 = 120 MIPS per thread).
 * MIPS  = instr / 1e6, i.e. MIPS needed at 1 image per second (x fps for more).
 * instr and MIPS are meaningless on native builds, only time is.
 */

#include <alloca.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "unity_fixture.h"
#include "jpeg.h"

#define CHANS        3
#define THREAD_MIPS  120.0

TEST_GROUP(profile);
TEST_SETUP(profile) { fflush(stdout); printf("\n--- profile ---\n"); }
TEST_TEAR_DOWN(profile) {}

TEST_GROUP_RUNNER(profile) {
    RUN_TEST_CASE(profile, encode_time);
}

/* Encode one image, return elapsed clock() ticks */
static clock_t encode_ticks(unsigned w, unsigned h, int stream)
{
    const size_t row_bytes = (size_t)w * CHANS;
    const size_t out_size = stream
        ? JPEG_STREAM_OUTPUT_SIZE_SAFE(w, CHANS)
        : JPEG_OUTPUT_SIZE_SAFE(w, h, CHANS);
    int8_t* src = alloca(h * row_bytes + 8);
    int8_t* dst = alloca(out_size + 8);
    src = (int8_t*)(((uintptr_t)src + 7) & ~(uintptr_t)7);
    dst = (int8_t*)(((uintptr_t)dst + 7) & ~(uintptr_t)7);

    // content does not matter, just not all zeros
    for (size_t i = 0; i < h * row_bytes; i++) {
        src[i] = (int8_t)((i * 7) ^ (i >> 5));
    }

    jpeg_encode_t enc DWORD_ALIGNED;
    memset(&enc, 0, sizeof(enc));
    size_t size = 0;

    clock_t t0 = clock();
    if (stream) {
        size += jpeg_encode_stream_start(&enc, dst, h, w, CHANS, RGB);
        for (unsigned row = 0; row < h; row += IN_ROWS) {
            size += jpeg_encode_stream_strip(&enc, dst, src + row * row_bytes);
        }
        size += jpeg_encode_stream_finish(&enc, dst);
    } else {
        jpeg_encode_start(&enc, dst, h, w, CHANS, RGB);
        jpeg_encode(&enc, src);
        size = jpeg_encode_finish(&enc);
    }
    clock_t t1 = clock();

    TEST_ASSERT_TRUE_MESSAGE(size > 0, "encode produced no output");
    return t1 - t0;
}

TEST(profile, encode_time)
{
    static const unsigned sizes[][2] = { {64, 64}, {160, 128}, {320, 240} };
    static const char* modes[] = { "full", "stream" };

    printf("| %-9s | %-6s | %10s | %12s | %8s | %11s |\n", "size", "mode", "time ms", "instr", "MIPS", "instr/pixel");
    printf("|-----------|--------|------------|--------------|----------|-------------|\n");
    for (unsigned s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
        const unsigned w = sizes[s][0], h = sizes[s][1];
        for (int m = 0; m < 2; m++) {
            const double ms = 1000.0 * (double)encode_ticks(w, h, m) / CLOCKS_PER_SEC;
            const double instr = ms * 1e-3 * THREAD_MIPS * 1e6;
            printf("| %4ux%-4u | %-6s | %10.3f | %12.0f | %8.3f | %11.1f |\n",
                w, h, modes[m], ms, instr, instr / 1e6, instr / (w * h));
        }
    }
}
