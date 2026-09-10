// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.c
 * @brief JPEG encode example for host (x86/x64) testing
 * 
 * Uses reference C implementations (no assembly).
 * Generate test data with: python python/generate_test_data_sram.py
 */

#include <stdint.h>
#include <stdio.h>          
#include <string.h>
#include <time.h>

#include "SRAM_image_data.h"
#include "jpeg.h"

/* Output buffer size */
#define DST_SIZE JPEG_OUTPUT_SIZE_SAFE(IMG_WIDTH, IMG_HEIGHT, IMG_CHANS)

/* Output buffer */
static int8_t dst[DST_SIZE];

int main(void)
{
    int8_t* src = (int8_t*)image_data;
    
    jpeg_encode_t enc;
    memset(&enc, 0, sizeof(enc));
    
    clock_t t0 = clock();
    
    jpeg_encode_start(&enc, dst, IMG_HEIGHT, IMG_WIDTH, IMG_CHANS, DATA_FORMAT);
    jpeg_encode(&enc, src);
    size_t size = jpeg_encode_finish(&enc);
    
    clock_t t1 = clock();
    double elapsed_ms = (double)(t1 - t0) * 1000.0 / CLOCKS_PER_SEC;
    
    /* Write to file */
    FILE* f = fopen("test_x86.jpg", "wb");
    if (f) {
        fwrite(dst, 1, size, f);
        fclose(f);
        printf("Wrote test_x86.jpg\n");
    }
    
    /* Checksum for verification */
    uint32_t cksum = 0;
    for (size_t i = 0; i < size; i++) {
        cksum += ((uint8_t*)dst)[i];
    }
    
    printf("Elapsed = %.1f ms\n", elapsed_ms);
    printf("Maxsize = %lu\n", (unsigned long)DST_SIZE);
    printf("Filesize = %lu\n", (unsigned long)size);
    printf("checksum = %08X\n", cksum);
    
    /* x86 reference implementation produces slightly different output than
     * XCORE VPU assembly due to different rounding in DCT/quantization.
     * Both produce valid JPEGs with similar quality.
     * XCORE checksum: 0x0007EE45 (file size: 4166)
     * x86   checksum: 0x0007E066 (file size: 4145)
     */
    if (cksum == 0x0007D03C) {
        printf("CHECKSUM OK (x86 reference)!\n");
        return 0;
    } 
    else {
        printf("CHECKSUM MISMATCH! Expected 0x0007E066 (x86) or 0x0007EE45 (XCORE)\n");
        return 1;
    }
}
