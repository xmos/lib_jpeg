// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file jpeg.c
 * @brief JPEG encoder constants and tables (ISO/IEC 10918-1)
 */
#include "jpeg.h"
#include "jpeg_stream.h"
#include <string.h>
#include <assert.h>

// ============================================================================
// Utilities
// ============================================================================

static inline size_t max(size_t x, size_t y) { return (((x) > (y)) ? (x) : (y)); }
static inline size_t min(size_t x, size_t y) { return (((x) < (y)) ? (x) : (y)); }

// ============================================================================
// Zig-zag scan order for 8x8 blocks
// ============================================================================

uint8_t zigzag_table[64] = {
     0,  1,  8, 16,  9,  2,  3, 10,
    17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34,
    27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36,
    29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46,
    53, 60, 61, 54, 47, 55, 62, 63
};

// ============================================================================
// DCT matrix (8x8, 16-bit fixed point, scaled by 2^15)
// C[k][n] = cos(pi*k*(2n+1)/16) * sqrt(2/8) * 32768, with k=0 row scaled by 1/sqrt(2)
// Padded to 16 columns for VPU alignment (extra 8 zeros unused)
// ============================================================================
WORD_ALIGNED const int16_t dct8_matrix_16bit_shift1[16] = {
    10, 10, 10, 10, 10, 10, 10, 10, 0, 0, 0, 0, 0, 0, 0, 0,
};

WORD_ALIGNED const int16_t dct8_matrix_16bit_shift2[16] = {
    20, 20, 20, 20, 20, 20, 20, 20, 0, 0, 0, 0, 0, 0, 0, 0,
};

WORD_ALIGNED int16_t dct8_matrix_16bit[8][16] = {
    { 11585,  11585,  11585,  11585,  11585,  11585,  11585,  11585,  0, 0, 0, 0, 0, 0, 0, 0},
    { 16069,  13623,   9102,   3196,  -3196,  -9102, -13623, -16069,  0, 0, 0, 0, 0, 0, 0, 0},
    { 15137,   6270,  -6270, -15137, -15137,  -6270,   6270,  15137,  0, 0, 0, 0, 0, 0, 0, 0},
    { 13623,  -3196, -16069,  -9102,   9102,  16069,   3196, -13623,  0, 0, 0, 0, 0, 0, 0, 0},
    { 11585, -11585, -11585,  11585,  11585, -11585, -11585,  11585,  0, 0, 0, 0, 0, 0, 0, 0},
    {  9102, -16069,   3196,  13623, -13623,  -3196,  16069,  -9102,  0, 0, 0, 0, 0, 0, 0, 0},
    {  6270, -15137,  15137,  -6270,  -6270,  15137, -15137,   6270,  0, 0, 0, 0, 0, 0, 0, 0},
    {  3196,  -9102,  13623, -16069,  16069, -13623,   9102,  -3196,  0, 0, 0, 0, 0, 0, 0, 0},
};

// ============================================================================
// Quantization Tables (50% quality)
// ============================================================================

WORD_ALIGNED uint8_t QL50[8][8] = {
    {16, 11, 10, 16,  24,  40,  51,  61},
    {12, 12, 14, 19,  26,  58,  60,  55},
    {14, 13, 16, 24,  40,  57,  69,  56},
    {14, 17, 22, 29,  51,  87,  80,  62},
    {18, 22, 37, 56,  68, 109, 103,  77},
    {24, 35, 55, 64,  81, 104, 113,  92},
    {49, 64, 78, 87, 103, 121, 120, 101},
    {72, 92, 95, 98, 112, 100, 103,  99}
};

WORD_ALIGNED int32_t QL50_mul[8][8] = {
    {32768, 47663, 52429, 32768, 21845, 13107, 10280, 8595},
    {43691, 43691, 37449, 27594, 20165,  9039,  8738, 9533},
    {37449, 40330, 32768, 21845, 13107,  9198,  7598, 9362},
    {37449, 30840, 23831, 18079, 10280,  6026,  6554, 8456},
    {29127, 23831, 14170,  9362,  7710,  4810,  5090, 6809},
    {21845, 14980,  9533,  8192,  6473,  5041,  4640, 5699},
    {10700,  8192,  6722,  6026,  5090,  4333,  4369, 5191},
    { 7282,  5699,  5519,  5350,  4681,  5243,  5090, 5296}
};
int QL50_rshift = 19;

WORD_ALIGNED uint8_t QC50[8][8] = {
    {17, 18, 24, 47, 99, 99, 99, 99},
    {18, 21, 26, 66, 99, 99, 99, 99},
    {24, 26, 56, 99, 99, 99, 99, 99},
    {47, 66, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99}
};

WORD_ALIGNED int32_t QC50_mul[8][8] = {
    {61681, 58254, 43691, 22310, 10592, 10592, 10592, 10592},
    {58254, 49932, 40330, 15888, 10592, 10592, 10592, 10592},
    {43691, 40330, 18725, 10592, 10592, 10592, 10592, 10592},
    {22310, 15888, 10592, 10592, 10592, 10592, 10592, 10592},
    {10592, 10592, 10592, 10592, 10592, 10592, 10592, 10592},
    {10592, 10592, 10592, 10592, 10592, 10592, 10592, 10592},
    {10592, 10592, 10592, 10592, 10592, 10592, 10592, 10592},
    {10592, 10592, 10592, 10592, 10592, 10592, 10592, 10592}
};
int QC50_rshift = 20;

// ============================================================================
// Huffman Code Tables (for runtime encoding)
// ============================================================================

uint16_t luminance_dc_code_table[12] = {
    0x0000, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006,
    0x000E, 0x001E, 0x003E, 0x007E, 0x00FE, 0x01FE
};
int luminance_dc_size_table[12] = {2, 3, 3, 3, 3, 3, 4, 5, 6, 7, 8, 9};

uint16_t chrominance_dc_code_table[12] = {
    0x0000, 0x0001, 0x0002, 0x0006, 0x000E, 0x001E,
    0x003E, 0x007E, 0x00FE, 0x01FE, 0x03FE, 0x07FE
};
int chrominance_dc_size_table[12] = {2, 2, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};

uint16_t luminance_ac_code_table[162] = {
    0x000A,
    0x0000, 0x0001, 0x0004, 0x000B, 0x001A, 0x0078, 0x00F8, 0x03F6, 0xFF82, 0xFF83,
    0x000C, 0x001B, 0x0079, 0x01F6, 0x07F6, 0xFF84, 0xFF85, 0xFF86, 0xFF87, 0xFF88,
    0x001C, 0x00F9, 0x03F7, 0x0FF4, 0xFF89, 0xFF8A, 0xFF8B, 0xFF8C, 0xFF8D, 0xFF8E,
    0x003A, 0x01F7, 0x0FF5, 0xFF8F, 0xFF90, 0xFF91, 0xFF92, 0xFF93, 0xFF94, 0xFF95,
    0x003B, 0x03F8, 0xFF96, 0xFF97, 0xFF98, 0xFF99, 0xFF9A, 0xFF9B, 0xFF9C, 0xFF9D,
    0x007A, 0x07F7, 0xFF9E, 0xFF9F, 0xFFA0, 0xFFA1, 0xFFA2, 0xFFA3, 0xFFA4, 0xFFA5,
    0x007B, 0x0FF6, 0xFFA6, 0xFFA7, 0xFFA8, 0xFFA9, 0xFFAA, 0xFFAB, 0xFFAC, 0xFFAD,
    0x00FA, 0x0FF7, 0xFFAE, 0xFFAF, 0xFFB0, 0xFFB1, 0xFFB2, 0xFFB3, 0xFFB4, 0xFFB5,
    0x01F8, 0x7FC0, 0xFFB6, 0xFFB7, 0xFFB8, 0xFFB9, 0xFFBA, 0xFFBB, 0xFFBC, 0xFFBD,
    0x01F9, 0xFFBE, 0xFFBF, 0xFFC0, 0xFFC1, 0xFFC2, 0xFFC3, 0xFFC4, 0xFFC5, 0xFFC6,
    0x01FA, 0xFFC7, 0xFFC8, 0xFFC9, 0xFFCA, 0xFFCB, 0xFFCC, 0xFFCD, 0xFFCE, 0xFFCF,
    0x03F9, 0xFFD0, 0xFFD1, 0xFFD2, 0xFFD3, 0xFFD4, 0xFFD5, 0xFFD6, 0xFFD7, 0xFFD8,
    0x03FA, 0xFFD9, 0xFFDA, 0xFFDB, 0xFFDC, 0xFFDD, 0xFFDE, 0xFFDF, 0xFFE0, 0xFFE1,
    0x07F8, 0xFFE2, 0xFFE3, 0xFFE4, 0xFFE5, 0xFFE6, 0xFFE7, 0xFFE8, 0xFFE9, 0xFFEA,
    0xFFEB, 0xFFEC, 0xFFED, 0xFFEE, 0xFFEF, 0xFFF0, 0xFFF1, 0xFFF2, 0xFFF3, 0xFFF4,
    0xFFF5, 0xFFF6, 0xFFF7, 0xFFF8, 0xFFF9, 0xFFFA, 0xFFFB, 0xFFFC, 0xFFFD, 0xFFFE,
    0x07F9
};

int luminance_ac_size_table[162] = {
    4,
    2, 2, 3, 4, 5, 7, 8, 10, 16, 16,
    4, 5, 7, 9, 11, 16, 16, 16, 16, 16,
    5, 8, 10, 12, 16, 16, 16, 16, 16, 16,
    6, 9, 12, 16, 16, 16, 16, 16, 16, 16,
    6, 10, 16, 16, 16, 16, 16, 16, 16, 16,
    7, 11, 16, 16, 16, 16, 16, 16, 16, 16,
    7, 12, 16, 16, 16, 16, 16, 16, 16, 16,
    8, 12, 16, 16, 16, 16, 16, 16, 16, 16,
    9, 15, 16, 16, 16, 16, 16, 16, 16, 16,
    9, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    9, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    10, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    10, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    11, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    11
};

uint16_t chrominance_ac_code_table[162] = {
    0x0000,
    0x0001, 0x0004, 0x000A, 0x0018, 0x0019, 0x0038, 0x0078, 0x01F4, 0x03F6, 0x0FF4,
    0x000B, 0x0039, 0x00F6, 0x01F5, 0x07F6, 0x0FF5, 0xFF88, 0xFF89, 0xFF8A, 0xFF8B,
    0x001A, 0x00F7, 0x03F7, 0x0FF6, 0x7FC2, 0xFF8C, 0xFF8D, 0xFF8E, 0xFF8F, 0xFF90,
    0x001B, 0x00F8, 0x03F8, 0x0FF7, 0xFF91, 0xFF92, 0xFF93, 0xFF94, 0xFF95, 0xFF96,
    0x003A, 0x01F6, 0xFF97, 0xFF98, 0xFF99, 0xFF9A, 0xFF9B, 0xFF9C, 0xFF9D, 0xFF9E,
    0x003B, 0x03F9, 0xFF9F, 0xFFA0, 0xFFA1, 0xFFA2, 0xFFA3, 0xFFA4, 0xFFA5, 0xFFA6,
    0x0079, 0x07F7, 0xFFA7, 0xFFA8, 0xFFA9, 0xFFAA, 0xFFAB, 0xFFAC, 0xFFAD, 0xFFAE,
    0x007A, 0x07F8, 0xFFAF, 0xFFB0, 0xFFB1, 0xFFB2, 0xFFB3, 0xFFB4, 0xFFB5, 0xFFB6,
    0x00F9, 0xFFB7, 0xFFB8, 0xFFB9, 0xFFBA, 0xFFBB, 0xFFBC, 0xFFBD, 0xFFBE, 0xFFBF,
    0x01F7, 0xFFC0, 0xFFC1, 0xFFC2, 0xFFC3, 0xFFC4, 0xFFC5, 0xFFC6, 0xFFC7, 0xFFC8,
    0x01F8, 0xFFC9, 0xFFCA, 0xFFCB, 0xFFCC, 0xFFCD, 0xFFCE, 0xFFCF, 0xFFD0, 0xFFD1,
    0x01F9, 0xFFD2, 0xFFD3, 0xFFD4, 0xFFD5, 0xFFD6, 0xFFD7, 0xFFD8, 0xFFD9, 0xFFDA,
    0x01FA, 0xFFDB, 0xFFDC, 0xFFDD, 0xFFDE, 0xFFDF, 0xFFE0, 0xFFE1, 0xFFE2, 0xFFE3,
    0x07F9, 0xFFE4, 0xFFE5, 0xFFE6, 0xFFE7, 0xFFE8, 0xFFE9, 0xFFEA, 0xFFEB, 0xFFEC,
    0x3FE0, 0xFFED, 0xFFEE, 0xFFEF, 0xFFF0, 0xFFF1, 0xFFF2, 0xFFF3, 0xFFF4, 0xFFF5,
    0x7FC3, 0xFFFE, 0xFFF7, 0xFFF8, 0xFFF9, 0xFFFA, 0xFFFB, 0xFFFC, 0xFFFD, 0xFFFE,
    0x03FA
};

int chrominance_ac_size_table[162] = {
    2,
    2, 3, 4, 5, 5, 6, 7, 9, 10, 12,
    4, 6, 8, 9, 11, 12, 16, 16, 16, 16,
    5, 8, 10, 12, 15, 16, 16, 16, 16, 16,
    5, 8, 10, 12, 16, 16, 16, 16, 16, 16,
    6, 9, 16, 16, 16, 16, 16, 16, 16, 16,
    6, 10, 16, 16, 16, 16, 16, 16, 16, 16,
    7, 11, 16, 16, 16, 16, 16, 16, 16, 16,
    7, 11, 16, 16, 16, 16, 16, 16, 16, 16,
    8, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    9, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    9, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    9, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    9, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    11, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    14, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    15, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    10
};

// ============================================================================
// Pre-computed JPEG Header Segments (zig-zag ordered for single writes)
// ============================================================================

// DQT luminance: SOI + DQT marker + zig-zag ordered QL50
const uint8_t jpeg_dqt_luminance[] = {
    // SOI + DQT header (7 bytes)
    0xFF, 0xD8,              // SOI
    0xFF, 0xDB,              // DQT marker
    0x00, 0x43,              // length = 67
    0x00,                    // table 0 (luminance)
    // QL50 in zig-zag order (64 bytes)
    16, 11, 12, 14, 12, 10, 16, 14,
    13, 14, 18, 17, 16, 19, 24, 40,
    26, 24, 22, 22, 24, 49, 35, 37,
    29, 40, 58, 51, 61, 60, 57, 51,
    56, 55, 64, 72, 92, 78, 64, 68,
    87, 69, 55, 56, 80, 109, 81, 87,
    95, 98, 103, 104, 103, 62, 77, 113,
    121, 112, 100, 120, 92, 101, 103, 99
};

// DQT chrominance: DQT marker + zig-zag ordered QC50
const uint8_t jpeg_dqt_chrominance[] = {
    // DQT header (5 bytes)
    0xFF, 0xDB,              // DQT marker
    0x00, 0x43,              // length = 67
    0x01,                    // table 1 (chrominance)
    // QC50 in zig-zag order (64 bytes)
    17, 18, 18, 24, 21, 24, 47, 26,
    26, 47, 99, 66, 56, 66, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99
};

// All fixed segments after SOF: sof_inf + DHT(4) + DRI + SOS
const uint8_t jpeg_fixed_tables[] = {
    // SOF component info (9 bytes)
    1, 0x22, 0,              // Y:  id=1, sampling=2x2, qtable=0
    2, 0x11, 1,              // Cb: id=2, sampling=1x1, qtable=1
    3, 0x11, 1,              // Cr: id=3, sampling=1x1, qtable=1
    // DHT DC luminance (33 bytes)
    0xFF, 0xC4, 0x00, 0x1F, 0x00,
    0x00, 0x01, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
    // DHT AC luminance (183 bytes)
    0xFF, 0xC4, 0x00, 0xB5, 0x10,
    0x00, 0x02, 0x01, 0x03, 0x03, 0x02, 0x04, 0x03, 0x05, 0x05, 0x04, 0x04, 0x00, 0x00, 0x01, 0x7D,
    0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07,
    0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0,
    0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28,
    0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
    0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69,
    0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
    0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
    0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5,
    0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2,
    0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
    0xF9, 0xFA,
    // DHT DC chrominance (33 bytes)
    0xFF, 0xC4, 0x00, 0x1F, 0x01,
    0x00, 0x03, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
    // DHT AC chrominance (183 bytes)
    0xFF, 0xC4, 0x00, 0xB5, 0x11,
    0x00, 0x02, 0x01, 0x02, 0x04, 0x04, 0x03, 0x04, 0x07, 0x05, 0x04, 0x04, 0x00, 0x01, 0x02, 0x77,
    0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71,
    0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0,
    0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26,
    0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
    0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68,
    0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
    0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5,
    0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3,
    0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA,
    0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
    0xF9, 0xFA,
    // DRI marker (6 bytes)
    0xFF, 0xDD,              // DRI marker
    0x00, 0x04,              // length
    0x00, 0x00,              // restart interval in MCUs, set at run time (chunk_cols / 16)
    // SOS (14 bytes)
    0xFF, 0xDA,              // SOS marker
    0x00, 0x0C,              // length = 12
    0x03,                    // 3 components
    0x01, 0x00,              // Y:  DC/AC table 0
    0x02, 0x11,              // Cb: DC/AC table 1
    0x03, 0x11,              // Cr: DC/AC table 1
    0x00, 0x3F, 0x00         // spectral: 0-63, successive: 0
};

const size_t jpeg_dqt_luminance_size   = sizeof(jpeg_dqt_luminance);
const size_t jpeg_dqt_chrominance_size = sizeof(jpeg_dqt_chrominance);
const size_t jpeg_fixed_tables_size    = sizeof(jpeg_fixed_tables);

// ============================================================================
// Utility Functions
// ============================================================================

/* Helpers */
static inline void mem_write(const void* data, size_t bytes, void** dst) {
    memcpy(*dst, data, bytes);
    *dst = (uint8_t*)*dst + bytes;
}

void changeEndianness16(uint16_t* val)
{
    *val = ((*val & 0x00FF) << 8) | ((*val >> 8) & 0x00FF);
}

static void write_sof(void** imageFile, uint16_t rows, uint16_t cols, uint16_t chans)
{
    const uint8_t sof[] = {
        0xFF, 0xC0, 0x00, 0x11, 0x08,
        (rows >> 8) & 0xFF, rows & 0xFF,
        (cols >> 8) & 0xFF, cols & 0xFF,
        chans
    };
    mem_write(sof, sizeof(sof), imageFile);
}

/* The restart interval is the last DRI byte, just before the 14-byte SOS segment */
#define FIXED_TABLES_DRI_FROM_END  (14 + 1)

void jpeg_encode_write_header(void** imageFile, uint16_t rows, uint16_t cols, uint16_t chans,
    uint8_t restart_interval)
{
    mem_write(jpeg_dqt_luminance, jpeg_dqt_luminance_size, imageFile);
    mem_write(jpeg_dqt_chrominance, jpeg_dqt_chrominance_size, imageFile);
    write_sof(imageFile, rows, cols, chans);
    mem_write(jpeg_fixed_tables, jpeg_fixed_tables_size, imageFile);
    ((uint8_t*)*imageFile)[-FIXED_TABLES_DRI_FROM_END] = restart_interval;
}

/* Largest multiple of 16 that divides cols and fits the work buffers */
static uint16_t pick_chunk_cols(uint16_t cols)
{
    for (uint16_t c = JPEG_CHUNK_COLS_MAX; c > 16; c -= 16) {
        if (cols % c == 0) return c;
    }
    return 16;
}

void jpeg_encode_write_footer(void** imageFile)
{
    const uint8_t eoi[] = { 0xFF, 0xD9 };
    mem_write(eoi, 2, imageFile);
}

// ============================================================================
// High-Level API
// ============================================================================

static void flush_bitstream(jpeg_encode_t* enc, uint16_t restart)
{
    jpeg_encode_stream_t* s = &enc->stream;

    // Write full words
    if (s->numel > 0) {
        mem_write(&s->bitstream[0], s->numel * 4, &enc->dst);
    }

    // Write remaining bytes from last word
    for (int i = 0; i < (s->bit_idx / 8); i++) {
        uint8_t byte = (s->bitstream[s->numel] >> (i * 8)) & 0xFF;
        mem_write(&byte, 1, &enc->dst);
    }

    // Write restart marker if provided
    if (restart != 0) {
        uint16_t rst = restart;
        changeEndianness16(&rst);
        mem_write(&rst, 2, &enc->dst);
    }

    // Reset stream
    memset(s->bitstream, 0, min(JPEG_BITSTREAM_WORDS * 4, s->numel * 4 + 8));
    s->bit_idx = 0;
    s->numel = 0;
}

void jpeg_encode_start(
    jpeg_encode_t* enc,
    void* dst,
    uint16_t rows,
    uint16_t cols,
    uint16_t channels,
    Colorspace colorspace)
{
    // Validate parameters
    assert(enc != NULL && "Encoder pointer is NULL");
    assert(dst != NULL && "Destination buffer is NULL");
    assert((rows % 16) == 0 && "Image height must be a multiple of 16");
    assert((cols % 16) == 0 && "Image width must be a multiple of 16");
    assert(channels == 3 && "Only 3-channel images supported");
    assert((colorspace == RGB || colorspace == YCbCr) && "Unsupported colorspace");

    // Store parameters
    enc->dst = dst;
    enc->dst_start = dst;
    enc->rows = rows;
    enc->cols = cols;
    enc->row_stride = cols * channels;
    enc->colorspace = colorspace;
    enc->chunk_cols = pick_chunk_cols(cols);

    // Reset encoding state
    enc->word = 0;
    enc->word_bits = 0;
    enc->prevDC_Y = 0;
    enc->prevDC_Cb = 0;
    enc->prevDC_Cr = 0;
    enc->row = 0;
    enc->restart_idx = 0;

    // Reset bitstream
    memset(&enc->stream.bitstream, 0, JPEG_BITSTREAM_WORDS * 4);
    enc->stream.bit_idx = 0;
    enc->stream.numel = 0;

    // Write JPEG header
    jpeg_encode_write_header(&enc->dst, rows, cols, IN_CHANS, enc->chunk_cols / 16);
}

/* Encode the next IN_ROWS (16) rows, output appended at enc->dst */
static void encode_strip(jpeg_encode_t* enc, const void* strip)
{
    assert(enc->row < enc->rows && "All rows already encoded");
    const int8_t* img = (const int8_t*)strip;
    const int is_last_row = (enc->row == enc->rows - IN_ROWS);

    for (int col = 0; col < enc->cols; col += enc->chunk_cols) {
        // Encode 16 x chunk_cols chunk
        jpeg_encode_stream_subimage(&enc->stream,
            &enc->word, &enc->word_bits,
            &enc->prevDC_Y, &enc->prevDC_Cb, &enc->prevDC_Cr,
            img + col * IN_CHANS,
            enc->row_stride, enc->chunk_cols, enc->colorspace);

        // Flush bitstream
        jpeg_encode_stream_flush_padding(&enc->stream,
            &enc->word, &enc->word_bits);

        // Determine restart marker (0 for last block)
        int is_last = is_last_row && (col == enc->cols - enc->chunk_cols);
        uint16_t restart = is_last ? 0 : (0xFFD0 | (enc->restart_idx++ % 8));

        if (!is_last) {
            enc->prevDC_Y = 0;
            enc->prevDC_Cb = 0;
            enc->prevDC_Cr = 0;
        }

        flush_bitstream(enc, restart);
    }
    enc->row += IN_ROWS;
}

void jpeg_encode(jpeg_encode_t* enc, const void* src)
{
    const int8_t* img = (const int8_t*)src;

    // Process image in 16-row strips
    for (int row = 0; row < enc->rows; row += IN_ROWS) {
        encode_strip(enc, img + row * enc->row_stride);
    }
}

size_t jpeg_encode_finish(jpeg_encode_t* enc)
{
    jpeg_encode_write_footer(&enc->dst);
    return (size_t)((uint8_t*)enc->dst - (uint8_t*)enc->dst_start);
}

// ============================================================================
// Streaming output API
// ============================================================================

/* Point the output at dst; the bytes written since are enc->dst - dst */
static void set_dst(jpeg_encode_t* enc, void* dst)
{
    assert(dst != NULL && "Destination buffer is NULL");
    enc->dst = dst;
    enc->dst_start = dst;
}

static size_t bytes_written(const jpeg_encode_t* enc)
{
    return (size_t)((uint8_t*)enc->dst - (uint8_t*)enc->dst_start);
}

size_t jpeg_encode_stream_start(
    jpeg_encode_t* enc,
    void* dst,
    uint16_t rows,
    uint16_t cols,
    uint16_t channels,
    Colorspace colorspace)
{
    jpeg_encode_start(enc, dst, rows, cols, channels, colorspace);
    return bytes_written(enc);
}

size_t jpeg_encode_stream_strip(jpeg_encode_t* enc, void* dst, const void* strip)
{
    set_dst(enc, dst);
    encode_strip(enc, strip);
    return bytes_written(enc);
}

size_t jpeg_encode_stream_finish(jpeg_encode_t* enc, void* dst)
{
    set_dst(enc, dst);
    jpeg_encode_write_footer(&enc->dst);
    return bytes_written(enc);
}
