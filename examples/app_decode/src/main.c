// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.c
 * @brief JPEG decoder example using file input and BMP output.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "jpeg.h"

#define CLOCKS_PER_MILLISEC (double)(CLOCKS_PER_SEC / 1000)

#define JPEG_INPUT_FILE       "xmos-sw-ip.jpg"
#define BMP_OUTPUT_FILE       "decoded.bmp"
#define JPEG_INPUT_MAX_BYTES  40000
#define JPEG_INPUT_WIDTH      400
#define JPEG_INPUT_HEIGHT     400
#define JPEG_DECODE_SCALE     1
#define RGB_WIDTH             (JPEG_INPUT_WIDTH >> JPEG_DECODE_SCALE)
#define RGB_HEIGHT            (JPEG_INPUT_HEIGHT >> JPEG_DECODE_SCALE)
#define RGB_SIZE              JPEG_DECODE_OUTPUT_SIZE(RGB_WIDTH, RGB_HEIGHT)

static uint8_t jpeg_in[JPEG_INPUT_MAX_BYTES];
static uint8_t rgb_out[RGB_SIZE];
static uint8_t decode_work[JPEG_DECODE_WORK_SIZE] WORD_ALIGNED;

static void write_u16_le(FILE* f, uint16_t value)
{
    fputc(value & 0xFF, f);
    fputc((value >> 8) & 0xFF, f);
}

static void write_u32_le(FILE* f, uint32_t value)
{
    fputc(value & 0xFF, f);
    fputc((value >> 8) & 0xFF, f);
    fputc((value >> 16) & 0xFF, f);
    fputc((value >> 24) & 0xFF, f);
}

static int write_bmp(const char* filename, const uint8_t* rgb, uint16_t width, uint16_t height)
{
    FILE* f = fopen(filename, "wb");
    if (f == NULL) {
        return 0;
    }

    uint32_t row_bytes = (uint32_t)width * 3;
    uint32_t row_stride = (row_bytes + 3u) & ~3u;
    uint32_t pixel_bytes = row_stride * height;
    uint32_t file_size = 54u + pixel_bytes;

    fputc('B', f);
    fputc('M', f);
    write_u32_le(f, file_size);
    write_u16_le(f, 0);
    write_u16_le(f, 0);
    write_u32_le(f, 54);

    write_u32_le(f, 40);
    write_u32_le(f, width);
    write_u32_le(f, height);
    write_u16_le(f, 1);
    write_u16_le(f, 24);
    write_u32_le(f, 0);
    write_u32_le(f, pixel_bytes);
    write_u32_le(f, 2835);
    write_u32_le(f, 2835);
    write_u32_le(f, 0);
    write_u32_le(f, 0);

    for (int row = height - 1; row >= 0; row--) {
        const uint8_t* src = rgb + ((size_t)row * width * 3);
        for (uint16_t col = 0; col < width; col++) {
            fputc(src[col * 3 + 2], f);
            fputc(src[col * 3 + 1], f);
            fputc(src[col * 3 + 0], f);
        }
        for (uint32_t pad = row_bytes; pad < row_stride; pad++) {
            fputc(0, f);
        }
    }

    fclose(f);
    return 1;
}

static size_t read_file(const char* filename, uint8_t* dst, size_t dst_size)
{
    FILE* f = fopen(filename, "rb");
    if (f == NULL) {
        return 0;
    }

    size_t size = fread(dst, 1, dst_size, f);
    fclose(f);
    return size;
}

int main(void)
{
    printf("JPEG Decode Example (File Input)\n");
    printf("================================\n");

    size_t jpeg_size = read_file(JPEG_INPUT_FILE, jpeg_in, sizeof(jpeg_in));
    if (jpeg_size == 0) {
        printf("Failed to read %s\n", JPEG_INPUT_FILE);
        return 1;
    }

    jpeg_decode_info_t info;
    memset(rgb_out, 0, sizeof(rgb_out));
    memset(decode_work, 0, sizeof(decode_work));

    clock_t t0 = clock();
    jpeg_decode_result_t result = jpeg_decode(
        jpeg_in,
        jpeg_size,
        rgb_out,
        sizeof(rgb_out),
        decode_work,
        sizeof(decode_work),
        JPEG_DECODE_SCALE,
        &info);
    clock_t t1 = clock();

    printf("Result = %d\n", result);
    printf("Input JPEG size = %lu\n", (unsigned long)jpeg_size);
    printf("Image = %u x %u\n", info.width, info.height);
    printf("Output = %u x %u x %u\n", info.output_width, info.output_height, info.channels);
    printf("Output bytes = %lu\n", (unsigned long)info.output_size);
    printf("Elapsed = %.2f ms\n", (double)(t1 - t0) / CLOCKS_PER_MILLISEC);

    if (result != JPEG_DECODE_OK) {
        return 1;
    }

    if (write_bmp(BMP_OUTPUT_FILE, rgb_out, info.output_width, info.output_height)) {
        printf("Wrote %s\n", BMP_OUTPUT_FILE);
    } else {
        printf("Failed to write %s\n", BMP_OUTPUT_FILE);
        return 1;
    }

    return 0;
}
