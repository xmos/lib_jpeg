// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/*

void dct8x8_stage_ref_asm(
    int16_t* out, 
    const int16_t* in, 
    const int16_t matrix[8][16], 
    const int16_t vshifts[16]
);

*/

#if defined (__VX4B__)

#define FUNCTION_NAME dct8x8_stage_ref_asm
#define NSTACKWORDS  4
#define ROUND_UP(X, Y) (((X+Y-1)/Y)*Y)
#define NSTACK_BYTES  ROUND_UP(NSTACKWORDS*4, 16)

/*
x10 := out base (preserved)
x11 := in (advances by 16 each iteration)
x12 := matrix base
x13 := vshifts
---
x18 := matrix row pointer (sReg for VPU)
x19 := scatter pointer (sReg for VPU, advances by 7 for each vstrpv)
x28 := vsetc value / scratch
x29 := loop counter
x30 := -32 constant for matrix row decrement
x31 := row counter (0..7)

Masks for 16-bit elements:
MASK_0 = 0x0003, MASK_1 = 0x000C, MASK_2 = 0x0030, MASK_3 = 0x00C0
MASK_4 = 0x0300, MASK_5 = 0x0C00, MASK_6 = 0x3000, MASK_7 = 0xC000
*/

#define MASK_0 0x0003
#define MASK_1 0x000C
#define MASK_2 0x0030
#define MASK_3 0x00C0
#define MASK_4 0x0300
#define MASK_5 0x0C00
#define MASK_6 0x3000
#define MASK_7 0xC000

.section .text
.p2align 1
.globl FUNCTION_NAME
.type FUNCTION_NAME,@function
FUNCTION_NAME:
    xm.entsp NSTACK_BYTES
    
    // Save callee-saved registers
    xm.stdsp x18, x19, 0*8

    // prepare vpu for 16-bit mode
    li x28, 0x100
    xm.vsetc x28
    
    // loop counter
    li x29, 8
    
    // row counter (for scatter base offset)
    li x31, 0
    
    // constant for matrix row decrement (32 bytes = 16 int16)
    li x30, -32

.do_loop:
    // Reset matrix pointer to matrix[7][0]
    addi x18, x12, 0xe0
    
    // Clear and Load
    xm.vclrdr
    xm.vldc x11
    addi x11, x11, 16       // in += 8 int16
    
    // Maccs
    xm.vlmaccr0 x18
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18
    xm.vlmaccr1 x18
    
    xm.vlsat x13
    
    // Store 
    // p = out + row (in bytes: out + row*2)
    slli x28, x31, 1        // row * 2 (bytes)
    add x19, x10, x28       // p = out + row
    li x28, 3
    xm.vstrpv x19, x28
    addi x19, x19, 14
    slli x28, x28, 2
    xm.vstrpv x19, x28
    addi x19, x19, 14
    slli x28, x28, 2
    xm.vstrpv x19, x28
    addi x19, x19, 14
    slli x28, x28, 2
    xm.vstrpv x19, x28
    addi x19, x19, 14
    slli x28, x28, 2
    xm.vstrpv x19, x28
    addi x19, x19, 14
    slli x28, x28, 2
    xm.vstrpv x19, x28
    addi x19, x19, 14
    slli x28, x28, 2
    xm.vstrpv x19, x28
    addi x19, x19, 14
    slli x28, x28, 2
    xm.vstrpv x19, x28
    
    // Advance row counter
    addi x31, x31, 1
    
    addi x29, x29, -1
    bnez x29, .do_loop

    // Restore callee-saved registers
    xm.lddsp x18, x19, 0*8
    
    // done
    xm.retsp NSTACK_BYTES

.size FUNCTION_NAME, . -FUNCTION_NAME
.resource_const FUNCTION_NAME, "stack_frame_bytes", NSTACK_BYTES
.resource_list_empty FUNCTION_NAME, "callees"
.resource_list_empty FUNCTION_NAME, "tail_callees"
.resource_list_empty FUNCTION_NAME, "parallel_callees"

#endif
