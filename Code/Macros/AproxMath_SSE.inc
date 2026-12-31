; ==================================================================================================
; Title:      AproxMath_SSE.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of fast approximations of mathematical functions with SSE.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             See AproxMath.inc for an overview.
;             Only SSE instructions are used, no SSE2, MMX or FPU. SSE has no integer operations, so
;             the exponential and logarithmic functions need an auxiliary variable.
; ==================================================================================================


ifndef AproxT_One
%   include &MacPath&AproxMath.inc                      ;Constants and basic macros
endif

; ==================================================================================================
;    Internal macros
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      $$aGather_SSE
; Purpose:    Load 4 values one by one. This is faster than waiting for the write buffer.
; Arguments:  Arg1: ps or ss.
;             Arg2: Destination register number.
;             Arg3: Auxiliary register number, only used with ps.
;             Arg4: Variable.

$$aGather_SSE macro Sfx:req, Dst:req, Aux:req, Mem:req
  movss xmm&Dst, REAL4 ptr Mem
  ifidn <Sfx>, <ps>
    movss xmm&Aux, REAL4 ptr Mem[4]
    unpcklps xmm&Dst, xmm&Aux
    movss xmm&Aux, REAL4 ptr Mem[8]
    movlhps xmm&Dst, xmm&Aux                            ;;0 1 2 -
    movss xmm&Aux, REAL4 ptr Mem[12]
    shufps xmm&Aux, xmm&Dst, 11100000b                  ;;3 3 2 -
    shufps xmm&Dst, xmm&Aux, 00100100b                  ;;0 1 2 3
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aShift_SSE
; Purpose:    Shift the bits of 1 or 4 values. SSE has no instruction for that.
; Arguments:  Arg1: ps or ss.
;             Arg2: shl or shr.
;             Arg3: Variable.

$$aShift_SSE macro Sfx:req, Op:req, Mem:req
  Op DWORD ptr Mem, 23
  ifidn <Sfx>, <ps>
    Op DWORD ptr Mem[4], 23
    Op DWORD ptr Mem[8], 23
    Op DWORD ptr Mem[12], 23
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aStore_SSE
; Purpose:    Store 1 or 4 values.
; Arguments:  Arg1: ps or ss.
;             Arg2: Variable.
;             Arg3: Source register number.

$$aStore_SSE macro Sfx:req, Mem:req, Src:req
  ifidn <Sfx>, <ps>
    movups XMMWORD ptr Mem, xmm&Src
  else
    movss REAL4 ptr Mem, xmm&Src
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aSin_SSE
; Purpose:    Sine.
; Arguments:  Arg1: ps or ss.

$$aSin_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req
  movaps xmm&A1, xmm&R
  $$aC mul, Sfx, A1, InvPi
  $$aC add, Sfx, A1, Round                              ;;The low bits are n = round(x/pi)
  movaps xmm&A2, xmm&A1
  $$aC sub, Sfx, A2, Round                              ;;n
  $$aC and, ps, A1, Bit0Mask
  $$aC cmpneq, Sfx, A1, TwoP23
  $$aC and, ps, A1, SignMask                            ;;Odd n: other sign
  $$aReduce Sfx, R, A2, A3, Pi                          ;;-pi/2 .. pi/2
  xorps xmm&R, xmm&A1
  movaps xmm&A1, xmm&R
  $$aV mul, Sfx, A1, R                                  ;;x^2
  $$aPoly Sfx, A2, A1, Sin, 4
  $$aV mul, Sfx, A2, A1
  $$aV mul, Sfx, A2, R
  $$aV add, Sfx, R, A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aCos_SSE
; Purpose:    Cosine.
; Arguments:  Arg1: ps or ss.

$$aCos_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req
  movaps xmm&A1, xmm&R
  $$aC mul, Sfx, A1, InvPi
  $$aC sub, Sfx, A1, Half
  $$aC add, Sfx, A1, Round                              ;;The low bits are n = round(x/pi - 1/2)
  movaps xmm&A2, xmm&A1
  $$aC sub, Sfx, A2, Round                              ;;n
  $$aC and, ps, A1, Bit0Mask
  $$aC cmpeq, Sfx, A1, TwoP23
  $$aC add, Sfx, A2, Half
  $$aC and, ps, A1, SignMask                            ;;Even n: other sign
  $$aReduce Sfx, R, A2, A3, Pi                          ;;x - (n + 1/2)*pi
  xorps xmm&R, xmm&A1
  movaps xmm&A1, xmm&R
  $$aV mul, Sfx, A1, R                                  ;;x^2
  $$aPoly Sfx, A2, A1, Sin, 4
  $$aV mul, Sfx, A2, A1
  $$aV mul, Sfx, A2, R
  $$aV add, Sfx, R, A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aSinCosCore_SSE
; Purpose:    Sine and cosine without the signs. A1 contains n, A3 = mask of odd n.
; Arguments:  Arg1: ps or ss.

$$aSinCosCore_SSE macro Sfx:req, R:req, C:req, A1:req, A2:req, A3:req
  movaps xmm&A1, xmm&R
  $$aC mul, Sfx, A1, TwoInvPi
  $$aC add, Sfx, A1, Round                              ;;The low bits are n = round(x/(pi/2))
  movaps xmm&A2, xmm&A1
  $$aC sub, Sfx, A2, Round                              ;;n
  $$aReduce Sfx, R, A2, A3, HalfPi                      ;;-pi/4 .. pi/4
  movaps xmm&A2, xmm&R
  $$aV mul, Sfx, A2, R                                  ;;x^2
  $$aPoly Sfx, C, A2, CosQ, 3
  $$aV mul, Sfx, C, A2
  $$aC sub, Sfx, C, Half
  $$aV mul, Sfx, C, A2
  $$aC add, Sfx, C, One
  $$aPoly Sfx, A3, A2, SinQ, 3
  $$aV mul, Sfx, A3, A2
  $$aV mul, Sfx, A3, R
  $$aV add, Sfx, R, A3
  movaps xmm&A3, xmm&A1                                 ;;Odd n: exchange sine and cosine
  $$aC and, ps, A3, Bit0Mask
  $$aC cmpneq, Sfx, A3, TwoP23
  movaps xmm&A2, xmm&R
  xorps xmm&A2, xmm&C
  andps xmm&A2, xmm&A3
  xorps xmm&R, xmm&A2
  xorps xmm&C, xmm&A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aSinCos_SSE
; Purpose:    Sine and cosine.
; Arguments:  Arg1: ps or ss.

$$aSinCos_SSE macro Sfx:req, R:req, C:req, A1:req, A2:req, A3:req
  $$aSinCosCore_SSE Sfx, R, C, A1, A2, A3
  $$aC and, ps, A1, Bit1Mask                            ;;Sign of the sine: bit 1 of n
  $$aC cmpneq, Sfx, A1, TwoP23
  xorps xmm&A3, xmm&A1                                  ;;Sign of the cosine: bit 1 xor bit 0
  $$aC and, ps, A1, SignMask
  $$aC and, ps, A3, SignMask
  xorps xmm&R, xmm&A1
  xorps xmm&C, xmm&A3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aTan_SSE
; Purpose:    Tangent.
; Arguments:  Arg1: ps or ss.

$$aTan_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  $$aSinCosCore_SSE Sfx, R, A4, A1, A2, A3
  $$aC and, ps, A3, SignMask                            ;;Odd n: -cos/sin
  $$aV div, Sfx, R, A4
  xorps xmm&R, xmm&A3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcTan_SSE
; Purpose:    Arc tangent.
; Arguments:  Arg1: ps or ss.

$$aArcTan_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  movaps xmm&A1, xmm&R
  $$aC and, ps, A1, SignMask
  xorps xmm&R, xmm&A1                                   ;;|x|
  $$aLoad Sfx, A2, One
  $$aV cmplt, Sfx, A2, R                                ;;Mask: |x| > 1
  movaps xmm&A3, xmm&R
  andps xmm&A3, xmm&A2
  movaps xmm&A4, xmm&A2
  $$aC andn, ps, A4, One
  orps xmm&A3, xmm&A4                                   ;;Denominator: |x| or 1
  movaps xmm&A4, xmm&A2
  andnps xmm&A4, xmm&R
  movaps xmm&R, xmm&A2
  $$aC and, ps, R, MinusOne
  orps xmm&R, xmm&A4                                    ;;Numerator: -1 or |x|
  $$aV div, Sfx, R, A3
  movaps xmm&A3, xmm&R
  $$aV mul, Sfx, A3, R
  $$aPoly Sfx, A4, A3, Atn, 8
  $$aV mul, Sfx, A4, A3
  $$aV mul, Sfx, A4, R
  $$aV add, Sfx, R, A4
  $$aC and, ps, A2, HalfPi
  $$aV add, Sfx, R, A2
  xorps xmm&R, xmm&A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcTan2_SSE
; Purpose:    Arc tangent of y/x in all 4 quadrants.
; Arguments:  Arg1: ps or ss.

$$aArcTan2_SSE macro Sfx:req, Y:req, X:req, A1:req, A2:req, A3:req, A4:req
  movaps xmm&A1, xmm&Y
  movaps xmm&A2, xmm&X
  $$aC and, ps, A1, AbsMask                             ;;|y|
  $$aC and, ps, A2, AbsMask                             ;;|x|
  movaps xmm&A3, xmm&A2
  $$aV cmplt, Sfx, A3, A1                               ;;Mask: |y| > |x|
  movaps xmm&A4, xmm&A1
  $$aV min, Sfx, A4, A2
  $$aV max, Sfx, A1, A2
  $$aC max, Sfx, A1, MinNorm                            ;;No division by 0
  $$aV div, Sfx, A4, A1                                 ;;0 .. 1
  movaps xmm&A1, xmm&A4
  $$aV mul, Sfx, A1, A4
  $$aPoly Sfx, A2, A1, Atn, 8
  $$aV mul, Sfx, A2, A1
  $$aV mul, Sfx, A2, A4
  $$aV add, Sfx, A4, A2
  movaps xmm&A1, xmm&A3                                 ;;|y| > |x|: pi/2 - angle
  $$aC and, ps, A1, SignMask
  xorps xmm&A4, xmm&A1
  $$aC and, ps, A3, HalfPi
  $$aV add, Sfx, A4, A3
  movaps xmm&A1, xmm&X                                  ;;x < 0: pi - angle
  $$aC and, ps, A1, SignMask
  $$aC or, ps, A1, One                                  ;;Also -0 becomes negative
  $$aC cmplt, Sfx, A1, Zero
  movaps xmm&A2, xmm&A1
  $$aC and, ps, A2, SignMask
  xorps xmm&A4, xmm&A2
  $$aC and, ps, A1, Pi
  $$aV add, Sfx, A4, A1
  $$aC and, ps, Y, SignMask                             ;;Sign of y
  xorps xmm&Y, xmm&A4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcCore_SSE
; Purpose:    asin(|x|) if |x| <= 1/2, otherwise acos(|x|). A1 = sign of x, A2 = mask of |x| > 1/2.
; Arguments:  Arg1: ps or ss.

$$aArcCore_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  movaps xmm&A1, xmm&R
  $$aC and, ps, A1, SignMask                            ;;Sign of x
  xorps xmm&R, xmm&A1                                   ;;|x|
  $$aLoad Sfx, A2, Half
  $$aV cmplt, Sfx, A2, R                                ;;Mask: |x| > 1/2
  $$aLoad Sfx, A4, One
  $$aV sub, Sfx, A4, R
  $$aC mul, Sfx, A4, Half
  $$aV sqrt, Sfx, A4, A4                                ;;sqrt((1 - |x|)/2)
  xorps xmm&A4, xmm&R
  andps xmm&A4, xmm&A2
  xorps xmm&R, xmm&A4
  movaps xmm&A3, xmm&R
  $$aV mul, Sfx, A3, R
  $$aPoly Sfx, A4, A3, Asn, 5
  $$aV mul, Sfx, A4, A3
  $$aV mul, Sfx, A4, R
  $$aV add, Sfx, R, A4
  movaps xmm&A4, xmm&A2
  andps xmm&A4, xmm&R
  $$aV add, Sfx, R, A4                                  ;;asin(|x|) or acos(|x|)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcSin_SSE
; Purpose:    Arc sine.
; Arguments:  Arg1: ps or ss.

$$aArcSin_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  $$aArcCore_SSE Sfx, R, A1, A2, A3, A4
  movaps xmm&A3, xmm&A2                                 ;;|x| > 1/2: pi/2 - acos(|x|)
  $$aC and, ps, A3, SignMask
  xorps xmm&R, xmm&A3
  $$aC and, ps, A2, HalfPi
  $$aV add, Sfx, R, A2
  xorps xmm&R, xmm&A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcCos_SSE
; Purpose:    Arc cosine.
; Arguments:  Arg1: ps or ss.

$$aArcCos_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  $$aArcCore_SSE Sfx, R, A1, A2, A3, A4
  movaps xmm&A3, xmm&A1                                 ;;|x| > 1/2: acos(|x|) or pi - acos(|x|)
  $$aC or, ps, A3, One
  $$aC cmplt, Sfx, A3, Zero
  $$aC and, ps, A3, Pi
  andps xmm&A3, xmm&A2
  movaps xmm&A4, xmm&A2                                 ;;Otherwise: pi/2 - asin(x)
  $$aC andn, ps, A4, HalfPi
  orps xmm&A3, xmm&A4
  $$aC andn, ps, A2, SignMask
  xorps xmm&A2, xmm&A1
  xorps xmm&R, xmm&A2
  $$aV add, Sfx, R, A3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aExpN_SSE
; Purpose:    e^x.
; Arguments:  Arg1: ps or ss.

$$aExpN_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, Mem:req
  $$aLoad Sfx, A1, ExpHi
  $$aV min, Sfx, A1, R                                  ;;This order keeps a NaN
  $$aLoad Sfx, R, ExpLo
  $$aV max, Sfx, R, A1
  movaps xmm&A1, xmm&R
  $$aC mul, Sfx, A1, Log2e
  $$aC add, Sfx, A1, RoundExp                           ;;The low bits are round(x/ln(2)) + 126
  movaps xmm&A2, xmm&A1
  $$aC sub, Sfx, A2, RoundExp                           ;;n
  $$aStore_SSE Sfx, Mem, A1
  $$aShift_SSE Sfx, shl, Mem                            ;;2^(n - 1)
  movaps xmm&A3, xmm&A2
  $$aC mul, Sfx, A2, Ln2A
  $$aV sub, Sfx, R, A2
  $$aC mul, Sfx, A3, Ln2B
  $$aV sub, Sfx, R, A3                                  ;;-ln(2)/2 .. ln(2)/2
  $$aPoly Sfx, A2, R, Exp, 5
  $$aV mul, Sfx, A2, R
  $$aC add, Sfx, A2, One
  $$aV mul, Sfx, A2, R
  $$aC add, Sfx, A2, One
  $$aV add, Sfx, A2, A2                                 ;;2*e*2^(n - 1): n = 128 is possible
  $$aGather_SSE Sfx, R, A1, Mem
  $$aV mul, Sfx, R, A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aExp2_SSE
; Purpose:    2^x.
; Arguments:  Arg1: ps or ss.

$$aExp2_SSE macro Sfx:req, R:req, A1:req, A2:req, Mem:req
  $$aLoad Sfx, A1, Exp2Hi
  $$aV min, Sfx, A1, R                                  ;;This order keeps a NaN
  $$aLoad Sfx, R, Exp2Lo
  $$aV max, Sfx, R, A1
  movaps xmm&A1, xmm&R
  $$aC add, Sfx, A1, RoundExp                           ;;The low bits are n + 126, n = round(x)
  movaps xmm&A2, xmm&A1
  $$aC sub, Sfx, A2, RoundExp                           ;;n
  $$aStore_SSE Sfx, Mem, A1
  $$aShift_SSE Sfx, shl, Mem                            ;;2^(n - 1)
  $$aV sub, Sfx, R, A2                                  ;;-1/2 .. 1/2
  $$aPoly Sfx, A2, R, Ex2, 5
  $$aV mul, Sfx, A2, R
  $$aC add, Sfx, A2, One
  $$aV add, Sfx, A2, A2                                 ;;2*e*2^(n - 1): n = 128 is possible
  $$aGather_SSE Sfx, R, A1, Mem
  $$aV mul, Sfx, R, A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aLogCore_SSE
; Purpose:    x = m*2^n. R = s = (m - 1)/(m + 1), A1 = n, A2 = s^2.
; Arguments:  Arg1: ps or ss.

$$aLogCore_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, Mem:req
  $$aC max, Sfx, R, MinNorm                             ;;No zero, negative or denormalized values
  $$aStore_SSE Sfx, Mem, R
  $$aShift_SSE Sfx, shr, Mem                            ;;Exponent
  $$aGather_SSE Sfx, A1, A2, Mem
  $$aC or, ps, A1, TwoP23
  $$aC sub, Sfx, A1, LogBiasM                           ;;n
  $$aC and, ps, R, MantMask
  $$aC or, ps, R, One                                   ;;m = 1 .. 2
  $$aLoad Sfx, A2, Sqrt2
  $$aV cmplt, Sfx, A2, R                                ;;m > sqrt(2): m/2 and n + 1
  movaps xmm&A3, xmm&A2
  $$aC and, ps, A3, One
  $$aV add, Sfx, A1, A3
  $$aC and, ps, A2, ExpLsb
  xorps xmm&R, xmm&A2
  movaps xmm&A2, xmm&R
  $$aC add, Sfx, A2, One
  $$aC sub, Sfx, R, One
  $$aV div, Sfx, R, A2                                  ;;s = (m - 1)/(m + 1)
  movaps xmm&A2, xmm&R
  $$aV mul, Sfx, A2, R
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aLogN_SSE
; Purpose:    Natural logarithm.
; Arguments:  Arg1: ps or ss.

$$aLogN_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, Mem:req
  $$aLogCore_SSE Sfx, R, A1, A2, A3, Mem
  $$aPoly Sfx, A3, A2, Log, 3
  $$aV mul, Sfx, A3, A2
  $$aV mul, Sfx, A3, R
  movaps xmm&A2, xmm&A1
  $$aC mul, Sfx, A2, Ln2B
  $$aV add, Sfx, A3, A2
  $$aV add, Sfx, R, R
  $$aV add, Sfx, R, A3
  $$aC mul, Sfx, A1, Ln2A
  $$aV add, Sfx, R, A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aLog2_SSE
; Purpose:    Logarithm base 2.
; Arguments:  Arg1: ps or ss.

$$aLog2_SSE macro Sfx:req, R:req, A1:req, A2:req, A3:req, Mem:req
  $$aLogCore_SSE Sfx, R, A1, A2, A3, Mem
  $$aPoly Sfx, A3, A2, Lg2, 4
  $$aV mul, Sfx, R, A3
  $$aV add, Sfx, R, A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aPower_SSE
; Purpose:    x^y.
; Arguments:  Arg1: ps or ss.

$$aPower_SSE macro Sfx:req, X:req, Y:req, A1:req, A2:req, A3:req, A4:req, Mem:req
  xorps xmm&A4, xmm&A4
  $$aV cmplt, Sfx, A4, X                                ;;Mask: x > 0
  $$aLog2_SSE Sfx, X, A1, A2, A3, Mem
  $$aV mul, Sfx, X, Y
  $$aExp2_SSE Sfx, X, A1, A2, Mem
  andps xmm&X, xmm&A4
endm

; ==================================================================================================
;    Macros
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      aSin_PS_SSE
; Purpose:    Calculate the sine of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aSin_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aSin_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aSin_SS_SSE
; Purpose:    Calculate the sine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aSin_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aSin_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aCos_PS_SSE
; Purpose:    Calculate the cosine of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aCos_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aCos_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aCos_SS_SSE
; Purpose:    Calculate the cosine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aCos_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aCos_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aSinCos_PS_SSE
; Purpose:    Calculate sine and cosine of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the sine.
;             Arg2: xmm register number, receives the cosine.
;             Arg3..5: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aSinCos_PS_SSE macro xSrcReg:req, xCosReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aSinCos_SSE ps, xSrcReg, xCosReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aSinCos_SS_SSE
; Purpose:    Calculate sine and cosine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the sine.
;             Arg2: xmm register number, receives the cosine.
;             Arg3..5: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aSinCos_SS_SSE macro xSrcReg:req, xCosReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aSinCos_SSE ss, xSrcReg, xCosReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aTan_PS_SSE
; Purpose:    Calculate the tangent of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aTan_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aTan_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aTan_SS_SSE
; Purpose:    Calculate the tangent of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aTan_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aTan_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcSin_PS_SSE
; Purpose:    Calculate the arc sine of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| > 1 returns a NaN.

aArcSin_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcSin_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcSin_SS_SSE
; Purpose:    Calculate the arc sine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| > 1 returns a NaN.

aArcSin_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcSin_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcCos_PS_SSE
; Purpose:    Calculate the arc cosine of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| > 1 returns a NaN.

aArcCos_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcCos_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcCos_SS_SSE
; Purpose:    Calculate the arc cosine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| > 1 returns a NaN.

aArcCos_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcCos_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan_PS_SSE
; Purpose:    Calculate the arc tangent of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.

aArcTan_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcTan_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan_SS_SSE
; Purpose:    Calculate the arc tangent of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.

aArcTan_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcTan_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan2_PS_SSE
; Purpose:    Calculate the arc tangent of y/x in all 4 quadrants of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of y, receives the result.
;             Arg2: xmm register number of x.
;             Arg3..6: xmm auxiliary register numbers.
; Notes:      x and y must not be NaN or both infinite.
;             x = 0 and y = 0 returns 0, or pi if x = -0. x is preserved.

aArcTan2_PS_SSE macro ySrcReg:req, xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, \
                      xAuxReg4:req
  $$aArcTan2_SSE ps, ySrcReg, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan2_SS_SSE
; Purpose:    Calculate the arc tangent of y/x in all 4 quadrants of a REAL4 value.
; Arguments:  Arg1: xmm register number of y, receives the result.
;             Arg2: xmm register number of x.
;             Arg3..6: xmm auxiliary register numbers.
; Notes:      x and y must not be NaN or both infinite.
;             x = 0 and y = 0 returns 0, or pi if x = -0. x is preserved.

aArcTan2_SS_SSE macro ySrcReg:req, xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, \
                      xAuxReg4:req
  $$aArcTan2_SSE ss, ySrcReg, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExpN_PS_SSE
; Purpose:    Calculate e^x for 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
;             Arg5: Auxiliary variable, 16 bytes, the alignment does not matter.
; Notes:      x > 88.72 returns infinite, x < -86.9 returns 0.

aExpN_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, AuxMem:req
  $$aExpN_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExpN_SS_SSE
; Purpose:    Calculate e^x for a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
;             Arg5: Auxiliary variable, DWORD.
; Notes:      x > 88.72 returns infinite, x < -86.9 returns 0.

aExpN_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, AuxMem:req
  $$aExpN_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExp2_PS_SSE
; Purpose:    Calculate 2^x for 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..3: xmm auxiliary register numbers.
;             Arg4: Auxiliary variable, 16 bytes, the alignment does not matter.
; Notes:      x >= 128 returns infinite, x < -125.5 returns 0.

aExp2_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, AuxMem:req
  $$aExp2_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExp2_SS_SSE
; Purpose:    Calculate 2^x for a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..3: xmm auxiliary register numbers.
;             Arg4: Auxiliary variable, DWORD.
; Notes:      x >= 128 returns infinite, x < -125.5 returns 0.

aExp2_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, AuxMem:req
  $$aExp2_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLogN_PS_SSE
; Purpose:    Calculate the natural logarithm of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
;             Arg5: Auxiliary variable, 16 bytes, the alignment does not matter.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -87.34.
;             Infinite returns 88.72, a NaN returns -87.34.

aLogN_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, AuxMem:req
  $$aLogN_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLogN_SS_SSE
; Purpose:    Calculate the natural logarithm of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
;             Arg5: Auxiliary variable, DWORD.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -87.34.
;             Infinite returns 88.72, a NaN returns -87.34.

aLogN_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, AuxMem:req
  $$aLogN_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLog2_PS_SSE
; Purpose:    Calculate the logarithm base 2 of 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
;             Arg5: Auxiliary variable, 16 bytes, the alignment does not matter.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -126.
;             Infinite returns 128, a NaN returns -126.

aLog2_PS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, AuxMem:req
  $$aLog2_SSE ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLog2_SS_SSE
; Purpose:    Calculate the logarithm base 2 of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
;             Arg5: Auxiliary variable, DWORD.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -126.
;             Infinite returns 128, a NaN returns -126.

aLog2_SS_SSE macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, AuxMem:req
  $$aLog2_SSE ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aPower_PS_SSE
; Purpose:    Calculate x^y for 4 REAL4 values.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2: xmm register number of y.
;             Arg3..6: xmm auxiliary register numbers.
;             Arg7: Auxiliary variable, 16 bytes, the alignment does not matter.
; Notes:      x <= 0 and NaN return 0. y is preserved.
;             The error grows with |y*log2(x)|.

aPower_PS_SSE macro xSrcReg:req, ySrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, \
                    xAuxReg4:req, AuxMem:req
  $$aPower_SSE ps, xSrcReg, ySrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4, AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aPower_SS_SSE
; Purpose:    Calculate x^y for a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2: xmm register number of y.
;             Arg3..6: xmm auxiliary register numbers.
;             Arg7: Auxiliary variable, DWORD.
; Notes:      x <= 0 and NaN return 0. y is preserved.
;             The error grows with |y*log2(x)|.

aPower_SS_SSE macro xSrcReg:req, ySrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, \
                    xAuxReg4:req, AuxMem:req
  $$aPower_SSE ss, xSrcReg, ySrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4, AuxMem
endm
