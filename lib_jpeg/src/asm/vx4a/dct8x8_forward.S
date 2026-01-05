/*

void dct8x8_stage_ref_asm(
    int16_t* out, 
    const int16_t* in, 
    const int16_t matrix[8][16], 
    const int16_t vshifts[16]
);

*/

#define FUNCTION_NAME dct8x8_stage_ref_asm

#if defined (__VX4A__) || defined (__VX4B__)

#define NSTACKWORDS  4
#define ROUND_UP(X, Y) (((X+Y-1)/Y)*Y)
#define NSTACK_BYTES  ROUND_UP(NSTACKWORDS*4, 16)

/*
x10 := out (advances by 2 each iteration)
x11 := in (advances by 16 each iteration)
x12 := matrix base
x13 := vshifts
---
x18 := matrix row pointer (sReg for VPU)
x19 := tmp buffer address (sReg for VPU)
x28 := vsetc value
x29 := loop counter
x30 := -32 constant for row decrement
x31 := scratch for scatter
*/

.section .data, "aw", @progbits
.p2align 2
tmp:
    .fill 16, 2, 0   // 16 x int16_t = 32 bytes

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
    
    // load tmp buffer address
    la x19, tmp
    
    // loop counter
    li x29, 8
    
    // constant for matrix row decrement (32 bytes = 16 int16)
    li x30, -32

.do_loop:
    // Reset matrix pointer to matrix[7][0] each iteration
    addi x18, x12, 0xe0
    
    xm.vclrdr
    xm.vldc x11
    
    // vlmaccr0+vlmaccr1 for each row, decrement by 32 bytes after each pair
    xm.vlmaccr0 x18                         // row 7
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18                         // row 6
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18                         // row 5
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18                         // row 4
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18                         // row 3
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18                         // row 2
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18                         // row 1
    xm.vlmaccr1 x18
    add x18, x18, x30
    xm.vlmaccr0 x18                         // row 0
    xm.vlmaccr1 x18
    
    xm.vlsat x13
    xm.vstr x19
    
    // Scatter: out[row + k*8] = tmp[k] for k=0..7
    lh x31, 0(x19)
    sh x31, 0(x10)
    lh x31, 2(x19)
    sh x31, 16(x10)
    lh x31, 4(x19)
    sh x31, 32(x10)
    lh x31, 6(x19)
    sh x31, 48(x10)
    lh x31, 8(x19)
    sh x31, 64(x10)
    lh x31, 10(x19)
    sh x31, 80(x10)
    lh x31, 12(x19)
    sh x31, 96(x10)
    lh x31, 14(x19)
    sh x31, 112(x10)
    
    // Advance pointers
    addi x11, x11, 16       // in += 8 int16
    addi x10, x10, 2        // out += 1 int16
    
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

#else
    #error "Unsupported architecture"
#endif
