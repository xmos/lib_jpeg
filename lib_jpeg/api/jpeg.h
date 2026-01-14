/** @file jpeg.h - JPEG encoder (ISO/IEC 10918-1) */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Platform-specific: clz (count leading zeros) */
#if defined(__XS3A__)
#include <xclib.h>  /* XCORE provides clz() */
#elif defined(__GNUC__) || defined(__clang__)
static inline int clz(unsigned int x) {
    return x ? __builtin_clz(x) : 32;
}
#else
static inline int clz(unsigned int x) {
    if (x == 0) return 32;
    int n = 0;
    if (x <= 0x0000FFFF) { n += 16; x <<= 16; }
    if (x <= 0x00FFFFFF) { n +=  8; x <<=  8; }
    if (x <= 0x0FFFFFFF) { n +=  4; x <<=  4; }
    if (x <= 0x3FFFFFFF) { n +=  2; x <<=  2; }
    if (x <= 0x7FFFFFFF) { n +=  1; }
    return n;
}
#endif

/* Processing Configuration */
#define IN_ROWS  16     // Chunk height (fixed for 4:2:0)
#define IN_COLS  80     // Chunk width (multiple of 16)
#define IN_CHANS 3      // YCbCr channels

/* Buffer Sizing */
#define JPEG_HEADER_SIZE             620
#define JPEG_OUTPUT_SIZE_SAFE(w,h,c) ((((w)*(h)*(c))/4) + JPEG_HEADER_SIZE)  // ~4:1 compression
#define JPEG_OUTPUT_SIZE_MAX(w,h,c)  (((w)*(h)*(c)) + JPEG_HEADER_SIZE)      // Worst-case

/* Colorspace */
enum Colorspace { GRAY, BGR, BGRA, RGB, RGBA, YUV, YCbCr, UNDEFINED };

/* Utility */
#define MAX(x, y) (((x) > (y)) ? (x) : (y))
#define MIN(x, y) (((x) < (y)) ? (x) : (y))

#ifndef ALIGNMENT
#define ALIGNMENT(N)  __attribute__((aligned(N)))
#endif
#ifndef WORD_ALIGNED
#define WORD_ALIGNED  ALIGNMENT(4)
#endif
#ifndef DWORD_ALIGNED
#define DWORD_ALIGNED ALIGNMENT(8)
#endif

#ifndef NDEBUG
#define debug_printf printf
#else
static inline void debug_printf(const char* fmt, ...) { (void)fmt; }
#endif

/* Bitstream */
#ifndef N
#ifdef MAX_SIZE_JPEG_BITSTREAM
#define N (MAX_SIZE_JPEG_BITSTREAM)
#else
#define N (256)
#endif
#endif

struct JPEG_enc_stream {
    uint32_t bitstream[N];
    int numel;
    int bit_idx;
    int n_chans;
};

/** Encoder state. Must be DWORD_ALIGNED. */
typedef struct {
    void* dst;
    void* dst_start;
    struct JPEG_enc_stream stream;
    uint32_t word;
    int word_bits;
    int16_t prevDC_Y, prevDC_Cb, prevDC_Cr;
    uint16_t rows, cols, row_stride;
    enum Colorspace colorspace;
} jpeg_encoder_t;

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

/* Low-level (ASM on XCORE, C reference otherwise) */
extern int64_t vect_s16_dot(const int16_t b[], const int16_t c[], unsigned length);
extern void streaming_rgb2ycbcr(int8_t* out, const int8_t* in, int cols);
extern void streaming_rgb2ycbcr_fixed_point(int8_t* out, const int8_t* in, int cols);

/* Helpers */
static inline void mem_write(const void* data, size_t bytes, void** dst) {
    memcpy(*dst, data, bytes);
    *dst = (uint8_t*)*dst + bytes;
}

void changeEndianness16(uint16_t* val);
void init_jpeg(void** imageFile, uint16_t rows, uint16_t cols, uint16_t chans);
void finalize_jpeg(void** imageFile);

/* High-Level API */
void jpeg_start(jpeg_encoder_t* enc, void* dst, 
                uint16_t rows, uint16_t cols, uint16_t channels,
                enum Colorspace colorspace);
void jpeg_encode(jpeg_encoder_t* enc, const void* src);
size_t jpeg_finish(jpeg_encoder_t* enc);
