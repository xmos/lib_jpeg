// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <stdint.h>

#if defined(__VX4B__)

#include "_utils.h"

#define FILT_SAT (7 - 8)
#define FILT_SIZE (32+3+32) // enough space for two vpus plus filters (64)

const int8_t rgb_ycbcr_y[FILT_SIZE] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    38,75,15,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
};
const int8_t rgb_ycbcr_cb[FILT_SIZE] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    -22,-42,64,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
};
const int8_t rgb_ycbcr_cr[FILT_SIZE] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    64,-54,-10,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
};

const int16_t shifts[16] = {
    FILT_SAT,FILT_SAT,FILT_SAT,FILT_SAT,
    FILT_SAT,FILT_SAT,FILT_SAT,FILT_SAT,
    FILT_SAT,FILT_SAT,FILT_SAT,FILT_SAT,
    FILT_SAT,FILT_SAT,FILT_SAT,FILT_SAT
};

static
void __streaming_rgb2ycbcr_fixed_point(int8_t* out, const int8_t* in)
{
    int n = -15;
    vclrdr();
    vpu_prepare_8();
    vldc((void*)&in[0]);

    n += 3; //4
    vlmaccr0(&rgb_ycbcr_cr[32 + n]);
    vlmaccr0(&rgb_ycbcr_cb[32 + n]);
    vlmaccr0(&rgb_ycbcr_y[32 + n]);
    n += 3; //3
    vlmaccr0(&rgb_ycbcr_cr[32 + n]);
    vlmaccr0(&rgb_ycbcr_cb[32 + n]);
    vlmaccr0(&rgb_ycbcr_y[32 + n]);
    n += 3; //2
    vlmaccr0(&rgb_ycbcr_cr[32 + n]);
    vlmaccr0(&rgb_ycbcr_cb[32 + n]);
    vlmaccr0(&rgb_ycbcr_y[32 + n]);
    n += 3; //1
    vlmaccr0(&rgb_ycbcr_cr[32 + n]);
    vlmaccr0(&rgb_ycbcr_cb[32 + n]);
    vlmaccr0(&rgb_ycbcr_y[32 + n]);
    n += 3; //0
    vlmaccr0(&rgb_ycbcr_cr[32 + n]);
    vlmaccr0(&rgb_ycbcr_cb[32 + n]);
    vlmaccr0(&rgb_ycbcr_y[32 + n]);

    vlsat(shifts);
    vpu_prepare_16();
    vdepth8();
    vstrpv((void*)&out[0], 0xFFFF); 
}

static inline
void streaming_rgb2ycbcr_vx4(
    int8_t* out, 
    const int8_t* in, 
    int cols)
{
    for (unsigned i = 0; i < cols; i+=5) {
        __streaming_rgb2ycbcr_fixed_point(out, in);
        out+=15;
        in+=15;
    }
}

void streaming_rgb2ycbcr(int8_t* out, const int8_t* in, int cols){
    streaming_rgb2ycbcr_vx4(out, in, cols);
}

#endif // defined(__VX4B__)
