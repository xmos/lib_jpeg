// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.c
 * @brief JPEG encode example using SRAM memory
 *
 * This example demonstrates JPEG encoding with image data in internal SRAM.
 * Generate test data with: python python/generate_test_data.py --input <image>
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "jpeg.h"


#ifdef ENABLE_DDR
#include "image_data_DDR.h"
#define BUFF_LOCATION __attribute__((section(".ExtMem_data")))
#else
#include "image_data_SRAM.h"
#define ENABLE_DDR 0
#define BUFF_LOCATION
#endif

#define TICKS_TO_MS(x) ((float)((x) * 1000.0) / CLOCKS_PER_SEC)

// ============================================================================
// Memory Layout
// ============================================================================

// Output buffer size (safe estimate for natural images)
#define DST_SIZE_SAFE   JPEG_OUTPUT_SIZE_SAFE(IMG_WIDTH, IMG_HEIGHT, IMG_CHANS)
#define DST_SIZE_MAX    JPEG_OUTPUT_SIZE_MAX(IMG_WIDTH, IMG_HEIGHT, IMG_CHANS)
#define DST_SIZE DST_SIZE_SAFE

/* Output buffer */
BUFF_LOCATION static int8_t buf[DST_SIZE];
void* dst = (void*)buf;

#ifndef OUTPUT_FILE_NAME
#define OUTPUT_FILE_NAME "out.jpg"
#endif

int main()
{
    printf("\nJPEG Encode Example - DDR %s\n", ENABLE_DDR ? "ENABLED" : "DISABLED");
    printf("==================================\n");

    /* Input Image Data */
    int8_t* src = (int8_t*)image_data;

    jpeg_encode_t enc DWORD_ALIGNED;
    memset(&enc, 0, sizeof(enc));

    clock_t t0 = clock();

    jpeg_encode_start(&enc, dst, IMG_HEIGHT, IMG_WIDTH, IMG_CHANS, DATA_FORMAT);
    jpeg_encode(&enc, src);
    size_t size = jpeg_encode_finish(&enc);

    clock_t t1 = clock();


    // Write to file
    FILE* f = fopen(OUTPUT_FILE_NAME, "wb");
    fwrite(dst, 1, size, f);
    fclose(f);


    printf("\nImage Data:\n");
    printf("---------------------------------------\n");
    printf("| %-16s | %16s |\n",         "Filename", OUTPUT_FILE_NAME);
    printf("| %-16s | %13i px |\n",      "Width", IMG_WIDTH);
    printf("| %-16s | %13i px |\n",      "Height", IMG_HEIGHT);
    printf("| %-16s | %12.2f KiB |\n",   "Input Size", (float)sizeof(image_data) / 1024);
    printf("| %-16s | %12.2f KiB |\n",   "Output Buffer", (float)DST_SIZE / 1024);
    printf("| %-16s | %12.2f KiB |\n",   "Output Filesize", (float)size / 1024);
    printf("| %-16s | %13.4f ms |\n",    "Time Taken", TICKS_TO_MS(t1 - t0));
    printf("---------------------------------------\n");
    return 0;
}
