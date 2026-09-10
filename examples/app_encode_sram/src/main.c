// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.c
 * @brief JPEG encode example using SRAM memory
 *
 * This example demonstrates JPEG encoding with image data in internal SRAM.
 * Generate test data with: python python/generate_test_data_sram.py
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <xcore/hwtimer.h>

#include "SRAM_image_data.h"
#include "jpeg.h"


// ============================================================================
// Memory Layout
// ============================================================================

// Output buffer size (safe estimate for natural images)
#define DST_SIZE    JPEG_OUTPUT_SIZE_SAFE(IMG_WIDTH, IMG_HEIGHT, IMG_CHANS)

// Output buffer in SRAM
int8_t dst[DST_SIZE];

int main()
{
    printf("JPEG Encode Example (SRAM Image Data)\n");
    int8_t* src = (int8_t*)image_data;

    jpeg_encode_t enc DWORD_ALIGNED;
    uint32_t t0, t1;

    t0 = get_reference_time();

    jpeg_encode_start(&enc, dst, IMG_HEIGHT, IMG_WIDTH, IMG_CHANS, DATA_FORMAT);
    jpeg_encode(&enc, src);
    size_t size = jpeg_encode_finish(&enc);

    t1 = get_reference_time();

    // Checksum for verification
    uint32_t cksum = 0;
    for (size_t i = 0; i < size; i++) {
        cksum += ((uint8_t*)dst)[i];
    }

    printf("Elapsed = %lu ms\n", (t1 - t0) / 100000);
    printf("Maxsize = %zu\n", DST_SIZE);
    printf("Filesize = %zu\n", size);
    printf("checksum = %08lX\n", cksum);

    // Write to file
    FILE* f = fopen("test.jpg", "wb");
    fwrite(dst, 1, size, f);
    fclose(f);

    return 0;
}
