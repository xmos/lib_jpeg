// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#pragma once

/* Processing Configuration */
#ifndef IN_ROWS
#define IN_ROWS  16     ///< Chunk height (fixed for 4:2:0)
#endif
#ifndef IN_CHANS
#define IN_CHANS 3      ///< YCbCr channels
#endif

/* Buffer Sizing */
#ifndef JPEG_HEADER_SIZE
#define JPEG_HEADER_SIZE             620 ///< Buffer Sizing
#endif

/* Decoder sizing */
#ifndef JPEG_DECODE_WORK_SIZE
#define JPEG_DECODE_WORK_SIZE        3500
#endif
#ifndef JPEG_DECODE_OUTPUT_CHANS
#define JPEG_DECODE_OUTPUT_CHANS     3
#endif


#ifndef ALIGNMENT
#if defined(__xcore__)
#define ALIGNMENT(N)  __attribute__((aligned(N)))
#else
#define ALIGNMENT(N)
#endif
#endif

/**
 * 4-byte alignment attribute.
 */
#ifndef WORD_ALIGNED
#if defined(__xcore__)
#define WORD_ALIGNED  ALIGNMENT(4)
#else
#define WORD_ALIGNED
#endif
#endif

/**
 * 8-byte alignment attribute for encoder state.
 */
#ifndef DWORD_ALIGNED
#if defined(__xcore__)
#define DWORD_ALIGNED ALIGNMENT(8)
#else
#define DWORD_ALIGNED
#endif
#endif

/* Bitstream */
/* Encoder chunk width: chosen at run time per image (largest multiple of 16
 * that divides the width, up to JPEG_CHUNK_COLS_MAX). Fixed, not configurable:
 * it sizes the static work buffers and the bitstream. */
#define JPEG_CHUNK_COLS_MAX   192
/* Bitstream holds one compressed chunk, ~4:1: 16 rows * cols * 3 chans / 4 bytes / 4 */
#define JPEG_BITSTREAM_WORDS  (JPEG_CHUNK_COLS_MAX * 3)
