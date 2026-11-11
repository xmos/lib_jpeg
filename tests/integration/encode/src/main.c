// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.c
 * @brief JPEG encode integration test
 *
 * Reads a raw image binary, encodes it with lib_jpeg and writes a .jpg file.
 *
 * Usage:
 *   xsim --args bin/test_encode.xe <width> <height> <input.bin> <output.jpg>
 *
 * Input binary format: interleaved RGB, int8 per channel (pixel value - 128),
 * row-major, width * height * 3 bytes. Width and height must be multiples of 16.
 */

#include <alloca.h>
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jpeg.h"

#define IMG_CHANS   3

/* Round up to a multiple of 8 bytes to keep buffers double-word aligned */
#define ALIGN8(x)   (((x) + 7) & ~(size_t)7)

static void read_file(const char* path, void* buf, size_t size)
{
    FILE* f = fopen(path, "rb");
    assert(f != NULL && "cannot open input file");
    size_t n = fread(buf, 1, size, f);
    fclose(f);
    assert(n == size && "input file smaller than width * height * 3");
}

static void write_file(const char* path, const void* buf, size_t size)
{
    FILE* f = fopen(path, "wb");
    assert(f != NULL && "cannot open output file");
    size_t n = fwrite(buf, 1, size, f);
    fclose(f);
    assert(n == size && "failed to write output file");
}

static size_t encode(
    const int8_t* src,
    int8_t* dst,
    size_t dst_size,
    unsigned width,
    unsigned height)
{
    jpeg_encode_t enc DWORD_ALIGNED;
    memset(&enc, 0, sizeof(enc));
    jpeg_encode_start(&enc, dst, height, width, IMG_CHANS, RGB);
    jpeg_encode(&enc, src);
    size_t out_size = jpeg_encode_finish(&enc);
    assert(out_size > 0 && out_size <= dst_size && "invalid encoded size");
    return out_size;
}

int main(int argc, char* argv[])
{
    assert(argc == 5 && "usage: <width> <height> <input.bin> <output.jpg>");

    const unsigned width = (unsigned)atoi(argv[1]);
    const unsigned height = (unsigned)atoi(argv[2]);
    const char* in_path = argv[3];
    const char* out_path = argv[4];

    assert(width > 0 && height > 0 && "invalid image size");
    assert((width % 16) == 0 && (height % 16) == 0 && "width and height must be multiples of 16");
    assert((width % IN_COLS) == 0 && "width must be a multiple of IN_COLS");

    const size_t src_size = ALIGN8((size_t)width * height * IMG_CHANS);
    // Worst case: the encoder does not know dst capacity and any raw input is accepted
    const size_t dst_size = ALIGN8(JPEG_OUTPUT_SIZE_MAX(width, height, IMG_CHANS));

    // Single stack buffer split into [src | dst]
    int8_t* buf = alloca(src_size + dst_size + 8);
    int8_t* src = (int8_t*)ALIGN8((uintptr_t)buf);
    int8_t* dst = src + src_size;

    // read, encode, write
    read_file(in_path, src, (size_t)width * height * IMG_CHANS);
    size_t out_size = encode(src, dst, dst_size, width, height);
    write_file(out_path, dst, out_size);

    printf("Encoded %ux%u -> %u bytes: %s\n", width, height, (unsigned)out_size, out_path);
    return 0;
}
