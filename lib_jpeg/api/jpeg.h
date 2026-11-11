// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file
 * All ``lib_jpeg`` functions can be accessed via the ``jpeg.h`` header file:
 * @code{.c}
 * #include "jpeg.h"
 * @endcode
 */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef __jpeg_conf_h_exists__
#include "jpeg_conf.h"
#endif

/* set default config values for anything not defined in jpeg_conf.h */
#include "jpeg_conf_defaults.h"

/**
 * Conservative JPEG file size estimate,
 * this estimate is considered safe for natural images.
 *
 * @param w: Image Width
 * @param h: Image Height
 * @param c: Image Chans
 *
 * @returns Estimated safe file size based on 4:1 compression ratio.
 */
#ifndef JPEG_OUTPUT_SIZE_SAFE
#define JPEG_OUTPUT_SIZE_SAFE(w,h,c) ((((w)*(h)*(c))/4) + JPEG_HEADER_SIZE)  // ~4:1 compression
#endif

/**
 * Worst case JPEG file size,
 * for pathological images.
 *
 * @param w: Image Width
 * @param h: Image Height
 * @param c: Image Chans
 *
 * @returns Worst case file size.
 */
#ifndef JPEG_OUTPUT_SIZE_MAX
#define JPEG_OUTPUT_SIZE_MAX(w,h,c)  (((w)*(h)*(c)) + JPEG_HEADER_SIZE)      // Worst-case
#endif

/**
 * brief description
 *
 * @param w: Image Width
 * @param h: Image Height
 *
 * @returns return
 */
#ifndef JPEG_DECODE_OUTPUT_SIZE
#define JPEG_DECODE_OUTPUT_SIZE(w,h) ((w) * (h) * JPEG_DECODE_OUTPUT_CHANS)
#endif

/* Colorspace */
/**
 * Input colorspace: ``RGB``, ``BGR``, ``YCbCr``, ``YUV``, ``GRAY``, etc.
 */
typedef enum { GRAY, BGR, BGRA, RGB, RGBA, YUV, YCbCr, UNDEFINED } Colorspace;

/**
 * jpeg_encode_stream_t JPEG Encoder Stream Structure more
 */
typedef struct {
    uint32_t bitstream[JPEG_BITSTREAM_WORDS];  ///< bitstream
    int numel;              ///< numel
    int bit_idx;            ///< bit_idx
    int n_chans;            ///< n_chans
} jpeg_encode_stream_t;

/**
 * Encoder state structure.
 * Must be declared with ``DWORD_ALIGNED`` attribute.
 */
typedef struct {
    void* dst;
    void* dst_start;
    jpeg_encode_stream_t stream;
    uint32_t word;
    int word_bits;
    int16_t prevDC_Y, prevDC_Cb, prevDC_Cr;
    uint16_t rows, cols, row_stride;
    Colorspace colorspace;
    uint16_t chunk_cols;    ///< chunk width chosen for this image
    uint16_t row;           ///< next row to encode (strip API)
    uint8_t restart_idx;    ///< next restart marker index
} jpeg_encode_t;

/**
 * brief description
 */
typedef enum {
    JPEG_DECODE_OK = 0,
    JPEG_DECODE_PARAM_ERROR,
    JPEG_DECODE_INPUT_ERROR,
    JPEG_DECODE_FORMAT_ERROR,
    JPEG_DECODE_UNSUPPORTED,
    /* Caller-provided work buffer is too small. Increase work_size. */
    JPEG_DECODE_WORK_BUFFER_TOO_SMALL,
    /* TJpgDec stream input buffer is too small. Increase configured JD_SZBUF. */
    JPEG_DECODE_STREAM_BUFFER_TOO_SMALL,
    JPEG_DECODE_OUTPUT_BUFFER_TOO_SMALL,
    JPEG_DECODE_INTERRUPTED,
    JPEG_DECODE_ERROR
} jpeg_decode_result_t;

// api

/**
 * brief description
 */
typedef struct {
    uint16_t width;
    uint16_t height;
    uint16_t output_width;
    uint16_t output_height;
    uint8_t channels;
    size_t output_size;
} jpeg_decode_info_t;

/* ---------- High-Level API -------------- */
// api
/**
 * Initialize encoder and write JPEG headers.
 */
void jpeg_encode_start(
    jpeg_encode_t* enc,
    void* dst,
    uint16_t rows,
    uint16_t cols,
    uint16_t channels,
    Colorspace colorspace
);

/**
 * Encode image data.
 */
void jpeg_encode(jpeg_encode_t* enc, const void* src);

/**
 * Finalize JPEG and return output size.
 */
size_t jpeg_encode_finish(jpeg_encode_t* enc);

/* ---------- Streaming API -------------- */
/*
 * Input and output are both streamed: the image is fed IN_ROWS (16) rows at a
 * time, and every call writes into the dst it is given and returns the number of
 * bytes written, so the caller can send them and reuse the buffer.
 *
 *   n = jpeg_encode_stream_start(&enc, buf, rows, cols, 3, RGB);    send(buf, n);
 *   for each 16-row strip:
 *       n = jpeg_encode_stream_strip(&enc, buf, strip);             send(buf, n);
 *   n = jpeg_encode_stream_finish(&enc, buf);                       send(buf, n);
 *
 * buf must hold JPEG_STREAM_OUTPUT_SIZE_SAFE(cols, channels) bytes.
 */

/**
 * Output buffer size for one streaming call (header or one strip),
 * same ~4:1 assumption as JPEG_OUTPUT_SIZE_SAFE.
 */
#ifndef JPEG_STREAM_OUTPUT_SIZE_SAFE
#define JPEG_STREAM_OUTPUT_SIZE_SAFE(w,c) JPEG_OUTPUT_SIZE_SAFE(w, IN_ROWS, c)
#endif

/**
 * Initialize encoder and write JPEG headers into dst.
 * @returns bytes written
 */
size_t jpeg_encode_stream_start(
    jpeg_encode_t* enc,
    void* dst,
    uint16_t rows,
    uint16_t cols,
    uint16_t channels,
    Colorspace colorspace
);

/**
 * Encode the next strip of IN_ROWS (16) rows into dst.
 * The strip holds IN_ROWS * cols * channels bytes, with the same layout as jpeg_encode().
 * @returns bytes written
 */
size_t jpeg_encode_stream_strip(jpeg_encode_t* enc, void* dst, const void* strip);

/**
 * Write the end of image marker into dst.
 * @returns bytes written
 */
size_t jpeg_encode_stream_finish(jpeg_encode_t* enc, void* dst);

/**
 * brief description
 */
jpeg_decode_result_t jpeg_decode(
    const void* jpeg_data,
    size_t jpeg_size,
    void* rgb_out,
    size_t rgb_out_size,
    void* work,
    size_t work_size,
    uint8_t scale,
    jpeg_decode_info_t* info
);

/**
 * brief description
 */
void jpeg_rgb2ycbcr(
    int8_t* out,
    const int8_t* in,
    int cols
);

/* Tables */
extern uint8_t  zigzag_table[64];
extern const int16_t dct8_matrix_16bit_shift1[16];
extern const int16_t dct8_matrix_16bit_shift2[16];
extern int16_t  dct8_matrix_16bit[8][16];
extern int32_t  dct8_matrix_precomputed[64][64];  // C[u][i] * C[v][j] for 2D DCT
extern uint8_t  QL50[8][8];
extern int32_t  QL50_mul[8][8];
extern int      QL50_rshift;
extern uint8_t  QC50[8][8];
extern int32_t  QC50_mul[8][8];
extern int      QC50_rshift;

extern uint16_t luminance_dc_code_table[12];
extern int      luminance_dc_size_table[12];
extern uint16_t chrominance_dc_code_table[12];
extern int      chrominance_dc_size_table[12];
extern uint16_t luminance_ac_code_table[162];
extern int      luminance_ac_size_table[162];
extern uint16_t chrominance_ac_code_table[162];
extern int      chrominance_ac_size_table[162];

extern const uint8_t jpeg_dqt_luminance[];
extern const uint8_t jpeg_dqt_chrominance[];
extern const uint8_t jpeg_fixed_tables[];
extern const size_t  jpeg_dqt_luminance_size;
extern const size_t  jpeg_dqt_chrominance_size;
extern const size_t  jpeg_fixed_tables_size;
