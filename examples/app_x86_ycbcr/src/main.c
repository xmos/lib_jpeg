// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.c
 * @brief JPEG encoder example for host (x86/x64) testing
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

extern int8_t image_data[IMG_SIZE];

void print_array(int8_t *array, size_t size) {
    for (size_t i = 0; i < size; ++i) {
        printf("%d ", array[i]);
        if ((i + 1) % 16 == 0) {
            printf("\n");
        }
    }
    printf("\n");
}

#define NCOLS 12
int8_t arr_expect[NCOLS] = {
    -99, -4, 9, -113, -2, 6, -123, 0, 2, -128, 0, 0
};

int arrays_equal(const int8_t *a, const int8_t *b, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

int main(void)
{
    print_array(image_data, NCOLS);
    streaming_rgb2ycbcr_fixed_point(image_data, image_data, NCOLS);
    print_array(image_data, NCOLS);
    print_array(arr_expect, NCOLS);

    if (arrays_equal(image_data, arr_expect, NCOLS)) {
        printf("Arrays match\n");
    } else {
        printf("Arrays differ\n");
    }
    return 0;
}
