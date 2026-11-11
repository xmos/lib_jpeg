// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <stdint.h>
#include "_utils.h" // Used in testing

#define clamp_int8(x) \
((x) > 127.0f ? 127.0f : ((x) < -128.0f ? -128.0f : (x)))

#define round_shift(x, r, s) \
(((x) >= 0) ? (((x) + (r)) >> (s)) : (((x) - (r)) >> (s)))

void jpeg_rgb2ycbcr_fixed_point(int8_t* out, const int8_t* in, int cols)
{
    // ITU-R BT.601 coefficients
    const int8_t weights_q7[3][3] = {
        {  38,  75,  15 },   // Y  : 0.299, 0.587, 0.114 -> *128
        { -22, -42,  64 },   // Cb : -0.169, -0.331, 0.500
        {  64, -54, -10 }    // Cr : 0.500, -0.419, -0.081
    };

    const int SHIFT = 7; // Q7
    const int32_t ROUND = 1 << (SHIFT - 1);

    for (int i = 0; i < cols; i++) {
        int32_t r = (int32_t)in[i * 3 + 0];
        int32_t g = (int32_t)in[i * 3 + 1];
        int32_t b = (int32_t)in[i * 3 + 2];

        int32_t acc_y  = (int32_t)weights_q7[0][0] * r + (int32_t)weights_q7[0][1] * g + (int32_t)weights_q7[0][2] * b;
        int32_t acc_cb = (int32_t)weights_q7[1][0] * r + (int32_t)weights_q7[1][1] * g + (int32_t)weights_q7[1][2] * b;
        int32_t acc_cr = (int32_t)weights_q7[2][0] * r + (int32_t)weights_q7[2][1] * g + (int32_t)weights_q7[2][2] * b;

        // Apply sign-aware rounding then shift back by Q7
        int32_t y = round_shift(acc_y, ROUND, SHIFT);
        int32_t cb = round_shift(acc_cb, ROUND, SHIFT);
        int32_t cr = round_shift(acc_cr, ROUND, SHIFT);

        // clamp to int8 using existing clamp_int8 macro (which expects floats)
        out[i * 3 + 0] = (int8_t)clamp_int8((float)y);
        out[i * 3 + 1] = (int8_t)clamp_int8((float)cb);
        out[i * 3 + 2] = (int8_t)clamp_int8((float)cr);
    }
}

void jpeg_rgb2ycbcr_ref(int8_t* out, const int8_t* in, int cols)
{
    // ITU-R BT.601 coefficients
    // Y  =  0.299*R + 0.587*G + 0.114*B
    // Cb = -0.169*R - 0.331*G + 0.500*B
    // Cr =  0.500*R - 0.419*G - 0.081*B

    const float weights[3][3] = {
        { 0.299f,  0.587f,  0.114f},   // Y
        {-0.169f, -0.331f,  0.500f},   // Cb
        { 0.500f, -0.419f, -0.081f}    // Cr
    };

    for (int i = 0; i < cols; i++) {
        // Input is signed (-128 to 127), convert to unsigned (0-255) for standard formula
        float r = (float)(in[i * 3 + 0] + 128);
        float g = (float)(in[i * 3 + 1] + 128);
        float b = (float)(in[i * 3 + 2] + 128);

        float y  = weights[0][0] * r + weights[0][1] * g + weights[0][2] * b;
        float cb = weights[1][0] * r + weights[1][1] * g + weights[1][2] * b;
        float cr = weights[2][0] * r + weights[2][1] * g + weights[2][2] * b;

        // Output as signed int8 (Y-128, Cb, Cr)
        out[i * 3 + 0] = (int8_t)clamp_int8(y - 128.0f);
        out[i * 3 + 1] = (int8_t)clamp_int8(cb);
        out[i * 3 + 2] = (int8_t)clamp_int8(cr);
    }
}

#if defined(__XS3A__)

extern void jpeg_rgb2ycbcr_xs3(int8_t* out, const int8_t* in, int cols);

#endif // defined(__XS3A__)

#if defined(__VX4B__)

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
void __jpeg_rgb2ycbcr_fixed_point(int8_t* out, const int8_t* in)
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
void jpeg_rgb2ycbcr_vx4(
    int8_t* out,
    const int8_t* in,
    int cols)
{
    for (unsigned i = 0; i < cols; i+=5) {
        __jpeg_rgb2ycbcr_fixed_point(out, in);
        out+=15;
        in+=15;
    }
}

#endif // defined(__VX4B__)

void jpeg_rgb2ycbcr(int8_t* out, const int8_t* in, int cols)
{
    #if defined(__XS3A__)
        jpeg_rgb2ycbcr_xs3(out, in, cols);
    #elif defined(__VX4B__)
        jpeg_rgb2ycbcr_vx4(out, in, cols);
    #else // referance
        jpeg_rgb2ycbcr_ref(out, in, cols);
    #endif
}