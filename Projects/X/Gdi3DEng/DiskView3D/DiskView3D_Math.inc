; ==================================================================================================
; Title:      DiskView3D_Math.inc
; Author:     G. Friedrich
; Version:    See DiskView3D.asm
; Purpose:    Vectors and smooth steps.
; ==================================================================================================


.const
align 16
Mt16Abs         DWORD     4 dup(7FFFFFFFh)
Mt16Sign        DWORD     4 dup(80000000h)
r4MtHalf        REAL4     0.5
r4MtOne         REAL4     1.0
r4MtMinusOne    REAL4     -1.0
r4MtTwo         REAL4     2.0
r4MtThree       REAL4     3.0
r4MtTiny        REAL4     1.0e-6
r4MtRandom      REAL4     1.52587890625e-5              ;1/65536
MtUp            D3Vector  {0.0, 1.0, 0.0}
MtZero          D3Vector  {0.0, 0.0, 0.0}

.code
; --------------------------------------------------------------------------------------------------
; Macros:     VMad, VSub, VCopy, VDot, VCross, VNormal
; Purpose:    Calculate with D3Vectors in memory. The result must not be one of the operands of VCross.
; Note:       They change xmm0, xmm1 and xmm2 only. VDot returns the result in xmm0.

VMad macro Dst:req, VecA:req, VecB:req, Scale:req       ;;Dst = A + B*Scale
  movss xmm2, Scale
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, VecB.Axis
    mulss xmm0, xmm2
    addss xmm0, VecA.Axis
    movss Dst.Axis, xmm0
  endm
endm

VSub macro Dst:req, VecA:req, VecB:req                  ;;Dst = A - B
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, VecA.Axis
    subss xmm0, VecB.Axis
    movss Dst.Axis, xmm0
  endm
endm

VCopy macro Dst:req, Src:req
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, Src.Axis
    movss Dst.Axis, xmm0
  endm
endm

VDot macro VecA:req, VecB:req
  movss xmm0, VecA.r4X
  mulss xmm0, VecB.r4X
  movss xmm1, VecA.r4Y
  mulss xmm1, VecB.r4Y
  addss xmm0, xmm1
  movss xmm1, VecA.r4Z
  mulss xmm1, VecB.r4Z
  addss xmm0, xmm1
endm

VCrossPart macro Dst:req, A1:req, B1:req, A2:req, B2:req
  movss xmm0, A1
  mulss xmm0, B1
  movss xmm1, A2
  mulss xmm1, B2
  subss xmm0, xmm1
  movss Dst, xmm0
endm

VCross macro Dst:req, VecA:req, VecB:req                ;;y x z = x, z x x = y, x x y = z
  VCrossPart Dst.r4X, VecA.r4Y, VecB.r4Z, VecA.r4Z, VecB.r4Y
  VCrossPart Dst.r4Y, VecA.r4Z, VecB.r4X, VecA.r4X, VecB.r4Z
  VCrossPart Dst.r4Z, VecA.r4X, VecB.r4Y, VecA.r4Y, VecB.r4X
endm

VNormal macro Vec:req
  VDot Vec, Vec
  sqrtss xmm0, xmm0
  maxss xmm0, r4MtTiny
  movss xmm1, r4MtOne
  divss xmm1, xmm0
  for Axis, <r4X, r4Y, r4Z>
    movss xmm0, Vec.Axis
    mulss xmm0, xmm1
    movss Vec.Axis, xmm0
  endm
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  MtSmooth
; Purpose:    Smooth step between two limits.
; Arguments:  Arg1: Value.
;             Arg2: Lower limit, result 0.
;             Arg3: Upper limit, result 1.
; Return:     xmm0 = 0..1.

MtSmooth proc r4Value:REAL4, r4Low:REAL4, r4High:REAL4
  movss xmm0, r4Value
  subss xmm0, r4Low
  movss xmm1, r4High
  subss xmm1, r4Low
  divss xmm0, xmm1
  xorps xmm1, xmm1
  maxss xmm0, xmm1
  minss xmm0, r4MtOne
  movss xmm1, xmm0
  addss xmm1, xmm1
  movss xmm2, r4MtThree
  subss xmm2, xmm1
  mulss xmm2, xmm0
  mulss xmm0, xmm2
  ret
MtSmooth endp

; --------------------------------------------------------------------------------------------------
; Macro:      Toward
; Purpose:    Move a value toward a target: the difference decreases with Rate [1/s].
; Arguments:  Arg1: Value in memory.
;             Arg2: Target in memory.
;             Arg3: Rate.
;             Arg4: Time step in memory.
; Note:       Changes xmm0 and xmm1.

Toward macro Value:req, Target:req, Rate:req, Time:req
  movss xmm1, Time
  mulss xmm1, Rate
  minss xmm1, r4MtOne
  movss xmm0, Target
  subss xmm0, Value
  mulss xmm0, xmm1
  addss xmm0, Value
  movss Value, xmm0
endm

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
; Macro:      Clamp
; Purpose:    Limit xmm0. The limits are in memory.

Clamp macro Smallest:req, Largest:req
  maxss xmm0, Smallest
  minss xmm0, Largest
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
