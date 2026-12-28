; ==================================================================================================
; Title:      Pinball3D_Math.inc
; Author:     G. Friedrich
; Version:    See Pinball3D.asm
; Purpose:    Constants, random values and small calculations.
; ==================================================================================================


.const
align 16
Mt16Abs         DWORD     4 dup(7FFFFFFFh)
Mt16Sign        DWORD     4 dup(80000000h)
r4MtHalf        REAL4     0.5
r4MtOne         REAL4     1.0
r4MtTiny        REAL4     1.0e-6                        ;Protects from a division by zero
r4MtRandom      REAL4     1.52587890625e-5              ;1/65536

.code
; --------------------------------------------------------------------------------------------------
; Procedure:  MtRandom
; Purpose:    Random value.
; Arguments:  Arg1: -> DWORD, state of the generator.
;             Arg2: Smallest value.
;             Arg3: Largest value.
; Return:     xmm0 = value.

MtRandom proc pSeed:POINTER, r4From:REAL4, r4To:REAL4
  ?mov ecx, pSeed
  imul eax, DWORD ptr [xcx], 214013                     ;Linear congruential generator, constants of the C runtime library
  add eax, 2531011
  mov DWORD ptr [xcx], eax
  shr eax, 16
  cvtsi2ss xmm0, eax
  mulss xmm0, r4MtRandom
  movss xmm1, r4To
  subss xmm1, r4From
  mulss xmm0, xmm1
  addss xmm0, r4From
  ret
MtRandom endp

; --------------------------------------------------------------------------------------------------
; Macro:      CountDown
; Purpose:    Reduce a value by the time, not below zero.
; Note:       Changes xmm0 and xmm1.

CountDown macro Value:req, Time:req
  movss xmm0, Value
  subss xmm0, Time
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  movss Value, xmm0
endm

; --------------------------------------------------------------------------------------------------
; Macro:      SinCos
; Purpose:    Sine and cosine of an angle [rad].

SinCos macro Angle:req, Sine:req, Cosine:req
  fld Angle
  fsincos
  fstp Cosine
  fstp Sine
endm
