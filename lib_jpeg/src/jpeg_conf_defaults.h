// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#pragma once

/* Processing Configuration */
#ifndef IN_ROWS
#define IN_ROWS  16     ///< Chunk height (fixed for 4:2:0)
#endif
#ifndef IN_COLS
#define IN_COLS  80     ///< Chunk width (multiple of 16)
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
#ifndef JPEG_BITSTREAM_WORDS
// One 80x16 chunk needs at most 608 words before 0xFF byte stuffing; 1024 leaves room for stuffing
#define JPEG_BITSTREAM_WORDS 1024  ///< Encoder bitstream buffer size in 32-bit words (flushed every chunk)
#endif
