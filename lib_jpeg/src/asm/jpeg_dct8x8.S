// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#if defined(__XS3A__)

#define FUNCTION_NAME     dct8x8_stageA_xs3_asm
#define NSTACKWORDS       34

.text
.issue_mode dual
.global FUNCTION_NAME
.type FUNCTION_NAME,@function
.align 16
.cc_top FUNCTION_NAME.function,FUNCTION_NAME

#define STK_BUFF    (NSTACKWORDS - 32)
#define STK_LAST_ROW  (NSTACKWORDS - 4) // will point to last row of 16-bit buffered input matrix

#define y       r0
#define x       r1
#define mat     r2
#define _16     mat
#define buff    r3
#define count   r4
#define _32     r5

// Because a 16-bit DCT matrix is used and 8-bit inputs, the maximum accumulator value is
// 2^24, and we don't want to output anything larger than 2^14 (otherwise dct8x8_part2()
// could saturate the accumulators) so we down-shift the accumulators 10 bits.
.L_sat_vec: .short 10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10
vpu_vec_0x01:
  .word 0x01010101,0x01010101,0x01010101,0x01010101
  .word 0x01010101,0x01010101,0x01010101,0x01010101

FUNCTION_NAME:
  dualentsp NSTACKWORDS
  std r4, r5, sp[0]

////// Expand to 16-bits

  ldc r11, 0x200 // 8-bit mode
{ ldaw buff, sp[STK_BUFF]     ; vsetc r11                   }
  ldap r11, vpu_vec_0x01
{ ldc r11, 16                 ; vldc r11[0]                 }

{ ldc _32, 32                 ; vclrdr                      }
{ add count, x, r11           ; vlmacc x[0]                 }
{ add buff, buff, _32         ; vstr buff[0]                }

{                             ; vclrdr                      }
{ add count, count, r11       ; vlmacc count[0]             }
{ add buff, buff, _32         ; vstr buff[0]                }

{                             ; vclrdr                      }
{ add count, count, r11       ; vlmacc count[0]             }
{ add buff, buff, _32         ; vstr buff[0]                }

{                             ; vclrdr                      }
{                             ; vlmacc count[0]             }
{                             ; vstr buff[0]                }

////// Perform eight 8-point, 16-bit DCTs

// The trick here is that we'll transpose while computing the
// output. Instead of loading the row from x[] into vC[], we'll
// load a row from the DCT matrix, and each vlmaccr will apply
// to a different row of x[].
// Then when we saturate and store that in y[], we'll have
// what would have been the first COLUMN of output as the first
// ROW of output.

// The other catch is that the data needs to be masked to avoid
// including the wrong stuff in the accumulators. This is easily
// handled by just padding the matrix with 0's (then it will be
// the same size as the 32-bit DCT8 matrix).

// Finally, we'll compute two rows of output per loop iteration,
// since we have enough accumulators to do so.

// (also, we don't need the original x[] pointer anymore, so we'll
//  put something else in there)
#undef x
#define sat  r1

  ldc r11, 0x100 // 16-bit mode
{                             ; vsetc r11                   }
  ldap r11, .L_sat_vec
{ ldc count, 4                ; mov sat, r11                }
{ ldc _16, 16                 ; mov r11, mat                } // NOTE: _16 and mat are the same register!
.L_loop_top_A:
  { add r11, r11, _32           ; vclrdr                      }
  { ldaw buff, sp[STK_LAST_ROW] ; vldc r11[0]                 }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub r11, r11, _32           ; vlmaccr buff[0]             }
  { ldaw buff, sp[STK_LAST_ROW] ; vldc r11[0]                 }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub buff, buff, _16         ; vlmaccr buff[0]             }
  { sub count, count, 1         ; vlmaccr buff[0]             }
  { add r11, r11, _32           ; vlsat sat[0]                }
  { add r11, r11, _32           ; vstr y[0]                   }
  { add y, y, _32               ; bt count, .L_loop_top_A     }
.L_loop_bot_A:

  ldd r4, r5, sp[0]

{ ldc r0, 15                  ; vgetc r11                   }
{ zext r11, 5                 ;                             } // should zero extend actually be sign extend?
{ sub r0, r0, r11             ; retsp NSTACKWORDS           }


.cc_bottom FUNCTION_NAME.function
.set	FUNCTION_NAME.nstackwords,NSTACKWORDS
.globl	FUNCTION_NAME.nstackwords
.set	FUNCTION_NAME.maxcores,1
.globl	FUNCTION_NAME.maxcores
.set	FUNCTION_NAME.maxtimers,0
.globl	FUNCTION_NAME.maxtimers
.set	FUNCTION_NAME.maxchanends,0
.globl	FUNCTION_NAME.maxchanends
.Ltmp0_A:
	.size	FUNCTION_NAME, .Ltmp0_A-FUNCTION_NAME

#undef FUNCTION_NAME
#undef NSTACKWORDS
#undef STK_BUFF
#undef y
#undef x
#undef mat
#undef _16
#undef buff
#undef count
#undef _32
#undef sat


#define FUNCTION_NAME     dct8x8_stageB_xs3_asm
#define NSTACKWORDS       40

.text
.issue_mode dual
.global FUNCTION_NAME
.type FUNCTION_NAME,@function
.align 16
.cc_top FUNCTION_NAME.function,FUNCTION_NAME

#define STK_BUFF      (NSTACKWORDS - 32)

#define y       r0
#define x       r1
#define mat     r2
#define buff    r3
#define count   r4
#define _32     r5
#define _16     r6
#define sat     r7

.L_vpu_vec_0x0010:
.short 20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20

FUNCTION_NAME:
  dualentsp NSTACKWORDS
  std r4, r5, sp[0]
  std r6, r7, sp[1]

  ldc r11, 0x100 // 16-bit mode
{ ldc _16, 16                 ; vsetc r11                   }
  ldap r11, .L_vpu_vec_0x0010
{ mov sat, r11                ;                             }

////// Perform eight 8-point, 16-bit DCTs

{ ldc count, 4                ; ldc r11, 28                 }
// We need to traverse the rows of x[] backwards to get elements
// in the right output order.
  ldaw x, x[r11]
{ ldc _32, 32                 ;                             }

// Each loop handles 2 rows of the matrix, in the order: (1,0),(3,2),(5,4),(7,6)
// so that later matrix rows end up in higher accumulator indices, and thus higher memory
// when stored.
.L_loop_top_B:
  { add mat, mat, _32           ; vclrdr                      }
  { mov r11, x                  ; vldc mat[0]                 }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub mat, mat, _32           ; vlmaccr r11[0]              }
  { mov r11, x                  ; vldc mat[0]                 }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { sub r11, r11, _16           ; vlmaccr r11[0]              }
  { add mat, mat, _32           ; vlmaccr r11[0]              }
  { add mat, mat, _32           ; vlsat sat[0]                }
  { sub count, count, 1         ; vstr y[0]                   }
  { add y, y, _32               ; bt count, .L_loop_top_B     }
.L_loop_bot_B:

  ldd r4, r5, sp[0]
  ldd r6, r7, sp[1]

  retsp NSTACKWORDS


.cc_bottom FUNCTION_NAME.function
.set	FUNCTION_NAME.nstackwords,NSTACKWORDS
.globl	FUNCTION_NAME.nstackwords
.set	FUNCTION_NAME.maxcores,1
.globl	FUNCTION_NAME.maxcores
.set	FUNCTION_NAME.maxtimers,0
.globl	FUNCTION_NAME.maxtimers
.set	FUNCTION_NAME.maxchanends,0
.globl	FUNCTION_NAME.maxchanends
.Ltmp0_B:
	.size	FUNCTION_NAME, .Ltmp0_B-FUNCTION_NAME

#endif //defined(__XS3A__)

#if defined (__VX4B__)

#define FUNCTION_NAME dct8x8_stage_vx4_asm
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
