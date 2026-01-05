/*

void _demosaic_block_asm(
    int8_t out_rgb0[6], // Row 0: 2 pixels x 3 channels
    int8_t out_rgb1[6], // Row 1: 2 pixels x 3 channels
    const int8_t in_raw[32], // 4x4 block
    const int8_t f[12][32],
    const int16_t sats[16]
);

*/

#define FUNCTION_NAME _demosaic_block_asm

#if defined (__VX4A__) || defined (__VX4B__)

#define NSTACKWORDS  6
#define ROUND_UP(X, Y) (((X+Y-1)/Y)*Y)
#define NSTACK_BYTES  ROUND_UP(NSTACKWORDS*4, 16)

/*
x10 := out_rgb0
x11 := out_rgb1
x12 := in_raw
x13 := f
x14 := sats
...
x18 := constant 32
x19 := mask1
x20 := mask2 
*/


.p2align 1
.globl FUNCTION_NAME
.type FUNCTION_NAME,@function
FUNCTION_NAME:
    xm.entsp NSTACK_BYTES
    xm.stdsp x18, x19, 0*8
    xm.stdsp x20, x21, 1*8

    // set vpu and constants
    {li x18, 32; li x19, 0x3F}
    li x20, 0xFC0
    li x28, 0x200
    
    xm.vclrdr
    {xm.vsetc x28; srli x28, x28, 1}
    {xm.vldc x12; addi x11, x11, -6}
    
    // Do the 12 filters demosaic
    {xm.vlmaccr0 x13; add x13, x13, x18} // 0
    {xm.vlmaccr0 x13; add x13, x13, x18} // 1
    {xm.vlmaccr0 x13; add x13, x13, x18} // 2
    {xm.vlmaccr0 x13; add x13, x13, x18} // 3
    {xm.vlmaccr0 x13; add x13, x13, x18} // 4
    {xm.vlmaccr0 x13; add x13, x13, x18} // 5
    {xm.vlmaccr0 x13; add x13, x13, x18} // 6
    {xm.vlmaccr0 x13; add x13, x13, x18} // 7
    {xm.vlmaccr0 x13; add x13, x13, x18} // 8
    {xm.vlmaccr0 x13; add x13, x13, x18} // 9
    {xm.vlmaccr0 x13; add x13, x13, x18} // 10
    {xm.vlmaccr0 x13; add x13, x13, x18} // 11
    
    // saturate and store
    xm.vlsat x14
    xm.vsetc x28
    xm.vdepth8
    xm.vstrpv x10, x19
    xm.vstrpv x11, x20
    
    // restore regs
    xm.lddsp x18, x19, 0*8
    xm.lddsp x20, x21, 1*8
    xm.retsp NSTACK_BYTES

.size FUNCTION_NAME, . -FUNCTION_NAME
.resource_const FUNCTION_NAME, "stack_frame_bytes", NSTACK_BYTES
.resource_list_empty FUNCTION_NAME, "callees"
.resource_list_empty FUNCTION_NAME, "tail_callees"
.resource_list_empty FUNCTION_NAME, "parallel_callees"

#else
    #error "Unsupported architecture"
#endif
