// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include "jpeg.h"

#include "tjpgd.h"

typedef struct {
    const uint8_t* jpeg_data;
    size_t jpeg_size;
    size_t jpeg_pos;
    uint8_t* rgb_out;
    size_t rgb_out_size;
    size_t output_stride;
} jpeg_decode_session_t;

static inline size_t MIN(size_t x, size_t y) { return (((x) < (y)) ? (x) : (y)); }

JD_FPTRGROUP("tjpgd_input") static size_t jpeg_decode_input(JDEC* jd, uint8_t* buff, size_t nbyte)
{
    jpeg_decode_session_t* session = (jpeg_decode_session_t*)jd->device;
    size_t remaining = session->jpeg_size - session->jpeg_pos;
    size_t nread = MIN(nbyte, remaining);

    if (buff != NULL) {
        memcpy(buff, session->jpeg_data + session->jpeg_pos, nread);
    }

    session->jpeg_pos += nread;
    return nread;
}

JD_FPTRGROUP("tjpgd_output") static int jpeg_decode_output(JDEC* jd, void* bitmap, JRECT* rect)
{
    jpeg_decode_session_t* session = (jpeg_decode_session_t*)jd->device;
    const uint8_t* src = (const uint8_t*)bitmap;
    uint16_t width = rect->right - rect->left + 1;
    uint16_t height = rect->bottom - rect->top + 1;
    size_t row_bytes = (size_t)width * JPEG_DECODE_OUTPUT_CHANS;

    for (uint16_t y = 0; y < height; y++) {
        size_t dst_offset = ((size_t)(rect->top + y) * session->output_stride) +
            ((size_t)rect->left * JPEG_DECODE_OUTPUT_CHANS);

        if (dst_offset + row_bytes > session->rgb_out_size) {
            return 0;
        }

        memcpy(session->rgb_out + dst_offset, src, row_bytes);
        src += row_bytes;
    }

    return 1;
}

static jpeg_decode_result_t map_jresult(JRESULT result)
{
    switch (result) {
    case JDR_OK:
        return JPEG_DECODE_OK;
    case JDR_INTR:
        return JPEG_DECODE_INTERRUPTED;
    case JDR_INP:
        return JPEG_DECODE_INPUT_ERROR;
    case JDR_MEM1:
        return JPEG_DECODE_WORK_BUFFER_TOO_SMALL;
    case JDR_MEM2:
        return JPEG_DECODE_STREAM_BUFFER_TOO_SMALL;
    case JDR_PAR:
        return JPEG_DECODE_PARAM_ERROR;
    case JDR_FMT1:
        return JPEG_DECODE_FORMAT_ERROR;
    case JDR_FMT2:
    case JDR_FMT3:
        return JPEG_DECODE_UNSUPPORTED;
    default:
        return JPEG_DECODE_ERROR;
    }
}

jpeg_decode_result_t jpeg_decode(
    const void* jpeg_data,
    size_t jpeg_size,
    void* rgb_out,
    size_t rgb_out_size,
    void* work,
    size_t work_size,
    uint8_t scale,
    jpeg_decode_info_t* info)
{
    if (jpeg_data == NULL || jpeg_size == 0 || rgb_out == NULL || work == NULL || info == NULL) {
        return JPEG_DECODE_PARAM_ERROR;
    }

    if (scale > 3) {
        return JPEG_DECODE_PARAM_ERROR;
    }

    memset(info, 0, sizeof(*info));

    jpeg_decode_session_t session = {
        .jpeg_data = (const uint8_t*)jpeg_data,
        .jpeg_size = jpeg_size,
        .jpeg_pos = 0,
        .rgb_out = (uint8_t*)rgb_out,
        .rgb_out_size = rgb_out_size,
        .output_stride = 0,
    };

    JDEC jd;
    JRESULT result = jd_prepare(&jd, jpeg_decode_input, work, work_size, &session);
    if (result != JDR_OK) {
        return map_jresult(result);
    }

    info->width = jd.width;
    info->height = jd.height;
    info->output_width = (uint16_t)(jd.width >> scale);
    info->output_height = (uint16_t)(jd.height >> scale);
    info->channels = JPEG_DECODE_OUTPUT_CHANS;
    info->output_size = JPEG_DECODE_OUTPUT_SIZE(info->output_width, info->output_height);

    if (rgb_out_size < info->output_size) {
        return JPEG_DECODE_OUTPUT_BUFFER_TOO_SMALL;
    }

    session.output_stride = (size_t)info->output_width * JPEG_DECODE_OUTPUT_CHANS;

    result = jd_decomp(&jd, jpeg_decode_output, scale);
    return map_jresult(result);
}
