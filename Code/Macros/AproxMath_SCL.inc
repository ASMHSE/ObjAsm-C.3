; ==================================================================================================
; Title:      AproxMath_SCL.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    ObjAsm support of fast approximations of mathematical functions without SSE.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             See AproxMath.inc for an overview.
;             The macros use basic instructions of the FPU, fcomi and fcmov (Pentium Pro or later),
;             but none of the slow functions like fsin, fpatan or fyl2x.
; ==================================================================================================


ifndef AproxT_One
%   include &MacPath&AproxMath.inc                      ;Constants and basic macros
endif

; ==================================================================================================
;    Internal macros
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      $$aF4
; Purpose:    FPU instruction with a REAL4 constant.
; Arguments:  Arg1: Instruction.
;             Arg2: Name of the constant.

$$aF4 macro Op:req, Name:req
  $$aData Name, REAL4, 1
  Op REAL4 ptr AproxK_REAL41_&Name
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aF8
; Purpose:    FPU instruction with a REAL8 constant.
; Arguments:  Arg1: Instruction.
;             Arg2: Name of the constant.

$$aF8 macro Op:req, Name:req
  $$aData Name, REAL8, 1
  Op REAL8 ptr AproxK_REAL81_&Name
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aFPoly
; Purpose:    Polynomial: push Cn*Z^(n-1) + ... + C2*Z + C1.
; Arguments:  Arg1: Index of the FPU register with Z after the push.
;             Arg2: Name of the constants without the number.
;             Arg3: Number of coefficients.

$$aFPoly macro Z:req, Name:req, Count:req
  $$aIndex = Count
  %$$aF4 fld, Name&%$$aIndex
  repeat Count - 1
    $$aIndex = $$aIndex - 1
    fmul st(0), st(Z)
    %$$aF4 fadd, Name&%$$aIndex
  endm
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aFSign
; Purpose:    Change the sign of st0, if bit 31 of the register is set.
; Arguments:  Arg1: DWORD variable.
;             Arg2: 32 bit register, it is destroyed.

$$aFSign macro Mem:req, Reg:req
  and Reg, 80000000h
  or Reg, 3F800000h                                     ;;1.0 or -1.0
  mov DWORD ptr Mem, Reg
  fmul REAL4 ptr Mem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aFOdd
; Purpose:    st0 = x + x*(C1*x^2 + C2*x^4 + ...).
; Arguments:  Arg1: Name of the constants without the number.
;             Arg2: Number of coefficients.

$$aFOdd macro Name:req, Count:req
  fld st(0)
  fmul st(0), st(0)                                     ;;x^2 | x
  $$aFPoly 1, Name, Count
  fmulp st(1), st(0)
  fmul st(0), st(1)
  faddp st(1), st(0)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aFSinCos
; Purpose:    x => sine | cosine without the signs. Reg = n.
; Arguments:  Arg1: DWORD variable.
;             Arg2: 32 bit register.

$$aFSinCos macro Mem:req, Reg:req
  fld st(0)
  $$aF8 fmul, TwoInvPi
  fistp DWORD ptr Mem                                   ;;n = round(x/(pi/2))
  fild DWORD ptr Mem
  mov Reg, DWORD ptr Mem
  $$aF8 fmul, HalfPi
  fsubp st(1), st(0)                                    ;;-pi/4 .. pi/4
  fld st(0)
  fmul st(0), st(0)                                     ;;x^2 | x
  $$aFPoly 1, SinQ, 3
  fmul st(0), st(1)
  fmul st(0), st(2)
  faddp st(2), st(0)                                    ;;x^2 | sine
  $$aFPoly 1, CosQ, 3
  fmul st(0), st(1)
  $$aF4 fsub, Half
  fmulp st(1), st(0)
  $$aF4 fadd, One                                       ;;Cosine | sine
  fld st(0)
  test Reg, 1                                           ;;Odd n: exchange sine and cosine
  fcmovne st(0), st(2)
  fxch st(2)
  fcmovne st(0), st(1)
  fstp st(1)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aFExp2
; Purpose:    st0 = 2^st0.
; Arguments:  Arg1: DWORD variable.
;             Arg2: 32 bit register.

$$aFExp2 macro Mem:req, Reg:req
  $$aF4 fld, Exp2Hi
  fxch
  fcomi st(0), st(1)
  fcmovnbe st(0), st(1)                                 ;;x > limit. A NaN is kept
  fstp st(1)
  $$aF4 fld, Exp2Lo
  fcomi st(0), st(1)
  fxch
  fcmovnbe st(0), st(1)                                 ;;x < limit
  fstp st(1)
  fist DWORD ptr Mem                                    ;;n = round(x)
  fild DWORD ptr Mem
  fsubp st(1), st(0)                                    ;;-1/2 .. 1/2
  mov Reg, DWORD ptr Mem
  $$aFPoly 1, Ex2, 5
  fmulp st(1), st(0)
  $$aF4 fadd, One
  add Reg, 126
  shl Reg, 23
  mov DWORD ptr Mem, Reg
  fmul REAL4 ptr Mem                                    ;;2*e*2^(n - 1): n = 128 is possible
  fadd st(0), st(0)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aFLogCore
; Purpose:    x = m*2^n. x => s^2 | s, s = (m - 1)/(m + 1). Mem = n.
; Arguments:  Arg1: DWORD variable.
;             Arg2: 32 bit register.

$$aFLogCore macro Mem:req, Reg:req
  $$aF4 fld, MinNorm
  fxch
  fcomi st(0), st(1)
  fcmovbe st(0), st(1)                                  ;;No zero, negative or denormalized values
  fstp st(1)
  fstp REAL4 ptr Mem
  mov Reg, DWORD ptr Mem
  sub Reg, 3F3504F3h                                    ;;sqrt(1/2)
  and Reg, 0FF800000h                                   ;;n*2^23
  sub DWORD ptr Mem, Reg
  fld REAL4 ptr Mem                                     ;;m = sqrt(1/2) .. sqrt(2)
  sar Reg, 23
  mov DWORD ptr Mem, Reg
  fld st(0)
  $$aF4 fsub, One
  fxch
  $$aF4 fadd, One
  fdivp st(1), st(0)                                    ;;s = (m - 1)/(m + 1)
  fld st(0)
  fmul st(0), st(0)
endm

; ==================================================================================================
;    Macros
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      aSin_SCL
; Purpose:    Calculate the sine of st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.
;             2 FPU registers must be free.

aSin_SCL macro AuxMem:req, AuxReg:req
  fld st(0)
  $$aF8 fmul, InvPi
  fistp DWORD ptr AuxMem                                ;;n = round(x/pi)
  fild DWORD ptr AuxMem
  mov AuxReg, DWORD ptr AuxMem
  $$aF8 fmul, Pi
  fsubp st(1), st(0)                                    ;;-pi/2 .. pi/2
  shl AuxReg, 31                                        ;;Odd n: other sign
  $$aFSign AuxMem, AuxReg
  $$aFOdd Sin, 4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aCos_SCL
; Purpose:    Calculate the cosine of st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.
;             2 FPU registers must be free.

aCos_SCL macro AuxMem:req, AuxReg:req
  fld st(0)
  $$aF8 fmul, InvPi
  $$aF4 fsub, Half
  fistp DWORD ptr AuxMem                                ;;n = round(x/pi - 1/2)
  fild DWORD ptr AuxMem
  mov AuxReg, DWORD ptr AuxMem
  $$aF4 fadd, Half
  $$aF8 fmul, Pi
  fsubp st(1), st(0)                                    ;;x - (n + 1/2)*pi
  not AuxReg
  shl AuxReg, 31                                        ;;Even n: other sign
  $$aFSign AuxMem, AuxReg
  $$aFOdd Sin, 4
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aSinCos_SCL
; Purpose:    Calculate sine and cosine of st0, like fsincos.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Cosine, st1 = sine.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.
;             3 FPU registers must be free.

aSinCos_SCL macro AuxMem:req, AuxReg:req
  $$aFSinCos AuxMem, AuxReg                             ;;Sine | cosine
  shl AuxReg, 30                                        ;;Sign of the sine: bit 1 of n
  mov DWORD ptr AuxMem, AuxReg
  and DWORD ptr AuxMem, 80000000h
  or DWORD ptr AuxMem, 3F800000h
  fmul REAL4 ptr AuxMem
  fxch
  add AuxReg, 40000000h                                 ;;Sign of the cosine: bit 1 xor bit 0
  $$aFSign AuxMem, AuxReg
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aTan_SCL
; Purpose:    Calculate the tangent of st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      |x| < 100000 [rad]. Larger, infinite and NaN arguments return useless values.
;             The sign of -0 may be lost.
;             3 FPU registers must be free.

aTan_SCL macro AuxMem:req, AuxReg:req
  $$aFSinCos AuxMem, AuxReg
  fdivrp st(1), st(0)
  shl AuxReg, 31                                        ;;Odd n: -cos/sin
  $$aFSign AuxMem, AuxReg
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcSin_SCL
; Purpose:    Calculate the arc sine of st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      |x| > 1 returns a NaN.
;             2 FPU registers must be free.

aArcSin_SCL macro AuxMem:req, AuxReg:req
  fst REAL4 ptr AuxMem
  fabs
  mov AuxReg, DWORD ptr AuxMem                          ;;Sign of x
  $$aF4 fld, Half
  fcomip st(0), st(1)                                   ;;Carry: |x| > 1/2
  fld1
  fsub st(0), st(1)
  $$aF4 fmul, Half
  fsqrt                                                 ;;sqrt((1 - |x|)/2)
  fcmovnb st(0), st(1)
  fstp st(1)
  $$aFOdd Asn, 5
  fld st(0)
  fadd st(0), st(0)
  $$aF8 fsubr, HalfPi                                   ;;|x| > 1/2: pi/2 - 2*asin(sqrt(...))
  fcmovnb st(0), st(1)
  fstp st(1)
  $$aFSign AuxMem, AuxReg
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcCos_SCL
; Purpose:    Calculate the arc cosine of st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      |x| > 1 returns a NaN.
;             2 FPU registers must be free.

aArcCos_SCL macro AuxMem:req, AuxReg:req
  aArcSin_SCL AuxMem, AuxReg
  $$aF8 fsubr, HalfPi
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan_SCL
; Purpose:    Calculate the arc tangent of st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      2 FPU registers must be free.

aArcTan_SCL macro AuxMem:req, AuxReg:req
  fst REAL4 ptr AuxMem
  fabs
  mov AuxReg, DWORD ptr AuxMem                          ;;Sign of x
  fld1
  fcomi st(0), st(1)                                    ;;Carry: |x| > 1
  fld st(0)
  fcmovb st(0), st(2)                                   ;;Denominator: |x| or 1
  fxch st(2)
  fxch
  fchs
  fxch
  fcmovb st(0), st(1)                                   ;;Numerator: -1 or |x|
  fstp st(1)
  fdivrp st(1), st(0)
  $$aFOdd Atn, 8
  fldz
  $$aF8 fld, HalfPi
  fcmovnb st(0), st(1)
  fstp st(1)
  faddp st(1), st(0)
  $$aFSign AuxMem, AuxReg
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aArcTan2_SCL
; Purpose:    Calculate the arc tangent of st1/st0 in all 4 quadrants and pop, like fpatan.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      st0 = x, st1 = y. They must not be NaN or both infinite.
;             x = 0 and y = 0 returns 0, or pi if x = -0.
;             1 FPU registers must be free.

aArcTan2_SCL macro AuxMem:req, AuxReg:req
  fst REAL4 ptr AuxMem
  fabs
  mov AuxReg, DWORD ptr AuxMem                          ;;Sign of x
  fxch
  fst REAL4 ptr AuxMem                                  ;;Sign of y
  fabs
  fxch                                                  ;;|x| | |y|
  fcomi st(0), st(1)                                    ;;Carry: |y| > |x|
  fld st(0)
  fcmovb st(0), st(2)
  fxch st(2)
  fcmovb st(0), st(1)
  fstp st(1)                                            ;;Minimum | maximum
  fxch
  $$aF8 fadd, Tiny                                      ;;No division by 0
  fdivp st(1), st(0)                                    ;;0 .. 1
  $$aFOdd Atn, 8
  $$aF8 fld, HalfPi
  fsub st(0), st(1)                                     ;;|y| > |x|: pi/2 - angle
  fcmovnb st(0), st(1)
  fstp st(1)
  $$aF8 fld, Pi
  fsub st(0), st(1)                                     ;;x < 0: pi - angle
  test AuxReg, 80000000h
  fcmove st(0), st(1)
  fstp st(1)
  mov AuxReg, DWORD ptr AuxMem
  $$aFSign AuxMem, AuxReg
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExpN_SCL
; Purpose:    Calculate e^st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      st0 > 88.72 exceeds the range of REAL4, st0 < -87.7 returns 0.
;             2 FPU registers must be free.

aExpN_SCL macro AuxMem:req, AuxReg:req
  $$aF8 fmul, Log2e
  $$aFExp2 AuxMem, AuxReg
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aExp2_SCL
; Purpose:    Calculate 2^st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      st0 >= 128 exceeds the range of REAL4, st0 < -126.4 returns 0.
;             2 FPU registers must be free.

aExp2_SCL macro AuxMem:req, AuxReg:req
  $$aFExp2 AuxMem, AuxReg
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLogN_SCL
; Purpose:    Calculate the natural logarithm of st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -87.34.
;             Infinite returns 88.72, a NaN returns -87.34.
;             st0 must be in the range of REAL4 and is rounded to REAL4.
;             2 FPU registers must be free.

aLogN_SCL macro AuxMem:req, AuxReg:req
  $$aFLogCore AuxMem, AuxReg
  $$aFPoly 1, Log, 3
  fmulp st(1), st(0)
  fmul st(0), st(1)
  fxch
  fadd st(0), st(0)
  faddp st(1), st(0)
  fild DWORD ptr AuxMem
  $$aF8 fmul, Ln2
  faddp st(1), st(0)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aLog2_SCL
; Purpose:    Calculate the logarithm base 2 of st0.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      x < 1.2e-38, also 0 and negative values, returns -126.
;             Infinite returns 128, a NaN returns -126.
;             st0 must be in the range of REAL4 and is rounded to REAL4.
;             2 FPU registers must be free.

aLog2_SCL macro AuxMem:req, AuxReg:req
  $$aFLogCore AuxMem, AuxReg
  $$aFPoly 1, Lg2, 4
  fmulp st(2), st(0)
  fstp st(0)
  fiadd DWORD ptr AuxMem
endm

; --------------------------------------------------------------------------------------------------
; Macro:      aPower_SCL
; Purpose:    Calculate st0^st1 and pop, like fPower.
; Arguments:  Arg1: Auxiliary DWORD variable.
;             Arg2: Auxiliary 32 bit register.
; Return:     st0 = Result.
; Notes:      st0 = x, st1 = y. x <= 0 returns 0.
;             The error grows with |y*log2(x)|.
;             3 FPU registers must be free.

aPower_SCL macro AuxMem:req, AuxReg:req
  fld1
  fldz
  fcomi st(0), st(2)                                    ;;Carry: x > 0
  fcmovb st(0), st(1)
  fstp st(1)                                            ;;Factor 1 or 0 | x | y
  fxch st(2)
  fxch                                                  ;;x | y | factor
  aLog2_SCL AuxMem, AuxReg
  fmulp st(1), st(0)
  $$aFExp2 AuxMem, AuxReg
  fmulp st(1), st(0)
endm
