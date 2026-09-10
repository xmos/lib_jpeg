// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
#include <stdint.h>

#if defined (__VX4B__)

static inline void vpu_prepare_8(void){
    asm volatile("li x28, 0x200" ::: "x28");   
    asm volatile("xm.vsetc x28" ::: "x28");
}
static inline void vpu_prepare_16(void){
    asm volatile("li x28, 0x100" ::: "x28");   
    asm volatile("xm.vsetc x28" ::: "x28");
}
static inline void vclrdr(void){
    asm volatile("xm.vclrdr"); 
}
static inline void vldc(const void* ptr){
    asm volatile("xm.vldc %0" :: "x" (ptr)); 
}
static inline void vldr(const void* ptr){
    asm volatile("xm.vldr %0" :: "x" (ptr));
}
static inline void vlmaccr0(const void* ptr){
    asm volatile("xm.vlmaccr0 %0" :: "x" (ptr));
}
static inline void vlmaccr1(const void* ptr){
    asm volatile("xm.vlmaccr1 %0" :: "x" (ptr));
}
static inline void vlmaccr01(const void* ptr){
    asm volatile("xm.vlmaccr0 %0" :: "x" (ptr));
    asm volatile("xm.vlmaccr1 %0" :: "x" (ptr));
}
static inline void vladd(const void* ptr){
    asm volatile("xm.vladd %0" :: "x" (ptr));
}
static inline void vlmul(const void* ptr){
    asm volatile("xm.vlmul0 %0" :: "x" (ptr));
}
static inline void vlsat(const int16_t shifts[16]){ 
    asm volatile("xm.vlsat %0" :: "x" (shifts));
}
// --------- store
static inline void vstrpv(void* ptr, unsigned mask){
    asm volatile("xm.vstrpv %0, %1" :: "x" (ptr), "x" (mask));
}
static inline void vstr(void* ptr){
    asm volatile("xm.vstr %0" :: "x" (ptr));
}
static inline void vstr16(int16_t* ptr){
    asm volatile("xm.vstr %0" :: "x" (ptr));
}
static inline void vdepth8(void){
    asm volatile("xm.vdepth8");
}
#elif defined (__XS3A__)

static inline void vpu_prepare_8(void){
    asm volatile("vclrdr");
    asm volatile("ldc r11, 0x200\n vsetc r11");
}
static inline void vpu_prepare_16(void){
    asm volatile("vclrdr");
    asm volatile("ldc r11, 0x100");
    asm volatile("vsetc r11");
}
static inline void vclrdr(void){
    asm volatile("vclrdr");
}
static inline void vsign(void){
    asm volatile("vsign");
}
static inline void vlmaccr(const void* ptr){
    asm volatile("vlmaccr %0[0]" :: "r" (ptr));
}
static inline void vldd(void* ptr){
    asm volatile("vldd %0[0]" :: "r" (ptr));
}
static inline void vldr(void* ptr){
    register int32_t *__ptr asm("r11") = (int32_t *)ptr;
    asm volatile("vldr %0[0]" :: "r" (__ptr));
}
static inline void vlmacc(void* ptr){
    asm volatile("vlmacc %0[0]" :: "r" (ptr));
}
static inline void vldc(const void* ptr){
    asm volatile("vldc %0[0]" :: "r" (ptr));
}
static inline void vladd(void* ptr){
    asm volatile("vladd %0[0]" :: "r" (ptr));
}
static inline void vlmul(void* ptr){
    asm volatile("vlmul %0[0]" :: "r" (ptr));
}
static inline void vlashr(void* ptr, int shift){
    asm volatile("vlashr %0[0], %1" :: "r" (ptr), "r" (shift));
}
static inline void vstrpv(void* ptr, unsigned mask){
    asm volatile("vstrpv %0[0], %1" :: "r" (ptr), "r" (mask));
}
static inline void vstr(void* ptr){
    asm volatile("vstr %0[0]" :: "r" (ptr));
}
static inline void vlsat(void* shift){
    asm volatile("vlsat %0[0]" :: "r" (shift));
}
static inline void vdepth8(void){
    asm volatile("vdepth8");
}
#else
#error "Not supported"
#endif
