// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#include <stdint.h>
#include <string.h>

#include "unity_fixture.h"
#include "jpeg.h"
#include "tjpgd.h"

TEST_GROUP(huffman);
TEST_SETUP(huffman) {}
TEST_TEAR_DOWN(huffman) {}

static uint8_t header[JPEG_HEADER_SIZE];
static size_t header_pos;

JD_FPTRGROUP("tjpgd_input") static size_t read_header(JDEC* jd, uint8_t* buf, size_t n)
{
    n = (n < sizeof(header) - header_pos) ? n : sizeof(header) - header_pos;
    if (buf != NULL) memcpy(buf, &header[header_pos], n);
    header_pos += n;
    return n;
}

/* Encoder code and length must match the decoder's for every symbol */
static void check_table(const JDEC* jd, int id, int is_ac, const uint16_t* codes, const int* sizes)
{
    int k = 0;
    for (int len = 1; len <= 16; len++) {
        for (int n = 0; n < jd->huffbits[id][is_ac][len - 1]; n++, k++) {
            uint8_t sym = jd->huffdata[id][is_ac][k];
            // Encoder index: DC = size; AC = run * 10 + size, EOB = 0, ZRL = 161
            int i = !is_ac ? sym : sym == 0xF0 ? 161 : (sym >> 4) * 10 + (sym & 0xF);
            TEST_ASSERT_EQUAL_INT(len, sizes[i]);
            TEST_ASSERT_EQUAL_HEX16(jd->huffcode[id][is_ac][k], codes[i]);
        }
    }
}

TEST(huffman, codes_match_decoder)
{
    static uint8_t work[JPEG_DECODE_WORK_SIZE] WORD_ALIGNED;
    static jpeg_encode_t enc DWORD_ALIGNED;
    JDEC jd;

    // Write the JPEG header and let the decoder build its Huffman tables from it
    jpeg_encode_start(&enc, header, 16, 80, 3, RGB);
    header_pos = 0;
    TEST_ASSERT_EQUAL(JDR_OK, jd_prepare(&jd, read_header, work, sizeof(work), NULL));

    check_table(&jd, 0, 0, luminance_dc_code_table, luminance_dc_size_table);
    check_table(&jd, 0, 1, luminance_ac_code_table, luminance_ac_size_table);
    check_table(&jd, 1, 0, chrominance_dc_code_table, chrominance_dc_size_table);
    check_table(&jd, 1, 1, chrominance_ac_code_table, chrominance_ac_size_table);
}

TEST_GROUP_RUNNER(huffman)
{
    RUN_TEST_CASE(huffman, codes_match_decoder);
}
