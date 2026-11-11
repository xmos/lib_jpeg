// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.c
 * @brief JPEG encode integration test
 *
 * Reads a raw image binary, encodes it with lib_jpeg and writes a .jpg file.
 *   full    whole image in memory, whole JPEG in one buffer  (jpeg_encode)
 *   stream  16-row strips in, JPEG written out per strip     (jpeg_encode_stream_*)
 *
 * Usage:
 *   xsim --args bin/test_encode.xe <width> <height> <input.bin> <output.jpg> <full|stream>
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

static void read_exact(FILE* f, void* buf, size_t size)
{
    size_t n = fread(buf, 1, size, f);
    assert(n == size && "input file smaller than width * height * 3");
}

static void write_exact(FILE* f, const void* buf, size_t size)
{
    size_t n = fwrite(buf, 1, size, f);
    assert(n == size && "failed to write output file");
}

/* Whole image in, whole JPEG out */
static size_t encode_full(FILE* fin, FILE* fout, unsigned width, unsigned height)
{
    const size_t src_size = ALIGN8((size_t)width * height * IMG_CHANS);
    const size_t dst_size = ALIGN8(JPEG_OUTPUT_SIZE_SAFE(width, height, IMG_CHANS));

    // Single stack buffer split into [src | dst]
    int8_t* buf = alloca(src_size + dst_size + 8);
    int8_t* src = (int8_t*)ALIGN8((uintptr_t)buf);
    int8_t* dst = src + src_size;

    read_exact(fin, src, (size_t)width * height * IMG_CHANS);

    jpeg_encode_t enc DWORD_ALIGNED;
    memset(&enc, 0, sizeof(enc));
    jpeg_encode_start(&enc, dst, height, width, IMG_CHANS, RGB);
    jpeg_encode(&enc, src);
    size_t total = jpeg_encode_finish(&enc);
    assert(total > 0 && total <= dst_size && "invalid encoded size");

    write_exact(fout, dst, total);
    return total;
}

/* 16-row strips in, JPEG bytes out after every call */
static size_t encode_stream(FILE* fin, FILE* fout, unsigned width, unsigned height)
{
    const size_t strip_bytes = (size_t)IN_ROWS * width * IMG_CHANS;
    const size_t strip_size = ALIGN8(strip_bytes);
    const size_t dst_size = ALIGN8(JPEG_STREAM_OUTPUT_SIZE_SAFE(width, IMG_CHANS));

    // Single stack buffer split into [strip | dst]
    int8_t* buf = alloca(strip_size + dst_size + 8);
    int8_t* strip = (int8_t*)ALIGN8((uintptr_t)buf);
    int8_t* dst = strip + strip_size;

    jpeg_encode_t enc DWORD_ALIGNED;
    memset(&enc, 0, sizeof(enc));
    size_t total = 0, n;

    n = jpeg_encode_stream_start(&enc, dst, height, width, IMG_CHANS, RGB);
    write_exact(fout, dst, n);
    total += n;

    for (unsigned row = 0; row < height; row += IN_ROWS) {
        read_exact(fin, strip, strip_bytes);
        n = jpeg_encode_stream_strip(&enc, dst, strip);
        assert(n <= dst_size && "strip output overflowed the stream buffer");
        write_exact(fout, dst, n);
        total += n;
    }

    n = jpeg_encode_stream_finish(&enc, dst);
    write_exact(fout, dst, n);
    return total + n;
}

int main(int argc, char* argv[])
{
    assert(argc == 6 && "usage: <width> <height> <input.bin> <output.jpg> <full|stream>");

    const unsigned width = (unsigned)atoi(argv[1]);
    const unsigned height = (unsigned)atoi(argv[2]);
    const char* in_path = argv[3];
    const char* out_path = argv[4];
    const char* mode = argv[5];

    const int stream = (strcmp(mode, "stream") == 0);
    assert((stream || strcmp(mode, "full") == 0) && "mode must be full or stream");
    assert(width > 0 && height > 0 && "invalid image size");
    assert((width % 16) == 0 && (height % 16) == 0 && "width and height must be multiples of 16");

    FILE* fin = fopen(in_path, "rb");
    assert(fin != NULL && "cannot open input file");
    FILE* fout = fopen(out_path, "wb");
    assert(fout != NULL && "cannot open output file");

    size_t total = stream
        ? encode_stream(fin, fout, width, height)
        : encode_full(fin, fout, width, height);

    fclose(fin);
    fclose(fout);

    printf("Encoded %ux%u [%s] -> %u bytes: %s\n", width, height, mode, (unsigned)total, out_path);
    return 0;
}
