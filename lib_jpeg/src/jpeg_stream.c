// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <string.h>
#include <assert.h>
#include <stdlib.h>
#include <stdint.h>

#include "jpeg.h"
#include "jpeg_stream.h"

/**
 * @file jpeg_stream.c
 * @brief JPEG encoding functions: color conversion, DCT, quantization, Huffman encoding
 */

#if defined(__XS3A__)
#include <xs1.h>
#include <xclib.h>
#endif

/* Static workspaces: large stack buffers here corrupt the stack on vx4.
 * Not thread safe: concurrent encoders would share these buffers.
 * VPU_PAD: the vx4 rgb2ycbcr loads 32 bytes and stores 16 bytes per 15-byte step,
 * so it reads up to 17 bytes and writes 1 byte past the end of a row. */
#define VPU_PAD 32
static WORD_ALIGNED int8_t img_YCbCr_workspace[IN_ROWS * IN_COLS * IN_CHANS + VPU_PAD];
static WORD_ALIGNED int8_t row_workspace[IN_COLS * IN_CHANS + VPU_PAD];

// ============================================================================
// Color Space Conversion
// ============================================================================

// ============================================================================
// Block Extraction
// ============================================================================

static void Y_crop(int8_t data_unit[8][8], const int8_t* inBuf, int row_idx, int col_idx)
{
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            data_unit[row][col] = inBuf[(row + row_idx) * IN_COLS * IN_CHANS + (col + col_idx) * IN_CHANS];
        }
    }
}

static void chroma_downsample_420(int8_t Cr[8][8], int8_t Cb[8][8], const int8_t* inBuf, int col_idx)
{
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            int offset = (
                2 * row * IN_COLS * IN_CHANS + col_idx * IN_CHANS + 2 * col * IN_CHANS
            );
            Cr[row][col] = inBuf[offset + 2];
            Cb[row][col] = inBuf[offset + 1];
        }
    }
}



void block_quant_int16_mul(int16_t out[8][8], const int16_t in[8][8], const int32_t Q[8][8], int rshift)
{
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            out[row][col] = ((in[row][col] * Q[row][col]) + (1 << (rshift - 1))) >> rshift;
        }
    }
}

void block_zigzag(int16_t* out, const int16_t in[8][8], const uint8_t* Z)
{
    for (int i = 0; i < 64; i++)
    {
        out[i] = in[Z[i] >> 3][Z[i] & 7];
    }
}

/** Flip rightmost n bits: flip_bits(-4,3) = 0b...1100 -> 0b...1011 */
int flip_bits(int16_t x, int n)
{
    static const int mask[16] = {
        0x0000, 0x0001, 0x0003, 0x0007, 0x000F, 0x001F, 0x003F, 0x007F,
        0x00FF, 0x01FF, 0x03FF, 0x07FF, 0x0FFF, 0x1FFF, 0x3FFF, 0x7FFF
    };
    return x ^ mask[n];
}

/** Number of bits needed to represent |x| */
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

int bitsize(int16_t x)
{
    return 32 - clz(abs(x));
}

static inline size_t max(size_t x, size_t y) { return (((x) > (y)) ? (x) : (y)); }
static inline size_t min(size_t x, size_t y) { return (((x) < (y)) ? (x) : (y)); }

/** Move to the next bitstream word, never past the end of the buffer */
static inline void next_word(jpeg_encode_stream_t* s)
{
    assert(s->numel + 1 < JPEG_BITSTREAM_WORDS && "Bitstream overflow: increase JPEG_BITSTREAM_WORDS");
    if (s->numel + 1 < JPEG_BITSTREAM_WORDS) {
        s->numel++;
    }
    s->bit_idx = 8;
}

/** Push bytes from current_word into bitstream, handling 0xFF byte stuffing */
void update_bitstream(jpeg_encode_stream_t* s, uint32_t word, int word_bits, int stream_wlen)
{
    for (int j = max((word_bits / 8 - 1), 0); j >= 0; j--) {
        uint8_t byte = (uint8_t)(word >> (j * 8));

        if (s->bit_idx <= stream_wlen - 8) {
            s->bit_idx += min(word_bits, 8);
            s->bitstream[s->numel] |= (uint32_t)(byte << (s->bit_idx - 8));
        } else {
            next_word(s);
            s->bitstream[s->numel] |= (uint32_t)(byte << (s->bit_idx - 8));
        }

        // 0xFF byte stuffing: skip 8 bits (the 0x00 that follows)
        if (byte == 0xFF) {
            if (s->bit_idx <= stream_wlen - 8) {
                s->bit_idx += 8;
            } else {
                next_word(s);
            }
        }
    }
}

/** Encode a DC/AC coefficient: Huffman code + amplitude bits */
void add_element(jpeg_encode_stream_t* s,
    uint32_t* word, int* word_bits,
    int16_t amplitude, int16_t table_idx, int isDC,
    const uint16_t* dc_code, const int* dc_size,
    const uint16_t* ac_code, const int* ac_size)
{
    const int word_wlen = 32;
    const int stream_wlen = 32;

    // Get Huffman code from tables
    int code_len = isDC ? dc_size[table_idx] : ac_size[table_idx];
    uint16_t code = isDC ? dc_code[table_idx] : ac_code[table_idx];

    // Amplitude encoding
    int amp_len = bitsize(amplitude);
    uint16_t amp_val = (amplitude < 0)
        ? flip_bits(-amplitude, amp_len) & ((1 << amp_len) - 1)
        : amplitude;

    // Combine Huffman code and amplitude
    int combined_len = code_len + amp_len;
    uint32_t combined = (code << amp_len) | amp_val;

    int shift = word_wlen - combined_len - (*word_bits);

    if (shift >= 0) {
        *word = combined | ((*word) << combined_len);
        *word_bits += combined_len;
    } else {
        // Word is full - flush to bitstream
        *word = (combined >> -shift) | ((*word) << (word_wlen - *word_bits));
        *word_bits = word_wlen;

        update_bitstream(s, *word, *word_bits, stream_wlen);

        *word = ((1 << -shift) - 1) & combined;
        *word_bits = -shift;
    }
}

/** Encode one 8x8 block: DC differential + AC run-length encoding */
void block_enc(jpeg_encode_stream_t* s,
    uint32_t* word, int* word_bits, int16_t* prevDC,
    const int16_t* coeffs,
    const uint16_t* dc_code, const int* dc_size,
    const uint16_t* ac_code, const int* ac_size)
{
    // DC coefficient (differential)
    int16_t diffDC = coeffs[0] - *prevDC;
    *prevDC = coeffs[0];
    add_element(s, word, word_bits, diffDC, bitsize(diffDC), 1, dc_code, dc_size, ac_code, ac_size);

    // AC coefficients (run-length encoded)
    int zeros = 0;
    for (int i = 1; i <= 63; i++) {
        if (coeffs[i] == 0 && i != 63) {
            zeros++;
        } else if (coeffs[i] == 0 && i == 63) {
            // End of block
            add_element(s, word, word_bits, 0, 0, 0, dc_code, dc_size, ac_code, ac_size);
            zeros = 0;
        } else {
            // Non-zero AC
            int nbits = bitsize(coeffs[i]);
            int zrl_sets = zeros / 16;
            assert(zrl_sets <= 3);

            // Emit ZRL (16-zero run) symbols
            for (int j = 0; j < zrl_sets; j++) {
                add_element(s, word, word_bits, 0, 161, 0, dc_code, dc_size, ac_code, ac_size);
            }

            // Emit (run, value) pair
            int table_idx = (zeros - zrl_sets * 16) * 10 + nbits;
            add_element(s, word, word_bits, coeffs[i], table_idx, 0, dc_code, dc_size, ac_code, ac_size);
            zeros = 0;
        }
    }
}

/** Process one 8x8 block: DCT -> Quantize -> Zigzag -> Huffman encode */
static void process_block(
    jpeg_encode_stream_t* s, uint32_t* word, int* word_bits, int16_t* prevDC,
    int8_t data_unit[8][8],
    const int32_t Q_mul[8][8], int Q_rshift,
    const uint16_t* dc_code, const int* dc_size,
    const uint16_t* ac_code, const int* ac_size)
{
    WORD_ALIGNED int16_t dct[8][8];
    WORD_ALIGNED int16_t quant[8][8];
    WORD_ALIGNED int16_t zigzag[64];

    dct8x8_forward_16bit(&dct[0][0], &data_unit[0][0]);
    block_quant_int16_mul(quant, dct, Q_mul, Q_rshift);
    block_zigzag(zigzag, quant, zigzag_table);
    block_enc(s, word, word_bits, prevDC, zigzag, dc_code, dc_size, ac_code, ac_size);
}

void jpeg_encode_stream_subimage(jpeg_encode_stream_t* s,
    uint32_t* word, int* word_bits,
    int16_t* prevDC_Y, int16_t* prevDC_Cb, int16_t* prevDC_Cr,
    const int8_t* inBuf, uint16_t row_stride, const Colorspace in_cspace)
{
    WORD_ALIGNED int8_t Y1[8][8], Y2[8][8], Y3[8][8], Y4[8][8], Cb[8][8], Cr[8][8];
    int8_t* img_YCbCr = img_YCbCr_workspace;

    assert(IN_CHANS == 3);

    // Color space conversion
    if (in_cspace == RGB) {
        for (int row = 0; row < IN_ROWS; row++) {
            memcpy(row_workspace, &inBuf[row * row_stride], IN_COLS * IN_CHANS);
            jpeg_rgb2ycbcr(&img_YCbCr[row * IN_COLS * IN_CHANS], row_workspace, IN_COLS);
        }
    } else if (in_cspace == YCbCr) {
        // Copy each row respecting the source stride
        for (int row = 0; row < IN_ROWS; row++) {
            memcpy(&img_YCbCr[row * IN_COLS * IN_CHANS], &inBuf[row * row_stride], IN_COLS * IN_CHANS);
        }
    }

    // Process each 16x16 MCU: 4 Y blocks + 1 Cb + 1 Cr
    for (int col = 0; col < IN_COLS; col += 16) {
        // Extract 4 luminance blocks (2x2 pattern)
        Y_crop(Y1, img_YCbCr, 0, col);
        Y_crop(Y2, img_YCbCr, 0, col + 8);
        Y_crop(Y3, img_YCbCr, 8, col);
        Y_crop(Y4, img_YCbCr, 8, col + 8);

        // Extract chroma (4:2:0 downsampled)
        chroma_downsample_420(Cr, Cb, img_YCbCr, col);

        // Encode Y1, Y2, Y3, Y4 (luminance)
        process_block(s, word, word_bits, prevDC_Y, Y1, QL50_mul, QL50_rshift,
            luminance_dc_code_table, luminance_dc_size_table, luminance_ac_code_table, luminance_ac_size_table);
        process_block(s, word, word_bits, prevDC_Y, Y2, QL50_mul, QL50_rshift,
            luminance_dc_code_table, luminance_dc_size_table, luminance_ac_code_table, luminance_ac_size_table);
        process_block(s, word, word_bits, prevDC_Y, Y3, QL50_mul, QL50_rshift,
            luminance_dc_code_table, luminance_dc_size_table, luminance_ac_code_table, luminance_ac_size_table);
        process_block(s, word, word_bits, prevDC_Y, Y4, QL50_mul, QL50_rshift,
            luminance_dc_code_table, luminance_dc_size_table, luminance_ac_code_table, luminance_ac_size_table);

        // Encode Cb, Cr (chrominance)
        process_block(s, word, word_bits, prevDC_Cb, Cb, QC50_mul, QC50_rshift,
            chrominance_dc_code_table, chrominance_dc_size_table, chrominance_ac_code_table, chrominance_ac_size_table);
        process_block(s, word, word_bits, prevDC_Cr, Cr, QC50_mul, QC50_rshift,
            chrominance_dc_code_table, chrominance_dc_size_table, chrominance_ac_code_table, chrominance_ac_size_table);
    }
}

/** Flush remaining bits to bitstream with 1-bit padding to byte boundary */
void jpeg_encode_stream_flush_padding(jpeg_encode_stream_t* s, uint32_t* word, int* word_bits)
{
    // Pad to byte boundary with 1s
    if (*word_bits % 8 != 0) {
        int pad = 8 - *word_bits % 8;
        *word = ((1 << pad) - 1) | (*word << pad);
        *word_bits += pad;
    }

    // Flush remaining bytes
    if (*word_bits != 0) {
        if (s->bit_idx == 32) {
            s->numel++;
            s->bit_idx = 0;
        }
        update_bitstream(s, *word, *word_bits, 32);
    }

    *word = 0;
    *word_bits = 0;
}
