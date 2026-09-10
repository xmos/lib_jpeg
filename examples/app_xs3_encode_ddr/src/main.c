// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.c
 * @brief JPEG encode example using XS3 DDR memory
 * 
 * This example demonstrates JPEG encoding with image data in external DDR memory.
 * Generate test data with: python python/generate_test_data.py
 */

#include <stdint.h>
#include <stdio.h>          
#include <string.h>

#include <xcore/hwtimer.h>

#include "DDR_image_data.h"
#include "jpeg.h"

// ============================================================================
// Memory Layout
// ============================================================================

// Output buffer size (safe estimate for natural images)
#define DST_SIZE    JPEG_OUTPUT_SIZE_SAFE(DDR_IMG_WIDTH, DDR_IMG_HEIGHT, DDR_IMG_CHANS)

// DDR memory: source image followed by JPEG output buffer
__attribute__((section(".ExtMem_data")))
extern char DDR[];

int main()
{
    printf("JPEG Encode Example (XS3 DDR Image Data)\n");

    int8_t* src = (int8_t*)&DDR[0];
    void*   dst = (void*)&DDR[DDR_IMG_SIZE];
    
    jpeg_encode_t enc DWORD_ALIGNED;
    uint32_t t0, t1;
    
    t0 = get_reference_time();
    
    jpeg_encode_start(&enc, dst, DDR_IMG_HEIGHT, DDR_IMG_WIDTH, DDR_IMG_CHANS, DATA_FORMAT);
    jpeg_encode(&enc, src);
    size_t size = jpeg_encode_finish(&enc);
    
    t1 = get_reference_time();
    
    // Write to file via xscope
    FILE* f = fopen("test.jpg", "wb");
    fwrite(dst, 1, size, f);
    fclose(f);
    
    // Checksum for verification
    uint32_t cksum = 0;
    for (size_t i = 0; i < size; i++) {
        cksum += ((uint8_t*)dst)[i];
    }
    
    printf("Elapsed = %lu ms\n", (t1 - t0) / 100000);
    printf("Maxsize = %zu\n", DST_SIZE);
    printf("Filesize = %zu\n", size);
    printf("checksum = %08lX\n", cksum);
    
    return 0;
}
