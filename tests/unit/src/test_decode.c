// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unity_fixture.h"

#include "jpeg.h"
#include "jpeg_test_data.h"
#include "tjpgdcnf.h"

TEST_GROUP(decode);
TEST_SETUP(decode) { fflush(stdout); printf("\n--- decode ---\n"); }
TEST_TEAR_DOWN(decode) {}

TEST_GROUP_RUNNER(decode)
{
    RUN_TEST_CASE(decode, rgb888_memory_buffer);
    RUN_TEST_CASE(decode, output_buffer_too_small);
    RUN_TEST_CASE(decode, stream_buffer_too_small);
    RUN_TEST_CASE(decode, truncated_input_fails);
}

static const uint8_t jpeg_segment_larger_than_stream_buffer[] = {
    0xFF, 0xD8,
    0xFF, 0xC0,
    ((JD_SZBUF + 3) >> 8) & 0xFF,
    (JD_SZBUF + 3) & 0xFF,
};

static uint32_t checksum(const uint8_t* data, size_t size)
{
    uint32_t cksum = 0;
    for (size_t i = 0; i < size; i++) {
        cksum += data[i];
    }
    return cksum;
}

TEST(decode, rgb888_memory_buffer)
{
    static uint8_t work[JPEG_DECODE_WORK_SIZE] WORD_ALIGNED;
    static uint8_t rgb[JPEG_DECODE_OUTPUT_SIZE(JPEG_TEST_WIDTH, JPEG_TEST_HEIGHT)];
    jpeg_decode_info_t info;

    memset(work, 0, sizeof(work));
    memset(rgb, 0, sizeof(rgb));

    jpeg_decode_result_t result = jpeg_decode(
        jpeg_test_data,
        jpeg_test_data_size,
        rgb,
        sizeof(rgb),
        work,
        sizeof(work),
        0,
        &info);

    uint32_t cksum = checksum(rgb, sizeof(rgb));
    printf("decode checksum = %08lX\n", (unsigned long)cksum);

    TEST_ASSERT_EQUAL(JPEG_DECODE_OK, result);
    TEST_ASSERT_EQUAL_UINT16(JPEG_TEST_WIDTH, info.width);
    TEST_ASSERT_EQUAL_UINT16(JPEG_TEST_HEIGHT, info.height);
    TEST_ASSERT_EQUAL_UINT16(JPEG_TEST_WIDTH, info.output_width);
    TEST_ASSERT_EQUAL_UINT16(JPEG_TEST_HEIGHT, info.output_height);
    TEST_ASSERT_EQUAL_UINT8(JPEG_TEST_CHANS, info.channels);
    TEST_ASSERT_EQUAL_size_t(sizeof(rgb), info.output_size);
    TEST_ASSERT_EQUAL_HEX32(0x00005391, cksum);
}

TEST(decode, output_buffer_too_small)
{
    static uint8_t work[JPEG_DECODE_WORK_SIZE] WORD_ALIGNED;
    static uint8_t rgb[1];
    jpeg_decode_info_t info;

    jpeg_decode_result_t result = jpeg_decode(
        jpeg_test_data,
        jpeg_test_data_size,
        rgb,
        sizeof(rgb),
        work,
        sizeof(work),
        0,
        &info);

    TEST_ASSERT_EQUAL(JPEG_DECODE_OUTPUT_BUFFER_TOO_SMALL, result);
    TEST_ASSERT_EQUAL_UINT16(JPEG_TEST_WIDTH, info.width);
    TEST_ASSERT_EQUAL_UINT16(JPEG_TEST_HEIGHT, info.height);
}

TEST(decode, stream_buffer_too_small)
{
    static uint8_t work[JPEG_DECODE_WORK_SIZE] WORD_ALIGNED;
    static uint8_t rgb[JPEG_DECODE_OUTPUT_SIZE(JPEG_TEST_WIDTH, JPEG_TEST_HEIGHT)];
    jpeg_decode_info_t info;

    jpeg_decode_result_t result = jpeg_decode(
        jpeg_segment_larger_than_stream_buffer,
        sizeof(jpeg_segment_larger_than_stream_buffer),
        rgb,
        sizeof(rgb),
        work,
        sizeof(work),
        0,
        &info);

    TEST_ASSERT_EQUAL(JPEG_DECODE_STREAM_BUFFER_TOO_SMALL, result);
}

TEST(decode, truncated_input_fails)
{
    static uint8_t work[JPEG_DECODE_WORK_SIZE] WORD_ALIGNED;
    static uint8_t rgb[JPEG_DECODE_OUTPUT_SIZE(JPEG_TEST_WIDTH, JPEG_TEST_HEIGHT)];
    jpeg_decode_info_t info;

    jpeg_decode_result_t result = jpeg_decode(
        jpeg_test_data,
        jpeg_test_data_size / 2,
        rgb,
        sizeof(rgb),
        work,
        sizeof(work),
        0,
        &info);

    TEST_ASSERT_NOT_EQUAL(JPEG_DECODE_OK, result);
}
