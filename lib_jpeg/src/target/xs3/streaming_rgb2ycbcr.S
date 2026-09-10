// Copyright 2022-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
    
#if defined(__XS3A__)

.text
.issue_mode  dual

/*
  extern "C"
  void streaming_rgb2ycbcr(
      int8_t *outBuf,
      const int8_t *inBuf,
      const int in_cols);

*/

#define FUNC_NAME     streaming_rgb2ycbcr
#define NSTACKWORDS   16

#define TMP_VEC_A     NSTACKWORDS-10

#define out_buff      r0
#define in_buff       r1
#define cols          r2
#define tmp           r3
#define mode          r4
#define mask          r5
#define zero          r6
#define matrix        r7


.globl	FUNC_NAME
.type	FUNC_NAME,@function
.cc_top FUNC_NAME.function,FUNC_NAME

// The matrix components in Q1.15
#define Y_R     9798
#define Y_G    19235
#define Y_B     3736
#define CbR    -5538
#define CbG   -10846
#define CbB    16384
#define CrR    16384
#define CrG   -13730
#define CrB    -2654

.L_matrix:
.short  CrR,   0,   0, CrR,   0,   0, CrR,   0,   0, CrR,   0,   0 
.short  CbR, CrG,   0, CbR, CrG,   0, CbR, CrG,   0, CbR, CrG,   0 
.short  Y_R, CbG, CrB, Y_R, CbG, CrB, Y_R, CbG, CrB, Y_R, CbG, CrB 
.short    0, Y_G, CbB,   0, Y_G, CbB,   0, Y_G, CbB,   0, Y_G, CbB 
.short    0,   0, Y_B,   0,   0, Y_B,   0,   0, Y_B,   0,   0, Y_B 



#define WW  1
#define LL  7
#define QQ  0x7F80
#define PP  0x8080

.L_vect_ones_s8: .byte  WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW,WW, 0, 0, 0, 0
.L_vect_7:      .short LL,LL,LL,LL,LL,LL,LL,LL,LL,LL,LL,LL,LL,LL,LL,LL
.L_vect_zero:    .short 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
.L_vect_0x7F80:  .short QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ,QQ
.L_vect_0x80:    .short PP,PP,PP,PP,PP,PP,PP,PP,PP,PP,PP,PP,PP,PP,PP,PP

.align 16
FUNC_NAME:
  dualentsp NSTACKWORDS
  std r4, r5, sp[0]
  std r6, r7, sp[1]

  ldc r11, 0x200
{ mkmsk mask, 16              ; mov mode, r11               }
{ shr mask, mask, 4           ; vsetc r11                   }
{ ldap r11, .L_vect_zero      ; sub out_buff, out_buff, 0   }
{ ldc r11, 0                  ; mov zero, r11               }
{ ldap r11, .L_matrix         ; stw r11, sp[NSTACKWORDS-2]  }
{ mov matrix, r11             ;                             }
  .L_loop_top:
  { ldap r11, .L_vect_ones_s8   ; vclrdr                      }
  { shr r11, mode, 1            ; vldc r11[0]                 }
  { sub cols, cols, 4           ; vlmacc in_buff[0]           }
  { ldaw r11, sp[TMP_VEC_A]     ; vsetc r11                   }
  { ldc tmp, 12                 ; vstr r11[0]                 }
  { add in_buff, in_buff, tmp   ; vldc r11[0]                 }
  { ldc tmp, 24                 ; vclrdr                      }
  { add r11, matrix, tmp        ; vlmacc matrix[0]            }
  {                             ; vlmaccr zero[0]             }
  { add r11, r11, tmp           ; vlmacc r11[0]               }
  {                             ; vlmaccr zero[0]             }
  { add r11, r11, tmp           ; vlmacc r11[0]               }
  {                             ; vlmaccr zero[0]             }
  { add r11, r11, tmp           ; vlmacc r11[0]               }
  {                             ; vlmaccr zero[0]             }
  { ldap r11, .L_vect_7         ; vlmacc r11[0]               }
  { ldaw r11, sp[TMP_VEC_A]     ; vlsat r11[0]                }
  { add r11, r11, 4             ; vstr r11[0]                 }
  {                             ; vldr r11[0]                 }
  { ldap r11, .L_vect_0x7F80    ; vdepth8                     }
    vstrpv out_buff[0], mask
  { ldaw r11, sp[TMP_VEC_A+1]   ; vldr r11[0]                 }
  {                             ; vladd r11[0]                }
  {                             ; vdepth1                     }
  {                             ; vstr r11[0]                 }
  { ldap r11, .L_vect_0x80      ; ldw tmp, r11[0]             }
  { mov r11, mode               ; vldr r11[0]                 }
    vstrpv out_buff[0], tmp
  { ldc r11, 12                 ; vsetc r11                   }
  { add out_buff, out_buff, r11 ; bt cols, .L_loop_top        }

  .L_loop_bot:
  
.done:
  ldd r6, r7, sp[1]
  ldd r4, r5, sp[0]
  retsp NSTACKWORDS
    
	
	// RETURN_REG_HOLDER
	.cc_bottom FUNC_NAME.function
	.set	FUNC_NAME.nstackwords,NSTACKWORDS;     .globl	FUNC_NAME.nstackwords
	.set	FUNC_NAME.maxcores,1;                  .globl	FUNC_NAME.maxcores
	.set	FUNC_NAME.maxtimers,0;                 .globl	FUNC_NAME.maxtimers
	.set	FUNC_NAME.maxchanends,0;               .globl	FUNC_NAME.maxchanends
.Ltmp1:
	.size	FUNC_NAME, .Ltmp1-FUNC_NAME

#undef NSTACKWORDS


#endif
