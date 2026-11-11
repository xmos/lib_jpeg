// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#pragma once

#include <stdint.h>

#include "jpeg.h"

/* ============================================================================
 * Color Space Conversion
 * ============================================================================ */

/** Swap two image channels in-place */
void streaming_swap_chans(int8_t* buf, int cols, int chans, int ch1, int ch2);

/** Convert grayscale to YCbCr (Y channel only) */
void streaming_gray2ycbcr(int8_t* out, const int8_t* in, int cols, int chans, Colorspace cspace);

/** Convert RGB to YCbCr (dispatches to xs3 / vx4 / reference implementation) */
void jpeg_rgb2ycbcr(int8_t* out, const int8_t* in, int cols);

/** Reference (floating point) RGB to YCbCr conversion */
void jpeg_rgb2ycbcr_ref(int8_t* out, const int8_t* in, int cols);

/** Fixed point (Q7) RGB to YCbCr conversion */
void jpeg_rgb2ycbcr_fixed_point(int8_t* out, const int8_t* in, int cols);

/* ============================================================================
 * DCT and Quantization
 * ============================================================================ */

void dct8x8_forward_16bit(int16_t* y, int8_t* x);

/** Quantize 8x8 block using multiplication and right-shift */
void block_quant_int16_mul(int16_t out[8][8], const int16_t in[8][8], const int32_t Q_mul[8][8], int rshift);

/** Reorder 8x8 block to 1x64 zigzag sequence */
void block_zigzag(int16_t* out, const int16_t in[8][8], const uint8_t* zigzag);

/* ============================================================================
 * Bitstream Encoding
 * ============================================================================ */

/** Flip rightmost n bits: flip_bits(-4,3) = 0b...1100 -> 0b...1011 */
int flip_bits(int16_t x, int n);

/** Number of bits needed to represent |x| */
int bitsize(int16_t x);

/** Append Huffman-coded element (runlength + amplitude) to bitstream */
void add_element(jpeg_encode_stream_t* s, uint32_t* word, int* word_bits,
    int16_t amplitude, int16_t table_idx, int isDC,
    const uint16_t* dc_code, const int* dc_size,
    const uint16_t* ac_code, const int* ac_size);

/** Encode DC and AC coefficients from zigzag-ordered block */
void block_enc(jpeg_encode_stream_t* s, uint32_t* word, int* word_bits,
    int16_t* prevDC, const int16_t* coeffs,
    const uint16_t* dc_code, const int* dc_size,
    const uint16_t* ac_code, const int* ac_size);

/* ============================================================================
 * JPEG Encoding Pipeline
 * ============================================================================ */

/** Encode 16 rows of image (4:2:0 subsampling): RGB->YCbCr, DCT, quant, Huffman */
void jpeg_encode_stream_subimage(jpeg_encode_stream_t* s,
    uint32_t* word, int* word_bits,
    int16_t* prevDC_Y, int16_t* prevDC_Cb, int16_t* prevDC_Cr,
    const int8_t* in, uint16_t row_stride, uint16_t chunk_cols, Colorspace cspace);

/** Flush remaining bits with 1-bit padding to byte boundary */
void jpeg_encode_stream_flush_padding(jpeg_encode_stream_t* s,
    uint32_t* word, int* word_bits);
