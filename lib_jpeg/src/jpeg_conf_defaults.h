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
