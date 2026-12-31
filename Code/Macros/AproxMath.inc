; ==================================================================================================
; Title:      AproxMath.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    Common part of the AproxMath_xxx.inc files: constants and basic macros.
; Links:      Approximate Math Library 2.0, Alex Klimovitski, Intel, 2000
;             http://www.netlib.org/cephes
; Notes:      Version C.1.0, December 2026
;               - Initial release.
; ==================================================================================================


; ==================================================================================================
;    Overview
; ==================================================================================================

; The functions exist in 5 files. Include the files that you need, they include this file.
;
;   File                 Instructions   Macros                       Values   Data
;   ------------------   ------------   --------------------------   ------   -----------------
;   AproxMath_SCL.inc    FPU            aXxx_SCL                     1        st0
;   AproxMath_SSE.inc    SSE            aXxx_SS_SSE, aXxx_PS_SSE     1, 4     xmm registers
;   AproxMath_SSE2.inc   SSE2           aXxx_SS_SSE2, aXxx_PS_SSE2   1, 4     xmm registers
;   AproxMath_AVX.inc    AVX            aXxx_SS_AVX, aXxx_PS_AVX     1, 8     xmm, ymm registers
;   AproxMath_AVX2.inc   AVX2 + FMA3    aXxx_SS_AVX2, aXxx_PS_AVX2   1, 8     xmm, ymm registers
;
; The SIMD macros get register numbers: aSin_PS_SSE2 0, 1, 2, 3 calculates xmm0 = sin(xmm0) and
; changes xmm1, xmm2 and xmm3. The arguments are the same for all SIMD files, but the functions
; marked with * need an auxiliary variable as last argument with SSE: 16 bytes (_PS) or 4 (_SS).
; The SCL macros get a DWORD variable and a 32 bit register, for example aSin_SCL dAux, eax.
;
;              Registers         Largest error [1e-7]          Clocks per value (_SCL, _PS)
;   Function   of _PS and _SS     SCL  SSE SSE2  AVX AVX2       SCL   SSE  SSE2   AVX  AVX2
;   --------   --------------    ---- ---- ---- ---- ----      ----  ----  ----  ----  ----
;   aSin       x, 3 aux           0.6  1.2  1.1  1.1  1.0       9.6   1.5   1.5   0.8   0.5
;   aCos       x, 3 aux           0.6  1.2  1.2  1.2  1.2      11.4   1.7   1.7   0.9   0.6
;   aSinCos    x, cos, 3 aux      0.4  0.8  0.8  0.8  0.7      15.9   2.7   2.6   1.4   0.9
;   aTan       x, 4 aux           0.7  2.0  2.0  2.0  1.8      16.9   2.5   2.5   1.3   0.9
;   aArcSin    x, 4 aux           0.7  2.6  2.6  2.6  2.7      17.3   2.3   2.2   1.1   0.9
;   aArcCos    x, 4 aux           0.7  1.4  1.4  1.4  1.4      17.9   2.5   2.4   1.3   1.0
;   aArcTan    x, 4 aux           0.7  1.5  1.5  1.5  1.5      20.4   2.6   2.5   1.3   0.9
;   aArcTan2   y, x, 4 aux        0.7  1.6  1.6  1.6  1.6      23.6   3.0   2.9   1.6   1.1
;   aExpN      x, 3 aux *         1.5  0.9  1.0  0.9  0.7      13.1   2.2   1.9   1.0   0.7
;   aExp2      x, 2 aux *         1.5  1.8  1.8  1.8  1.6      12.2   1.8   1.5   0.7   0.6
;   aLogN      x, 3 aux *         0.6  1.8  1.7  1.7  1.8      11.8   2.3   1.6   1.4   0.8
;   aLog2      x, 3 aux *         0.7  2.2  2.2  2.1  2.1      11.3   2.1   1.3   1.4   0.8
;   aPower     x, y, 4 aux *      2.5 74.3 73.1 73.6 72.4      38.7   5.2   3.9   3.1   2.0

; The errors are relative (aSinCos: absolute) and include the rounding of the result to REAL4, which
; alone is 0.6. They were measured with -1.5..1.5 for sine, cosine and tangent, x up to 26 and
; y = -26..26 for aPower, otherwise with the whole range. For larger angles sine and cosine have an
; absolute error of 1.2e-7 up to +/-1000 and 1e-6 up to +/-100000.
; The clocks were measured with arrays in the L1 cache on an Intel Xeon server. For comparison: fsin
; needs about 60 and fpatan 70 clocks there. The demo Projects\Experimental\AproxMathDemo compares
; the speed of all files on the own computer.
;
; Rules:
;   - All registers of a call must be different. The result is returned in the first one.
;   - No macro needs more than 6 registers. With 0 to 5 nothing has to be saved in 64 bit.
;   - Load a single value for _SS with movss or vmovss from memory, so the other elements are 0.
;     They are undefined afterwards.
;   - The macros work in 32 and 64 bit and do not use the stack. MMX is not used.
;   - The macros do not check the CPU. AVX also needs the support of the operating system (xgetbv).
;   - NaN and infinite arguments are only handled as described at the macros.
;
; Example:
;   movaps xmm0, XMMWORD ptr [xsi]                      ;4 angles, aligned to 16 bytes
;   aSin_PS_SSE2 0, 1, 2, 3
;   movaps XMMWORD ptr [xdi], xmm0                      ;4 sines

; ==================================================================================================
;    Constants
; ==================================================================================================

; The names stand for the bare number. A constant is only placed in the data, if a macro uses it.

AproxT_Zero           textequ <0.0>
AproxT_One            textequ <1.0>
AproxT_MinusOne       textequ <-1.0>
AproxT_Half           textequ <0.5>
AproxT_Pi             textequ <3.14159265358979323846>
AproxT_HalfPi         textequ <1.57079632679489661923>
AproxT_InvPi          textequ <0.318309886183790671538> ;1/pi
AproxT_TwoInvPi       textequ <0.636619772367581343076> ;2/pi
AproxT_PiA            textequ <3.140625>                ;PiA + PiB + PiC = pi
AproxT_PiB            textequ <9.67502593994140625e-4>
AproxT_PiC            textequ <1.50995799097837643e-7>
AproxT_HalfPiA        textequ <1.5703125>               ;A + B + C = pi/2
AproxT_HalfPiB        textequ <4.837512969970703125e-4>
AproxT_HalfPiC        textequ <7.54978995489188216e-8>
AproxT_PiH            textequ <3.1415927410125732421875>;PiH + PiL = pi, for FMA
AproxT_PiL            textequ <-8.74227800037248e-8>
AproxT_HalfPiH        textequ <1.57079637050628662109375>;HalfPiH + HalfPiL = pi/2, for FMA
AproxT_HalfPiL        textequ <-4.37113900018624e-8>
AproxT_Log2e          textequ <1.44269504088896340736>  ;log2(e)
AproxT_Log2eM1        textequ <0.44269504088896340736>  ;log2(e) - 1
AproxT_Ln2            textequ <0.693147180559945309417> ;ln(2)
AproxT_Ln2A           textequ <0.693359375>             ;Ln2A + Ln2B = ln(2)
AproxT_Ln2B           textequ <-2.12194440054690583e-4>
AproxT_ExpHi          textequ <89.0>                    ;Above, the result is infinite
AproxT_ExpLo          textequ <-87.6>                   ;Below, the result is 0
AproxT_Exp2Hi         textequ <128.4>
AproxT_Exp2Lo         textequ <-126.4>
AproxT_TwoP23         textequ <8388608.0>               ;2^23
AproxT_InvTwoP23      textequ <1.1920928955078125e-7>   ;2^-23
AproxT_Round          textequ <12582912.0>              ;1.5*2^23: the sum has no fraction
AproxT_RoundExp       textequ <12583038.0>              ;1.5*2^23 + 126
AproxT_ExpBiasF       textequ <126.0>                   ;Bias of the exponent - 1
AproxT_LogBiasF       textequ <127.0>                   ;Bias of the exponent
AproxT_LogBiasM       textequ <8388735.0>               ;2^23 + 127
AproxT_Sqrt2          textequ <1.41421356237309505>
AproxT_SignMask       textequ <80000000r>               ;Bits of REAL4 values
AproxT_AbsMask        textequ <7FFFFFFFr>
AproxT_MinNorm        textequ <00800000r>               ;Smallest normalized REAL4
AproxT_ExpMask        textequ <7F800000r>               ;Exponent
AproxT_MantMask       textequ <007FFFFFr>               ;Mantissa
AproxT_ExpLsb         textequ <00800000r>               ;Lowest bit of the exponent
AproxT_Bit0Mask       textequ <0FF800001r>              ;Keeps bit 0 of n in Round + n
AproxT_Bit1Mask       textequ <0FF800002r>              ;Keeps bit 1 of n in Round + n
AproxT_SqrtHalf       textequ <3F3504F3r>               ;sqrt(1/2)
AproxT_Bias           textequ <0000007Er>               ;Integer 126
AproxT_Tiny           textequ <1.0e-300>                ;Only REAL8

; Coefficients with the smallest maximal relative error, calculated for these macros

AproxT_Sin1           textequ <-1.666665971e-01>        ;sin(x), |x| <= pi/2: x + x*(Sin1*x^2 + ...)
AproxT_Sin2           textequ <8.333065547e-03>
AproxT_Sin3           textequ <-1.980952075e-04>
AproxT_Sin4           textequ <2.605590225e-06>
AproxT_SinQ1          textequ <-1.666665524e-01>        ;sin(x), |x| <= pi/4
AproxT_SinQ2          textequ <8.332154714e-03>
AproxT_SinQ3          textequ <-1.951445302e-04>
AproxT_CosQ1          textequ <4.166664556e-02>         ;cos(x), |x| <= pi/4: 1 - x^2/2 + CosQ1*x^4 + ...
AproxT_CosQ2          textequ <-1.388730831e-03>
AproxT_CosQ3          textequ <2.443220910e-05>
AproxT_Atn1           textequ <-3.333315253e-01>        ;atan(x), |x| <= 1: x + x*(Atn1*x^2 + ...)
AproxT_Atn2           textequ <1.999377310e-01>
AproxT_Atn3           textequ <-1.421105564e-01>
AproxT_Atn4           textequ <1.066600457e-01>
AproxT_Atn5           textequ <-7.552213967e-02>
AproxT_Atn6           textequ <4.321185499e-02>
AproxT_Atn7           textequ <-1.636792347e-02>
AproxT_Atn8           textequ <2.920691157e-03>
AproxT_Asn1           textequ <1.666675508e-01>         ;asin(x), |x| <= 1/2: x + x*(Asn1*x^2 + ...)
AproxT_Asn2           textequ <7.495207340e-02>
AproxT_Asn3           textequ <4.548276961e-02>
AproxT_Asn4           textequ <2.411357872e-02>
AproxT_Asn5           textequ <4.228585958e-02>
AproxT_Exp1           textequ <4.999999404e-01>         ;e^x, |x| <= ln(2)/2: 1 + x + Exp1*x^2 + ...
AproxT_Exp2           textequ <1.666651964e-01>
AproxT_Exp3           textequ <4.166839272e-02>
AproxT_Exp4           textequ <8.368755691e-03>
AproxT_Exp5           textequ <1.381451730e-03>
AproxT_Ex21           textequ <6.931470037e-01>         ;2^x, |x| <= 1/2: 1 + Ex21*x + ...
AproxT_Ex22           textequ <2.402224243e-01>
AproxT_Ex23           textequ <5.550733581e-02>
AproxT_Ex24           textequ <9.671512991e-03>
AproxT_Ex25           textequ <1.326472731e-03>
AproxT_Log1           textequ <6.666677594e-01>         ;ln(x): 2*s + s*(Log1*s^2 + ...), s = (x - 1)/(x + 1)
AproxT_Log2           textequ <3.997757137e-01>
AproxT_Log3           textequ <2.987104952e-01>
AproxT_Lg21           textequ <2.885390043e+00>         ;log2(x): s*(Lg21 + Lg22*s^2 + ...)
AproxT_Lg22           textequ <9.617988467e-01>
AproxT_Lg23           textequ <5.767142773e-01>
AproxT_Lg24           textequ <4.317382276e-01>
AproxT_Lnp1           textequ <3.333333135e-01>         ;ln(1 + x): x - x^2/2 + x^3*(Lnp1 + Lnp2*x + ...)
AproxT_Lnp2           textequ <-2.500081956e-01>
AproxT_Lnp3           textequ <2.000122666e-01>
AproxT_Lnp4           textequ <-1.662335694e-01>
AproxT_Lnp5           textequ <1.420175731e-01>
AproxT_Lnp6           textequ <-1.316018254e-01>
AproxT_Lnp7           textequ <1.276157647e-01>
AproxT_Lnp8           textequ <-7.634496689e-02>

; ==================================================================================================
;    Basic macros
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      $$aData
; Purpose:    Create a constant, if it is not there yet.
; Arguments:  Arg1: Name of the constant.
;             Arg2: REAL4 or REAL8.
;             Arg3: 1, 4 or 8 times the same value.

$$aData macro Name:req, Type:req, Count:req
  ifndef AproxK_&Type&Count&_&Name
    AproxData segment align(32) readonly 'CONST'
    align Count*sizeof(Type)
    AproxK_&Type&Count&_&Name Type Count dup(AproxT_&Name)
    AproxData ends
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aV
; Purpose:    Instruction with 2 xmm registers.
; Arguments:  Arg1: Instruction without suffix.
;             Arg2: ps = 4 values, ss = 1 value.
;             Arg3: Destination register number.
;             Arg4: Source register number.

$$aV macro Op:req, Sfx:req, Dst:req, Src:req
  Op&Sfx xmm&Dst, xmm&Src
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aC
; Purpose:    Instruction with an xmm register and a constant.
; Arguments:  Arg1: Instruction without suffix.
;             Arg2: ps = 4 values, ss = 1 value, d = 4 integers.
;             Arg3: Destination register number.
;             Arg4: Name of the constant.

$$aC macro Op:req, Sfx:req, Dst:req, Name:req
  $$aData Name, REAL4, 4
  ifidn <Sfx>, <ss>
    Op&Sfx xmm&Dst, REAL4 ptr AproxK_REAL44_&Name
  else
    Op&Sfx xmm&Dst, XMMWORD ptr AproxK_REAL44_&Name
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aLoad
; Purpose:    Load a constant into an xmm register.
; Arguments:  Arg1: ps or ss.
;             Arg2: Destination register number.
;             Arg3: Name of the constant.

$$aLoad macro Sfx:req, Dst:req, Name:req
  ifidn <Sfx>, <ss>
    $$aC mov, ss, Dst, Name
  else
    $$aC mova, ps, Dst, Name
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aPoly
; Purpose:    Polynomial: Dst = Cn*Z^(n-1) + ... + C2*Z + C1.
; Arguments:  Arg1: ps or ss.
;             Arg2: Destination register number.
;             Arg3: Register number of Z.
;             Arg4: Name of the constants without the number.
;             Arg5: Number of coefficients.

$$aPoly macro Sfx:req, Dst:req, Z:req, Name:req, Count:req
  $$aIndex = Count
  %$$aLoad Sfx, Dst, Name&%$$aIndex
  repeat Count - 1
    $$aIndex = $$aIndex - 1
    $$aV mul, Sfx, Dst, Z
    %$$aC add, Sfx, Dst, Name&%$$aIndex
  endm
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$aReduce
; Purpose:    X = X - N*(A + B + C). 3 steps keep the accuracy, N*A and N*B have no rounding error.
; Arguments:  Arg1: ps or ss.
;             Arg2: Register number of X.
;             Arg3: Register number of N, it is destroyed.
;             Arg4: Auxiliary register number.
;             Arg5: Name of the constants without the letter.

$$aReduce macro Sfx:req, X:req, N:req, Aux:req, Name:req
  movaps xmm&Aux, xmm&N
  $$aC mul, Sfx, Aux, Name&A
  $$aV sub, Sfx, X, Aux
  movaps xmm&Aux, xmm&N
  $$aC mul, Sfx, Aux, Name&B
  $$aV sub, Sfx, X, Aux
  $$aC mul, Sfx, N, Name&C
  $$aV sub, Sfx, X, N
endm
