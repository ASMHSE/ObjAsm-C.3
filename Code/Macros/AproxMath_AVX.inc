; ==================================================================================================
; Title:      AproxMath_AVX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of fast approximations of mathematical functions with AVX.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             See AproxMath.inc for an overview.
;             _PS calculates 8 values. Execute vzeroupper before other code uses SSE instructions.
; ==================================================================================================


ifndef AproxT_One
%   include &MacPath&AproxMath.inc                      ;Constants and basic macros
endif

; ==================================================================================================
;    Internal macros
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      $$aV_AVX
; Purpose:    Instruction with 3 registers.
; Arguments:  Arg1: Instruction without v and suffix.
;             Arg2: ps = 8 values, ss = 1 value.
;             Arg3: Destination register number.
;             Arg4: Number of the first source register.
;             Arg5: Number of the second source register.

$$aV_AVX macro Op:req, Sfx:req, Dst:req, SrcA:req, SrcB:req
  ifidn <Sfx>, <ss>
    v&Op&Sfx xmm&Dst, xmm&SrcA, xmm&SrcB
  else
    v&Op&Sfx ymm&Dst, ymm&SrcA, ymm&SrcB
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aB_AVX
; Purpose:    Instruction for whole registers with 3 registers.
; Arguments:  Arg1: Complete instruction.
;             Arg2: ps = 8 values, ss = 1 value.
;             Arg3: Destination register number.
;             Arg4: Number of the first source register.
;             Arg5: Number of the second source register.

$$aB_AVX macro Op:req, Sfx:req, Dst:req, SrcA:req, SrcB:req
  ifidn <Sfx>, <ss>
    Op xmm&Dst, xmm&SrcA, xmm&SrcB
  else
    Op ymm&Dst, ymm&SrcA, ymm&SrcB
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aU_AVX
; Purpose:    Instruction for whole registers with 2 registers.
; Arguments:  Arg1: Complete instruction.
;             Arg2: ps = 8 values, ss = 1 value.
;             Arg3: Destination register number.
;             Arg4: Source register number.

$$aU_AVX macro Op:req, Sfx:req, Dst:req, Src:req
  ifidn <Sfx>, <ss>
    Op xmm&Dst, xmm&Src
  else
    Op ymm&Dst, ymm&Src
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aC_AVX
; Purpose:    Instruction with 2 registers and a constant.
; Arguments:  Arg1: Instruction without v and suffix.
;             Arg2: ps = 8 values, ss = 1 value.
;             Arg3: Destination register number.
;             Arg4: Source register number.
;             Arg5: Name of the constant.

$$aC_AVX macro Op:req, Sfx:req, Dst:req, Src:req, Name:req
  $$aData Name, REAL4, 8
  ifidn <Sfx>, <ss>
    v&Op&Sfx xmm&Dst, xmm&Src, REAL4 ptr AproxK_REAL48_&Name
  else
    v&Op&Sfx ymm&Dst, ymm&Src, YMMWORD ptr AproxK_REAL48_&Name
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aK_AVX
; Purpose:    Instruction for whole registers with 2 registers and a constant.
; Arguments:  Arg1: Complete instruction.
;             Arg2: ps = 8 values, ss = 1 value.
;             Arg3: Destination register number.
;             Arg4: Source register number.
;             Arg5: Name of the constant.

$$aK_AVX macro Op:req, Sfx:req, Dst:req, Src:req, Name:req
  $$aData Name, REAL4, 8
  ifidn <Sfx>, <ss>
    Op xmm&Dst, xmm&Src, XMMWORD ptr AproxK_REAL48_&Name
  else
    Op ymm&Dst, ymm&Src, YMMWORD ptr AproxK_REAL48_&Name
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aLoad_AVX
; Purpose:    Load a constant.
; Arguments:  Arg1: ps = 8 values, ss = 1 value.
;             Arg2: Destination register number.
;             Arg3: Name of the constant.

$$aLoad_AVX macro Sfx:req, Dst:req, Name:req
  $$aData Name, REAL4, 8
  ifidn <Sfx>, <ss>
    vmovss xmm&Dst, REAL4 ptr AproxK_REAL48_&Name
  else
    vmovaps ymm&Dst, YMMWORD ptr AproxK_REAL48_&Name
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aMulAdd_AVX
; Purpose:    Dst = Dst*Mul + constant.
; Arguments:  Arg1: ps = 8 values, ss = 1 value.
;             Arg2: Destination register number.
;             Arg3: Register number of the factor.
;             Arg4: Name of the constant.

$$aMulAdd_AVX macro Sfx:req, Dst:req, Mul:req, Name:req
  $$aV_AVX mul, Sfx, Dst, Dst, Mul
  $$aC_AVX add, Sfx, Dst, Dst, Name
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aPlus_AVX
; Purpose:    Dst = Dst*Mul + Dst.
; Arguments:  Arg1: ps = 8 values, ss = 1 value.
;             Arg2: Destination register number.
;             Arg3: Register number of the factor. It is destroyed.

$$aPlus_AVX macro Sfx:req, Dst:req, Mul:req
  $$aV_AVX mul, Sfx, Mul, Mul, Dst
  $$aV_AVX add, Sfx, Dst, Dst, Mul
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aMulSub_AVX
; Purpose:    Dst = Dst - Mul*constant.
; Arguments:  Arg1: ps = 8 values, ss = 1 value.
;             Arg2: Destination register number.
;             Arg3: Register number of the factor.
;             Arg4: Name of the constant.
;             Arg5: Auxiliary register number.

$$aMulSub_AVX macro Sfx:req, Dst:req, Mul:req, Name:req, Aux:req
  $$aC_AVX mul, Sfx, Aux, Mul, Name
  $$aV_AVX sub, Sfx, Dst, Dst, Aux
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aShift_AVX
; Purpose:    Shift integers to the left. AVX can only do this with 128 bit.
; Arguments:  Arg1: ps = 8 values, ss = 1 value.
;             Arg2: Register number.
;             Arg3: Number of bits.
;             Arg4: Auxiliary register number.

$$aShift_AVX macro Sfx:req, Dst:req, Count:req, Aux:req
  ifidn <Sfx>, <ss>
    vpslld xmm&Dst, xmm&Dst, Count
  else
    vextractf128 xmm&Aux, ymm&Dst, 1
    vpslld xmm&Dst, xmm&Dst, Count
    vpslld xmm&Aux, xmm&Aux, Count
    vinsertf128 ymm&Dst, ymm&Dst, xmm&Aux, 1
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aReduce_AVX
; Purpose:    X = X - N*(A + B + C). 3 steps keep the accuracy, N*A and N*B have no rounding error.
; Arguments:  Arg1: ps = 8 values, ss = 1 value.
;             Arg2: Register number of X.
;             Arg3: Register number of N.
;             Arg4: Auxiliary register number.
;             Arg5: Name of the constants without the letter.

$$aReduce_AVX macro Sfx:req, X:req, N:req, Aux:req, Name:req
  $$aMulSub_AVX Sfx, X, N, Name&A, Aux
  $$aMulSub_AVX Sfx, X, N, Name&B, Aux
  $$aMulSub_AVX Sfx, X, N, Name&C, Aux
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aPoly_AVX
; Purpose:    Polynomial: Dst = Cn*Z^(n-1) + ... + C2*Z + C1.
; Arguments:  Arg1: ps = 8 values, ss = 1 value.
;             Arg2: Destination register number.
;             Arg3: Register number of Z.
;             Arg4: Name of the constants without the number.
;             Arg5: Number of coefficients.

$$aPoly_AVX macro Sfx:req, Dst:req, Z:req, Name:req, Count:req
  $$aIndex = Count
  %$$aLoad_AVX Sfx, Dst, Name&%$$aIndex
  repeat Count - 1
    $$aIndex = $$aIndex - 1
    %$$aMulAdd_AVX Sfx, Dst, Z, Name&%$$aIndex
  endm
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aBlend_AVX
; Purpose:    Dst = SrcB where the sign bit of the mask is set, otherwise SrcA.
; Arguments:  Arg1: ps = 8 values, ss = 1 value.
;             Arg2: Destination register number.
;             Arg3: Number of the first source register.
;             Arg4: Number of the second source register.
;             Arg5: Register number of the mask.

$$aBlend_AVX macro Sfx:req, Dst:req, SrcA:req, SrcB:req, Mask:req
  ifidn <Sfx>, <ss>
    vblendvps xmm&Dst, xmm&SrcA, xmm&SrcB, xmm&Mask
  else
    vblendvps ymm&Dst, ymm&SrcA, ymm&SrcB, ymm&Mask
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aSin_AVX
; Purpose:    Sine.
; Arguments:  Arg1: ps or ss.

$$aSin_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req
  $$aC_AVX mul, Sfx, A1, R, InvPi
  $$aU_AVX vcvtps2dq, Sfx, A1, A1                       ;;n = round(x/pi)
  $$aU_AVX vcvtdq2ps, Sfx, A2, A1
  $$aShift_AVX Sfx, A1, 31, A3                          ;;Odd n: other sign
  $$aReduce_AVX Sfx, R, A2, A3, Pi                      ;;-pi/2 .. pi/2
  $$aB_AVX vxorps, Sfx, R, R, A1
  $$aV_AVX mul, Sfx, A1, R, R                           ;;x^2
  $$aPoly_AVX Sfx, A2, A1, Sin, 4
  $$aV_AVX mul, Sfx, A2, A2, A1
  $$aPlus_AVX Sfx, R, A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aCos_AVX
; Purpose:    Cosine.
; Arguments:  Arg1: ps or ss.

$$aCos_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req
  $$aC_AVX mul, Sfx, A1, R, InvPi
  $$aC_AVX sub, Sfx, A1, A1, Half
  $$aU_AVX vcvtps2dq, Sfx, A1, A1                       ;;n = round(x/pi - 1/2)
  $$aU_AVX vcvtdq2ps, Sfx, A2, A1
  $$aShift_AVX Sfx, A1, 31, A3
  $$aC_AVX add, Sfx, A2, A2, Half
  $$aK_AVX vxorps, Sfx, A1, A1, SignMask                ;;Even n: other sign
  $$aReduce_AVX Sfx, R, A2, A3, Pi                      ;;x - (n + 1/2)*pi
  $$aB_AVX vxorps, Sfx, R, R, A1
  $$aV_AVX mul, Sfx, A1, R, R                           ;;x^2
  $$aPoly_AVX Sfx, A2, A1, Sin, 4
  $$aV_AVX mul, Sfx, A2, A2, A1
  $$aPlus_AVX Sfx, R, A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aSinCosCore_AVX
; Purpose:    Sine and cosine without the signs. A1 = n, A3 = sign bit of odd n.
; Arguments:  Arg1: ps or ss.

$$aSinCosCore_AVX macro Sfx:req, R:req, C:req, A1:req, A2:req, A3:req
  $$aC_AVX mul, Sfx, A1, R, TwoInvPi
  $$aU_AVX vcvtps2dq, Sfx, A1, A1                       ;;n = round(x/(pi/2))
  $$aU_AVX vcvtdq2ps, Sfx, A2, A1
  $$aReduce_AVX Sfx, R, A2, A3, HalfPi                  ;;-pi/4 .. pi/4
  $$aV_AVX mul, Sfx, A2, R, R                           ;;x^2
  $$aPoly_AVX Sfx, C, A2, CosQ, 3
  $$aV_AVX mul, Sfx, C, C, A2
  $$aC_AVX sub, Sfx, C, C, Half
  $$aMulAdd_AVX Sfx, C, A2, One
  $$aPoly_AVX Sfx, A3, A2, SinQ, 3
  $$aV_AVX mul, Sfx, A3, A3, A2
  $$aPlus_AVX Sfx, R, A3
  $$aU_AVX vmovaps, Sfx, A3, A1
  $$aShift_AVX Sfx, A3, 31, A2                          ;;Odd n: exchange sine and cosine
  $$aBlend_AVX Sfx, A2, R, C, A3
  $$aBlend_AVX Sfx, C, C, R, A3
  $$aU_AVX vmovaps, Sfx, R, A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aSinCos_AVX
; Purpose:    Sine and cosine.
; Arguments:  Arg1: ps or ss.

$$aSinCos_AVX macro Sfx:req, R:req, C:req, A1:req, A2:req, A3:req
  $$aSinCosCore_AVX Sfx, R, C, A1, A2, A3
  $$aShift_AVX Sfx, A1, 30, A2
  $$aK_AVX vandps, Sfx, A1, A1, SignMask                ;;Sign of the sine: bit 1 of n
  $$aB_AVX vxorps, Sfx, A3, A3, A1                      ;;Sign of the cosine: bit 1 xor bit 0
  $$aB_AVX vxorps, Sfx, R, R, A1
  $$aB_AVX vxorps, Sfx, C, C, A3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aTan_AVX
; Purpose:    Tangent.
; Arguments:  Arg1: ps or ss.

$$aTan_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  $$aSinCosCore_AVX Sfx, R, A4, A1, A2, A3
  $$aV_AVX div, Sfx, R, R, A4
  $$aB_AVX vxorps, Sfx, R, R, A3                        ;;Odd n: -cos/sin
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcTan_AVX
; Purpose:    Arc tangent.
; Arguments:  Arg1: ps or ss.

$$aArcTan_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  $$aK_AVX vandps, Sfx, A1, R, SignMask
  $$aB_AVX vxorps, Sfx, R, R, A1                        ;;|x|
  $$aLoad_AVX Sfx, A3, One
  $$aV_AVX cmplt, Sfx, A2, A3, R                        ;;Mask: |x| > 1
  $$aBlend_AVX Sfx, A3, A3, R, A2                       ;;Denominator: |x| or 1
  $$aLoad_AVX Sfx, A4, MinusOne
  $$aBlend_AVX Sfx, A4, R, A4, A2                       ;;Numerator: -1 or |x|
  $$aV_AVX div, Sfx, R, A4, A3
  $$aV_AVX mul, Sfx, A3, R, R
  $$aPoly_AVX Sfx, A4, A3, Atn, 8
  $$aV_AVX mul, Sfx, A4, A4, A3
  $$aPlus_AVX Sfx, R, A4
  $$aK_AVX vandps, Sfx, A2, A2, HalfPi
  $$aV_AVX add, Sfx, R, R, A2
  $$aB_AVX vxorps, Sfx, R, R, A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcTan2_AVX
; Purpose:    Arc tangent of y/x in all 4 quadrants.
; Arguments:  Arg1: ps or ss.

$$aArcTan2_AVX macro Sfx:req, Y:req, X:req, A1:req, A2:req, A3:req, A4:req
  $$aK_AVX vandps, Sfx, A1, Y, AbsMask                  ;;|y|
  $$aK_AVX vandps, Sfx, A2, X, AbsMask                  ;;|x|
  $$aV_AVX cmplt, Sfx, A3, A2, A1                       ;;Mask: |y| > |x|
  $$aV_AVX min, Sfx, A4, A1, A2
  $$aV_AVX max, Sfx, A1, A1, A2
  $$aC_AVX max, Sfx, A1, A1, MinNorm                    ;;No division by 0
  $$aV_AVX div, Sfx, A4, A4, A1                         ;;0 .. 1
  $$aV_AVX mul, Sfx, A1, A4, A4
  $$aPoly_AVX Sfx, A2, A1, Atn, 8
  $$aV_AVX mul, Sfx, A2, A2, A1
  $$aPlus_AVX Sfx, A4, A2
  $$aLoad_AVX Sfx, A1, HalfPi
  $$aV_AVX sub, Sfx, A1, A1, A4
  $$aBlend_AVX Sfx, A4, A4, A1, A3                      ;;|y| > |x|: pi/2 - angle
  $$aLoad_AVX Sfx, A1, Pi
  $$aV_AVX sub, Sfx, A1, A1, A4
  $$aBlend_AVX Sfx, A4, A4, A1, X                       ;;x < 0: pi - angle
  $$aK_AVX vandps, Sfx, Y, Y, SignMask                  ;;Sign of y
  $$aB_AVX vorps, Sfx, Y, Y, A4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcCore_AVX
; Purpose:    asin(|x|) if |x| <= 1/2, otherwise acos(|x|). A1 = sign of x, A2 = mask of |x| > 1/2.
; Arguments:  Arg1: ps or ss.

$$aArcCore_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  $$aK_AVX vandps, Sfx, A1, R, SignMask                 ;;Sign of x
  $$aB_AVX vxorps, Sfx, R, R, A1                        ;;|x|
  $$aLoad_AVX Sfx, A3, Half
  $$aV_AVX cmplt, Sfx, A2, A3, R                        ;;Mask: |x| > 1/2
  $$aLoad_AVX Sfx, A4, One
  $$aV_AVX sub, Sfx, A4, A4, R
  $$aV_AVX mul, Sfx, A4, A4, A3
  $$aU_AVX vsqrtps, Sfx, A4, A4                         ;;sqrt((1 - |x|)/2)
  $$aBlend_AVX Sfx, R, R, A4, A2
  $$aV_AVX mul, Sfx, A3, R, R
  $$aPoly_AVX Sfx, A4, A3, Asn, 5
  $$aV_AVX mul, Sfx, A4, A4, A3
  $$aPlus_AVX Sfx, R, A4
  $$aB_AVX vandps, Sfx, A4, A2, R
  $$aV_AVX add, Sfx, R, R, A4                           ;;asin(|x|) or acos(|x|)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcSin_AVX
; Purpose:    Arc sine.
; Arguments:  Arg1: ps or ss.

$$aArcSin_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  $$aArcCore_AVX Sfx, R, A1, A2, A3, A4
  $$aLoad_AVX Sfx, A3, HalfPi
  $$aV_AVX sub, Sfx, A3, A3, R
  $$aBlend_AVX Sfx, R, R, A3, A2                        ;;|x| > 1/2: pi/2 - acos(|x|)
  $$aB_AVX vxorps, Sfx, R, R, A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aArcCos_AVX
; Purpose:    Arc cosine.
; Arguments:  Arg1: ps or ss.

$$aArcCos_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req, A4:req
  $$aArcCore_AVX Sfx, R, A1, A2, A3, A4
  $$aLoad_AVX Sfx, A3, Pi
  $$aV_AVX sub, Sfx, A3, A3, R
  $$aBlend_AVX Sfx, A3, R, A3, A1                       ;;|x| > 1/2: acos(|x|) or pi - acos(|x|)
  $$aB_AVX vxorps, Sfx, R, R, A1
  $$aLoad_AVX Sfx, A4, HalfPi
  $$aV_AVX sub, Sfx, A4, A4, R                          ;;Otherwise: pi/2 - asin(x)
  $$aBlend_AVX Sfx, R, A4, A3, A2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aExpN_AVX
; Purpose:    e^x.
; Arguments:  Arg1: ps or ss.

$$aExpN_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req
  $$aLoad_AVX Sfx, A1, ExpHi
  $$aV_AVX min, Sfx, A1, A1, R                          ;;This order keeps a NaN
  $$aLoad_AVX Sfx, R, ExpLo
  $$aV_AVX max, Sfx, R, R, A1
  $$aC_AVX mul, Sfx, A1, R, Log2e
  $$aU_AVX vcvtps2dq, Sfx, A1, A1                       ;;n = round(x/ln(2))
  $$aU_AVX vcvtdq2ps, Sfx, A1, A1
  $$aMulSub_AVX Sfx, R, A1, Ln2A, A2
  $$aMulSub_AVX Sfx, R, A1, Ln2B, A2                    ;;-ln(2)/2 .. ln(2)/2
  $$aPoly_AVX Sfx, A2, R, Exp, 5
  $$aMulAdd_AVX Sfx, A2, R, One
  $$aMulAdd_AVX Sfx, A2, R, One
  $$aV_AVX add, Sfx, A2, A2, A2                         ;;2*e*2^(n - 1): n = 128 is possible
  $$aC_AVX add, Sfx, A1, A1, ExpBiasF
  $$aC_AVX mul, Sfx, A1, A1, TwoP23                     ;;The integer has the bits of 2^(n - 1)
  $$aU_AVX vcvtps2dq, Sfx, A1, A1
  $$aV_AVX mul, Sfx, R, A2, A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aExp2_AVX
; Purpose:    2^x.
; Arguments:  Arg1: ps or ss.

$$aExp2_AVX macro Sfx:req, R:req, A1:req, A2:req
  $$aLoad_AVX Sfx, A1, Exp2Hi
  $$aV_AVX min, Sfx, A1, A1, R                          ;;This order keeps a NaN
  $$aLoad_AVX Sfx, R, Exp2Lo
  $$aV_AVX max, Sfx, R, R, A1
  $$aU_AVX vcvtps2dq, Sfx, A1, R                        ;;n = round(x)
  $$aU_AVX vcvtdq2ps, Sfx, A1, A1
  $$aV_AVX sub, Sfx, R, R, A1                           ;;-1/2 .. 1/2
  $$aPoly_AVX Sfx, A2, R, Ex2, 5
  $$aMulAdd_AVX Sfx, A2, R, One
  $$aV_AVX add, Sfx, A2, A2, A2                         ;;2*e*2^(n - 1): n = 128 is possible
  $$aC_AVX add, Sfx, A1, A1, ExpBiasF
  $$aC_AVX mul, Sfx, A1, A1, TwoP23                     ;;The integer has the bits of 2^(n - 1)
  $$aU_AVX vcvtps2dq, Sfx, A1, A1
  $$aV_AVX mul, Sfx, R, A2, A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aLogCore_AVX
; Purpose:    x = m*2^n, A1 = n.
; Arguments:  Arg1: ps or ss.
; Notes:      ss: R = s = (m - 1)/(m + 1), A2 = s^2.
;             ps: R = f = m - 1, A3 = ln(m) - f.
;             With 8 values a longer polynomial replaces the division, which is slow with 256 bit.

$$aLogCore_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req
  $$aC_AVX max, Sfx, R, R, MinNorm                      ;;No zero, negative or denormalized values
  $$aK_AVX vandps, Sfx, A1, R, ExpMask
  $$aU_AVX vcvtdq2ps, Sfx, A1, A1                       ;;(n + 127)*2^23
  $$aC_AVX mul, Sfx, A1, A1, InvTwoP23
  $$aC_AVX sub, Sfx, A1, A1, LogBiasF                   ;;n
  $$aK_AVX vandps, Sfx, R, R, MantMask
  $$aK_AVX vorps, Sfx, R, R, One                        ;;m = 1 .. 2
  $$aLoad_AVX Sfx, A2, Sqrt2
  $$aV_AVX cmplt, Sfx, A2, A2, R                        ;;m > sqrt(2): m/2 and n + 1
  $$aK_AVX vandps, Sfx, A3, A2, One
  $$aV_AVX add, Sfx, A1, A1, A3
  $$aK_AVX vandps, Sfx, A2, A2, ExpLsb
  $$aB_AVX vxorps, Sfx, R, R, A2
  ifidn <Sfx>, <ss>
    $$aC_AVX add, Sfx, A2, R, One
    $$aC_AVX sub, Sfx, R, R, One
    $$aV_AVX div, Sfx, R, R, A2                         ;;s = (m - 1)/(m + 1)
    $$aV_AVX mul, Sfx, A2, R, R
  else
    $$aC_AVX sub, Sfx, R, R, One                        ;;f = m - 1
    $$aPoly_AVX Sfx, A3, R, Lnp, 8
    $$aV_AVX mul, Sfx, A3, A3, R
    $$aV_AVX mul, Sfx, A2, R, R                         ;;f^2
    $$aC_AVX sub, Sfx, A3, A3, Half
    $$aV_AVX mul, Sfx, A3, A3, A2                       ;;ln(1 + f) - f
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aLogN_AVX
; Purpose:    Natural logarithm.
; Arguments:  Arg1: ps or ss.

$$aLogN_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req
  $$aLogCore_AVX Sfx, R, A1, A2, A3
  ifidn <Sfx>, <ss>
    $$aPoly_AVX Sfx, A3, A2, Log, 3
    $$aV_AVX mul, Sfx, A3, A3, A2
    $$aV_AVX mul, Sfx, A3, A3, R
    $$aV_AVX add, Sfx, R, R, R
  endif
  $$aC_AVX mul, Sfx, A2, A1, Ln2B
  $$aV_AVX add, Sfx, A3, A3, A2
  $$aV_AVX add, Sfx, R, R, A3
  $$aC_AVX mul, Sfx, A1, A1, Ln2A
  $$aV_AVX add, Sfx, R, R, A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aLog2_AVX
; Purpose:    Logarithm base 2.
; Arguments:  Arg1: ps or ss.

$$aLog2_AVX macro Sfx:req, R:req, A1:req, A2:req, A3:req
  $$aLogCore_AVX Sfx, R, A1, A2, A3
  ifidn <Sfx>, <ss>
    $$aPoly_AVX Sfx, A3, A2, Lg2, 4
    $$aV_AVX mul, Sfx, R, R, A3
  else
    $$aV_AVX add, Sfx, A2, R, A3                        ;;ln(1 + f)
    $$aC_AVX mul, Sfx, A2, A2, Log2eM1                  ;;log2(1 + f) = ln(1 + f)*(1 + Log2eM1)
    $$aV_AVX add, Sfx, A3, A3, A2
    $$aV_AVX add, Sfx, R, R, A3
  endif
  $$aV_AVX add, Sfx, R, R, A1
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aPower_AVX
; Purpose:    x^y.
; Arguments:  Arg1: ps or ss.

$$aPower_AVX macro Sfx:req, X:req, Y:req, A1:req, A2:req, A3:req, A4:req
  vxorps xmm&A4, xmm&A4, xmm&A4
  $$aV_AVX cmplt, Sfx, A4, A4, X                        ;;Mask: x > 0
  $$aLog2_AVX Sfx, X, A1, A2, A3
  $$aV_AVX mul, Sfx, X, X, Y
  $$aExp2_AVX Sfx, X, A1, A2
  $$aB_AVX vandps, Sfx, X, X, A4
endm

; ==================================================================================================
;    Macros
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      aSin_PS_AVX
; Purpose:    Calculate the sine of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..4: ymm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aSin_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aSin_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aSin_SS_AVX
; Purpose:    Calculate the sine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aSin_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aSin_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aCos_PS_AVX
; Purpose:    Calculate the cosine of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..4: ymm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aCos_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aCos_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aCos_SS_AVX
; Purpose:    Calculate the cosine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aCos_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aCos_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aSinCos_PS_AVX
; Purpose:    Calculate sine and cosine of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the sine.
;             Arg2: ymm register number, receives the cosine.
;             Arg3..5: ymm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aSinCos_PS_AVX macro xSrcReg:req, xCosReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aSinCos_AVX ps, xSrcReg, xCosReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aSinCos_SS_AVX
; Purpose:    Calculate sine and cosine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the sine.
;             Arg2: xmm register number, receives the cosine.
;             Arg3..5: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aSinCos_SS_AVX macro xSrcReg:req, xCosReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aSinCos_AVX ss, xSrcReg, xCosReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aTan_PS_AVX
; Purpose:    Calculate the tangent of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..5: ymm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aTan_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aTan_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aTan_SS_AVX
; Purpose:    Calculate the tangent of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.

aTan_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aTan_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcSin_PS_AVX
; Purpose:    Calculate the arc sine of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..5: ymm auxiliary register numbers.
; Notes:      |x| > 1 returns a NaN.

aArcSin_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcSin_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcSin_SS_AVX
; Purpose:    Calculate the arc sine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| > 1 returns a NaN.

aArcSin_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcSin_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcCos_PS_AVX
; Purpose:    Calculate the arc cosine of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..5: ymm auxiliary register numbers.
; Notes:      |x| > 1 returns a NaN.

aArcCos_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcCos_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcCos_SS_AVX
; Purpose:    Calculate the arc cosine of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.
; Notes:      |x| > 1 returns a NaN.

aArcCos_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcCos_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan_PS_AVX
; Purpose:    Calculate the arc tangent of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..5: ymm auxiliary register numbers.

aArcTan_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcTan_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan_SS_AVX
; Purpose:    Calculate the arc tangent of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..5: xmm auxiliary register numbers.

aArcTan_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aArcTan_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan2_PS_AVX
; Purpose:    Calculate the arc tangent of y/x in all 4 quadrants of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of y, receives the result.
;             Arg2: ymm register number of x.
;             Arg3..6: ymm auxiliary register numbers.
; Notes:      x and y must not be NaN or both infinite.
;             x = 0 and y = 0 returns 0, or pi if x = -0. x is preserved.

aArcTan2_PS_AVX macro ySrcReg:req, xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, \
                      xAuxReg4:req
  $$aArcTan2_AVX ps, ySrcReg, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan2_SS_AVX
; Purpose:    Calculate the arc tangent of y/x in all 4 quadrants of a REAL4 value.
; Arguments:  Arg1: xmm register number of y, receives the result.
;             Arg2: xmm register number of x.
;             Arg3..6: xmm auxiliary register numbers.
; Notes:      x and y must not be NaN or both infinite.
;             x = 0 and y = 0 returns 0, or pi if x = -0. x is preserved.

aArcTan2_SS_AVX macro ySrcReg:req, xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, \
                      xAuxReg4:req
  $$aArcTan2_AVX ss, ySrcReg, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExpN_PS_AVX
; Purpose:    Calculate e^x for 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..4: ymm auxiliary register numbers.
; Notes:      x > 88.72 returns infinite, x < -86.9 returns 0.

aExpN_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aExpN_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExpN_SS_AVX
; Purpose:    Calculate e^x for a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      x > 88.72 returns infinite, x < -86.9 returns 0.

aExpN_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aExpN_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExp2_PS_AVX
; Purpose:    Calculate 2^x for 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..3: ymm auxiliary register numbers.
; Notes:      x >= 128 returns infinite, x < -125.5 returns 0.

aExp2_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req
  $$aExp2_AVX ps, xSrcReg, xAuxReg1, xAuxReg2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExp2_SS_AVX
; Purpose:    Calculate 2^x for a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..3: xmm auxiliary register numbers.
; Notes:      x >= 128 returns infinite, x < -125.5 returns 0.

aExp2_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req
  $$aExp2_AVX ss, xSrcReg, xAuxReg1, xAuxReg2
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLogN_PS_AVX
; Purpose:    Calculate the natural logarithm of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..4: ymm auxiliary register numbers.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -87.34.
;             Infinite returns 88.72, a NaN returns -87.34.

aLogN_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aLogN_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLogN_SS_AVX
; Purpose:    Calculate the natural logarithm of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -87.34.
;             Infinite returns 88.72, a NaN returns -87.34.

aLogN_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aLogN_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLog2_PS_AVX
; Purpose:    Calculate the logarithm base 2 of 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2..4: ymm auxiliary register numbers.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -126.
;             Infinite returns 128, a NaN returns -126.

aLog2_PS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aLog2_AVX ps, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLog2_SS_AVX
; Purpose:    Calculate the logarithm base 2 of a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2..4: xmm auxiliary register numbers.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -126.
;             Infinite returns 128, a NaN returns -126.

aLog2_SS_AVX macro xSrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req
  $$aLog2_AVX ss, xSrcReg, xAuxReg1, xAuxReg2, xAuxReg3
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aPower_PS_AVX
; Purpose:    Calculate x^y for 8 REAL4 values.
; Arguments:  Arg1: ymm register number of x, receives the result.
;             Arg2: ymm register number of y.
;             Arg3..6: ymm auxiliary register numbers.
; Notes:      x <= 0 and NaN return 0. y is preserved.
;             The error grows with |y*log2(x)|.

aPower_PS_AVX macro xSrcReg:req, ySrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aPower_AVX ps, xSrcReg, ySrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aPower_SS_AVX
; Purpose:    Calculate x^y for a REAL4 value.
; Arguments:  Arg1: xmm register number of x, receives the result.
;             Arg2: xmm register number of y.
;             Arg3..6: xmm auxiliary register numbers.
; Notes:      x <= 0 and NaN return 0. y is preserved.
;             The error grows with |y*log2(x)|.

aPower_SS_AVX macro xSrcReg:req, ySrcReg:req, xAuxReg1:req, xAuxReg2:req, xAuxReg3:req, xAuxReg4:req
  $$aPower_AVX ss, xSrcReg, ySrcReg, xAuxReg1, xAuxReg2, xAuxReg3, xAuxReg4
endm
