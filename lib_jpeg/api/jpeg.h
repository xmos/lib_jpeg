/** @file jpeg.h - JPEG encoder/decoder (ISO/IEC 10918-1) */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef __jpeg_conf_h_exists__
#include "jpeg_conf.h"
#endif

/* Processing Configuration */
#ifndef IN_ROWS
#define IN_ROWS  16     // Chunk height (fixed for 4:2:0)
#endif
#ifndef IN_COLS
#define IN_COLS  80     // Chunk width (multiple of 16)
#endif
#ifndef IN_CHANS
#define IN_CHANS 3      // YCbCr channels
#endif

/* Buffer Sizing */
#ifndef JPEG_HEADER_SIZE
#define JPEG_HEADER_SIZE             620
#endif
#ifndef JPEG_OUTPUT_SIZE_SAFE
#define JPEG_OUTPUT_SIZE_SAFE(w,h,c) ((((w)*(h)*(c))/4) + JPEG_HEADER_SIZE)  // ~4:1 compression
#endif
#ifndef JPEG_OUTPUT_SIZE_MAX
#define JPEG_OUTPUT_SIZE_MAX(w,h,c)  (((w)*(h)*(c)) + JPEG_HEADER_SIZE)      // Worst-case
#endif

/* Decoder sizing */
#ifndef JPEG_DECODE_WORK_SIZE
#define JPEG_DECODE_WORK_SIZE        3500
#endif
#ifndef JPEG_DECODE_OUTPUT_CHANS
#define JPEG_DECODE_OUTPUT_CHANS     3
#endif
#ifndef JPEG_DECODE_OUTPUT_SIZE
#define JPEG_DECODE_OUTPUT_SIZE(w,h) ((w) * (h) * JPEG_DECODE_OUTPUT_CHANS)
#endif

/* Utility */
#ifndef MAX
#define MAX(x, y) (((x) > (y)) ? (x) : (y))
#endif
#ifndef MIN
#define MIN(x, y) (((x) < (y)) ? (x) : (y))
#endif

#ifndef ALIGNMENT
#define ALIGNMENT(N)  __attribute__((aligned(N)))
#endif
#ifndef WORD_ALIGNED
#define WORD_ALIGNED  ALIGNMENT(4)
#endif
#ifndef DWORD_ALIGNED
#define DWORD_ALIGNED ALIGNMENT(8)
#endif

/* Bitstream */
#ifndef N
#ifdef MAX_SIZE_JPEG_BITSTREAM
#define N (MAX_SIZE_JPEG_BITSTREAM)
#else
#define N (256)
#endif
#endif

/* Colorspace */
typedef enum { GRAY, BGR, BGRA, RGB, RGBA, YUV, YCbCr, UNDEFINED } Colorspace;

/* JPEG Encoder Stream Structure */
typedef struct {
    uint32_t bitstream[N];
    int numel;
    int bit_idx;
    int n_chans;
} jpeg_encode_stream_t;

/* Encoder state. Must be DWORD_ALIGNED. */
typedef struct {
    void* dst;
    void* dst_start;
    jpeg_encode_stream_t stream;
    uint32_t word;
    int word_bits;
    int16_t prevDC_Y, prevDC_Cb, prevDC_Cr;
    uint16_t rows, cols, row_stride;
    Colorspace colorspace;
} jpeg_encode_t;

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

typedef struct {
    uint16_t width;
    uint16_t height;
    uint16_t output_width;
    uint16_t output_height;
    uint8_t channels;
    size_t output_size;
} jpeg_decode_info_t;

/* ---------- High-Level API -------------- */
void jpeg_encode_start(
    jpeg_encode_t* enc,
    void* dst,
    uint16_t rows,
    uint16_t cols,
    uint16_t channels,
    Colorspace colorspace
);
void jpeg_encode(jpeg_encode_t* enc, const void* src);
size_t jpeg_encode_finish(jpeg_encode_t* enc);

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
