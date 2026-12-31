; ==================================================================================================
; Title:      FFTx_SIMD.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    FFT kernels for SSE2 and AVX.
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             This file is included twice. Before including it, define
;               FFT_ISA: name of the instruction set used in the procedure names, SSE2 or AVX.
;               FFT_VW:  complex numbers per register, 2 (xmm) or 4 (ymm).
;             Bitness independent code. The radix 8 kernels use 16 registers in 64 bit.
;             The AVX code needs only AVX, neither AVX2 nor FMA.
;             See FFTx.inc for the description of the algorithm.
; ==================================================================================================


FFT_VB = FFT_VW*sizeof(FFT_COMPLEX)                     ;Bytes per register

; ==================================================================================================
;    Registers are passed as numbers: fvAdd 0, 1, 2 means V0 = V1 + V2
; ==================================================================================================

ifndef fvLoad

fvLoad macro Dst:req, Mem:vararg
  if FFT_VW eq 4
    vmovups ymm&Dst, YMMWORD ptr Mem
  else
    movups xmm&Dst, XMMWORD ptr Mem
  endif
endm

fvStore macro Src:req, Mem:vararg
  if FFT_VW eq 4
    vmovups YMMWORD ptr Mem, ymm&Src
  else
    movups XMMWORD ptr Mem, xmm&Src
  endif
endm

fvMove macro Dst:req, Src:req
  if FFT_VW eq 4
    vmovaps ymm&Dst, ymm&Src
  else
    movaps xmm&Dst, xmm&Src
  endif
endm

fvZero macro Dst:req
  if FFT_VW eq 4
    vxorps ymm&Dst, ymm&Dst, ymm&Dst
  else
    xorps xmm&Dst, xmm&Dst
  endif
endm

fvAdd macro Dst:req, SrcA:req, SrcB:req
  if FFT_VW eq 4
    vaddps ymm&Dst, ymm&SrcA, ymm&SrcB
  else
    if Dst eq SrcA
      addps xmm&Dst, xmm&SrcB
    elseif Dst eq SrcB
      addps xmm&Dst, xmm&SrcA
    else
      movaps xmm&Dst, xmm&SrcA
      addps xmm&Dst, xmm&SrcB
    endif
  endif
endm

fvSub macro Dst:req, SrcA:req, SrcB:req                 ;;Dst and SrcB must be different
  if Dst eq SrcB
    .err <fvSub: Dst = SrcB>
  endif
  if FFT_VW eq 4
    vsubps ymm&Dst, ymm&SrcA, ymm&SrcB
  else
    if Dst ne SrcA
      movaps xmm&Dst, xmm&SrcA
    endif
    subps xmm&Dst, xmm&SrcB
  endif
endm

fvMulMem macro Dst:req, Src:req, Mem:vararg             ;;Aligned memory operand
  if FFT_VW eq 4
    vmulps ymm&Dst, ymm&Src, YMMWORD ptr Mem
  else
    if Dst ne Src
      movaps xmm&Dst, xmm&Src
    endif
    mulps xmm&Dst, XMMWORD ptr Mem
  endif
endm

fvButterfly macro Sum:req, SrcA:req, SrcB:req           ;;Sum = A + B, A = A - B, B is unchanged
  if FFT_VW eq 4
    vaddps ymm&Sum, ymm&SrcA, ymm&SrcB
    vsubps ymm&SrcA, ymm&SrcA, ymm&SrcB
  else
    movaps xmm&Sum, xmm&SrcA
    addps xmm&Sum, xmm&SrcB
    subps xmm&SrcA, xmm&SrcB
  endif
endm

fvSwap macro Dst:req, Src:req                           ;;Exchange real and imaginary parts
  if FFT_VW eq 4
    vpermilps ymm&Dst, ymm&Src, 0B1h
  else
    if Dst ne Src
      movaps xmm&Dst, xmm&Src
    endif
    shufps xmm&Dst, xmm&Dst, 0B1h
  endif
endm

fvRotate macro Dst:req, Src:req                         ;;Dst = -j*Src
  fvSwap Dst, Src
  if FFT_VW eq 4
    vxorps ymm&Dst, ymm&Dst, YMMWORD ptr Fft_NegOdd
  else
    xorps xmm&Dst, XMMWORD ptr Fft_NegOdd
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fvTwiddle
; Purpose:    V = V*w (forward) or V = V*conj(w) (inverse).
; Arguments:  Arg1: Register.
;             Arg2: Auxiliar register.
;             Arg3: Auxiliar register.
;             Arg4: F = forward, I = inverse.
;             Arg5: Pass = one w for all values, First = individual ones.
;             Arg6: Address of w: Pass:  4*(Re), 2*(-Im, Im)
;                                 First: FFT_VW*(Re, Re), FFT_VW*(-Im, Im)

fvTwiddle macro Reg:req, Aux1:req, Aux2:req, Dir:req, Stage:req, Address:req
  fvSwap Aux1, Reg
  if FFT_VW eq 4
    ifidn <Stage>, <Pass>
      vbroadcastf128 ymm&Aux2, XMMWORD ptr [Address]
      vmulps ymm&Reg, ymm&Reg, ymm&Aux2
      vbroadcastf128 ymm&Aux2, XMMWORD ptr [Address + 16]
      vmulps ymm&Aux1, ymm&Aux1, ymm&Aux2
    else
      vmulps ymm&Reg, ymm&Reg, YMMWORD ptr [Address]
      vmulps ymm&Aux1, ymm&Aux1, YMMWORD ptr [Address + 32]
    endif
    ifidn <Dir>, <F>
      vaddps ymm&Reg, ymm&Reg, ymm&Aux1
    else
      vsubps ymm&Reg, ymm&Reg, ymm&Aux1
    endif
  else
    mulps xmm&Reg, XMMWORD ptr [Address]
    mulps xmm&Aux1, XMMWORD ptr [Address + 16]
    ifidn <Dir>, <F>
      addps xmm&Reg, xmm&Aux1
    else
      subps xmm&Reg, xmm&Aux1
    endif
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macros:     fvLoadK, fvStoreK
; Purpose:    Load from [xsi + Index*xbx] or store to [xdi + Index*xcx]. xax is changed.

fvAddressK macro Base:req, Step:req, Index:req
  if Index eq 0
    FftAdr textequ <[Base]>
  elseif Index eq 1
    FftAdr textequ <[Base + Step]>
  elseif Index eq 2
    FftAdr textequ <[Base + 2*Step]>
  elseif Index eq 3
    lea xax, [Base + Step]
    FftAdr textequ <[xax + 2*Step]>
  elseif Index eq 4
    FftAdr textequ <[Base + 4*Step]>
  elseif Index eq 5
    lea xax, [Base + Step]
    FftAdr textequ <[xax + 4*Step]>
  elseif Index eq 6
    lea xax, [Base + 2*Step]
    FftAdr textequ <[xax + 4*Step]>
  else
    lea xax, [Base + 2*Step]
    add xax, Step
    FftAdr textequ <[xax + 4*Step]>
  endif
endm

fvLoadK macro Dst:req, Index:req
  fvAddressK xsi, xbx, Index
  if FFT_VW eq 4
    vmovups ymm&Dst, YMMWORD ptr FftAdr
  else
    movups xmm&Dst, XMMWORD ptr FftAdr
  endif
endm

fvStoreK macro Src:req, Index:req
  fvAddressK xdi, xcx, Index
  if FFT_VW eq 4
    vmovups YMMWORD ptr FftAdr, ymm&Src
  else
    movups XMMWORD ptr FftAdr, xmm&Src
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fvScatter
; Purpose:    Store each complex number of a register separately, Step BYTEs apart.
; Note:       The register is changed.

fvScatter macro Src:req, Aux:req, Base:req, Step:req
  if FFT_VW eq 4
    vextractf128 xmm&Aux, ymm&Src, 1
    vmovlps QWORD ptr [Base], xmm&Src
    vmovhps QWORD ptr [Base + Step], xmm&Src
    vmovlps QWORD ptr [Base + 2*Step], xmm&Aux
    vmovhps QWORD ptr [Base + 3*Step], xmm&Aux
  else
    movlps QWORD ptr [Base], xmm&Src
    movhps QWORD ptr [Base + Step], xmm&Src
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fvOut
; Purpose:    Multiply a result of a butterfly by its twiddle factor and store it.
; Arguments:  Arg1: Register.
;             Arg2: Auxiliar register.
;             Arg3: Auxiliar register.
;             Arg4: Radix.
;             Arg5: Index of the forward transform. The inverse transform is the forward one with the
;                   indices running backwards.
;             Arg6: F or I.
;             Arg7: Pass or First.
;             Arg8: 0 = all twiddle factors are 1.

fvOut macro Reg:req, Aux1:req, Aux2:req, Radix:req, Index:req, Dir:req, Stage:req, Twiddles:req
  ifidn <Dir>, <F>
    $$Out = Index
  else
    $$Out = (Radix - Index) mod Radix
  endif
  if (Twiddles ne 0) and ($$Out ne 0)
    ifidn <Stage>, <Pass>
      fvTwiddle Reg, Aux1, Aux2, Dir, Stage, xdx + ($$Out - 1)*32
    else
      fvTwiddle Reg, Aux1, Aux2, Dir, Stage, xdx + ($$Out - 1)*2*FFT_VB
    endif
  endif
  ifidn <Stage>, <Pass>
    fvStoreK Reg, $$Out
  else
    fvScatter Reg, Aux1, xdi + $$Out*8, Radix*8
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fvTranspose4
; Purpose:    Store 4 registers with the values of one index each as rows with 4 indices each.
; Arguments:  Arg1-4: Registers, changed.
;             Arg5-7: Auxiliar registers.
;             Arg8: Address.
;             Arg9: Distance between rows in BYTEs.

fvTranspose4 macro R0:req, R1:req, R2:req, R3:req, T0:req, T1:req, T2:req, Address:req, Step:req
  if FFT_VW eq 4
    vunpcklpd ymm&T0, ymm&R0, ymm&R1
    vunpckhpd ymm&T1, ymm&R0, ymm&R1
    vunpcklpd ymm&T2, ymm&R2, ymm&R3
    vunpckhpd ymm&R3, ymm&R2, ymm&R3
    vperm2f128 ymm&R0, ymm&T0, ymm&T2, 20h
    vperm2f128 ymm&R1, ymm&T1, ymm&R3, 20h
    vperm2f128 ymm&T0, ymm&T0, ymm&T2, 31h
    vperm2f128 ymm&T1, ymm&T1, ymm&R3, 31h
    vmovups YMMWORD ptr [Address], ymm&R0
    vmovups YMMWORD ptr [Address + Step], ymm&R1
    vmovups YMMWORD ptr [Address + 2*Step], ymm&T0
    vmovups YMMWORD ptr [Address + 3*Step], ymm&T1
  else
    movaps xmm&T0, xmm&R0
    unpcklpd xmm&T0, xmm&R1
    unpckhpd xmm&R0, xmm&R1
    movaps xmm&T1, xmm&R2
    unpcklpd xmm&T1, xmm&R3
    unpckhpd xmm&R2, xmm&R3
    movups XMMWORD ptr [Address], xmm&T0
    movups XMMWORD ptr [Address + 16], xmm&T1
    movups XMMWORD ptr [Address + Step], xmm&R0
    movups XMMWORD ptr [Address + Step + 16], xmm&R2
  endif
endm

; ==================================================================================================
;    Butterflies
; ==================================================================================================
; Source: [xsi + k*xbx], destination: [xdi + k*xcx], xdx -> twiddle factors.

fvBody2 macro Dir:req, Stage:req, Twiddles:req
  fvLoadK 0, 0
  fvLoadK 1, 1
  fvButterfly 2, 0, 1
  fvOut 2, 1, 3, 2, 0, Dir, Stage, Twiddles
  fvOut 0, 1, 3, 2, 1, Dir, Stage, Twiddles
endm

fvBody3 macro Dir:req, Stage:req, Twiddles:req
  fvLoadK 0, 0                                          ;;a
  fvLoadK 1, 1                                          ;;b
  fvLoadK 2, 2                                          ;;c
  fvButterfly 3, 1, 2                                   ;;V3 = b + c, V1 = b - c
  fvAdd 4, 0, 3                                         ;;y0
  fvMulMem 3, 3, Fft_NegHalf
  fvAdd 0, 0, 3                                         ;;a - (b + c)/2
  fvRotate 1, 1
  fvMulMem 1, 1, Fft_Sin60
  fvButterfly 2, 0, 1
  fvOut 4, 1, 3, 3, 0, Dir, Stage, Twiddles
  fvOut 2, 1, 3, 3, 1, Dir, Stage, Twiddles
  fvOut 0, 1, 3, 3, 2, Dir, Stage, Twiddles
endm

fvBody4 macro Dir:req, Stage:req, Twiddles:req
  fvLoadK 0, 0                                          ;;a
  fvLoadK 1, 1                                          ;;b
  fvLoadK 2, 2                                          ;;c
  fvLoadK 3, 3                                          ;;d
  fvButterfly 4, 0, 2                                   ;;V4 = a + c, V0 = a - c
  fvButterfly 5, 1, 3                                   ;;V5 = b + d, V1 = b - d
  fvButterfly 2, 4, 5                                   ;;V2 = y0, V4 = y2
  fvRotate 1, 1
  fvButterfly 3, 0, 1                                   ;;V3 = y1, V0 = y3
  ifidn <Stage>, <Pass>
    fvOut 2, 5, 6, 4, 0, Dir, Stage, Twiddles
    fvOut 3, 5, 6, 4, 1, Dir, Stage, Twiddles
    fvOut 4, 5, 6, 4, 2, Dir, Stage, Twiddles
    fvOut 0, 5, 6, 4, 3, Dir, Stage, Twiddles
  else
    fvTwiddle 4, 5, 6, Dir, First, xdx + 2*FFT_VB
    ifidn <Dir>, <F>
      fvTwiddle 3, 5, 6, Dir, First, xdx
      fvTwiddle 0, 5, 6, Dir, First, xdx + 4*FFT_VB
      fvTranspose4 2, 3, 4, 0, 5, 6, 7, xdi, 4*8
    else
      fvTwiddle 0, 5, 6, Dir, First, xdx
      fvTwiddle 3, 5, 6, Dir, First, xdx + 4*FFT_VB
      fvTranspose4 2, 0, 4, 3, 5, 6, 7, xdi, 4*8
    endif
  endif
endm

fvBody5 macro Dir:req, Stage:req, Twiddles:req
  fvLoadK 0, 0                                          ;;a
  fvLoadK 1, 1                                          ;;b
  fvLoadK 2, 2                                          ;;c
  fvLoadK 3, 3                                          ;;d
  fvLoadK 4, 4                                          ;;e
  fvButterfly 5, 1, 4                                   ;;V5 = b + e, V1 = b - e
  fvButterfly 6, 2, 3                                   ;;V6 = c + d, V2 = c - d
  fvAdd 7, 5, 6
  fvAdd 7, 7, 0
  fvOut 7, 3, 4, 5, 0, Dir, Stage, Twiddles             ;;y0
  fvMulMem 3, 5, Fft_Cos72
  fvMulMem 4, 6, Fft_Cos144
  fvAdd 3, 3, 4
  fvAdd 3, 3, 0                                         ;;V3 = a + (b + e)*cos72 + (c + d)*cos144
  fvMulMem 5, 5, Fft_Cos144
  fvMulMem 6, 6, Fft_Cos72
  fvAdd 5, 5, 6
  fvAdd 5, 5, 0                                         ;;V5 = a + (b + e)*cos144 + (c + d)*cos72
  fvMulMem 4, 1, Fft_Sin72
  fvMulMem 0, 2, Fft_Sin144
  fvAdd 4, 4, 0
  fvRotate 4, 4                                         ;;V4 = -j*((b - e)*sin72 + (c - d)*sin144)
  fvMulMem 1, 1, Fft_Sin144
  fvMulMem 2, 2, Fft_Sin72
  fvSub 1, 1, 2
  fvRotate 1, 1                                         ;;V1 = -j*((b - e)*sin144 - (c - d)*sin72)
  fvButterfly 0, 3, 4                                   ;;V0 = y1, V3 = y4
  fvButterfly 6, 5, 1                                   ;;V6 = y2, V5 = y3
  fvOut 0, 1, 2, 5, 1, Dir, Stage, Twiddles
  fvOut 6, 1, 2, 5, 2, Dir, Stage, Twiddles
  fvOut 5, 1, 2, 5, 3, Dir, Stage, Twiddles
  fvOut 3, 1, 2, 5, 4, Dir, Stage, Twiddles
endm

if TARGET_BITNESS eq 64

fvBody8 macro Dir:req, Stage:req, Twiddles:req
  for Index, <0, 1, 2, 3, 4, 5, 6, 7>
    fvLoadK Index, Index
  endm
  fvButterfly 8, 0, 4                                   ;;V8 = a0 + a4, V0 = a0 - a4
  fvButterfly 9, 1, 5                                   ;;V9 = a1 + a5, V1 = a1 - a5
  fvButterfly 10, 2, 6                                  ;;V10 = a2 + a6, V2 = a2 - a6
  fvButterfly 11, 3, 7                                  ;;V11 = a3 + a7, V3 = a3 - a7

  fvButterfly 5, 8, 10                                  ;;Even indices: butterfly of the sums
  fvButterfly 6, 9, 11
  fvButterfly 7, 5, 6                                   ;;V7 = y0, V5 = y4
  fvRotate 9, 9
  fvButterfly 10, 8, 9                                  ;;V10 = y2, V8 = y6

  fvRotate 4, 1                                         ;;Odd indices: rotate the differences
  fvAdd 1, 1, 4
  fvMulMem 1, 1, Fft_Sin45                              ;;V1*w8^1
  fvRotate 2, 2                                         ;;V2*w8^2
  fvRotate 4, 3
  fvSub 4, 4, 3
  fvMulMem 4, 4, Fft_Sin45                              ;;V3*w8^3
  fvButterfly 3, 0, 2
  fvButterfly 6, 1, 4
  fvButterfly 2, 3, 6                                   ;;V2 = y1, V3 = y5
  fvRotate 1, 1
  fvButterfly 4, 0, 1                                   ;;V4 = y3, V0 = y7
  ifidn <Stage>, <Pass>
    fvOut 7,  1, 6, 8, 0, Dir, Stage, Twiddles
    fvOut 2,  1, 6, 8, 1, Dir, Stage, Twiddles
    fvOut 10, 1, 6, 8, 2, Dir, Stage, Twiddles
    fvOut 4,  1, 6, 8, 3, Dir, Stage, Twiddles
    fvOut 5,  1, 6, 8, 4, Dir, Stage, Twiddles
    fvOut 3,  1, 6, 8, 5, Dir, Stage, Twiddles
    fvOut 8,  1, 6, 8, 6, Dir, Stage, Twiddles
    fvOut 0,  1, 6, 8, 7, Dir, Stage, Twiddles
  else
    fvTwiddle 5, 1, 6, Dir, First, xdx + 6*FFT_VB
    ifidn <Dir>, <F>
      fvTwiddle 2,  1, 6, Dir, First, xdx
      fvTwiddle 10, 1, 6, Dir, First, xdx + 2*FFT_VB
      fvTwiddle 4,  1, 6, Dir, First, xdx + 4*FFT_VB
      fvTwiddle 3,  1, 6, Dir, First, xdx + 8*FFT_VB
      fvTwiddle 8,  1, 6, Dir, First, xdx + 10*FFT_VB
      fvTwiddle 0,  1, 6, Dir, First, xdx + 12*FFT_VB
      fvTranspose4 7, 2, 10, 4, 1, 6, 9, xdi, 8*8
      fvTranspose4 5, 3, 8, 0, 1, 6, 9, xdi + 4*8, 8*8
    else
      fvTwiddle 0,  1, 6, Dir, First, xdx
      fvTwiddle 8,  1, 6, Dir, First, xdx + 2*FFT_VB
      fvTwiddle 3,  1, 6, Dir, First, xdx + 4*FFT_VB
      fvTwiddle 4,  1, 6, Dir, First, xdx + 8*FFT_VB
      fvTwiddle 10, 1, 6, Dir, First, xdx + 10*FFT_VB
      fvTwiddle 2,  1, 6, Dir, First, xdx + 12*FFT_VB
      fvTranspose4 7, 0, 8, 3, 1, 6, 9, xdi, 8*8
      fvTranspose4 5, 4, 10, 2, 1, 6, 9, xdi + 4*8, 8*8
    endif
  endif
endm

else

fvBody8 macro Dir:req, Stage:req, Twiddles:req          ;;8 registers, esp -> aligned buffer
  for Index, <0, 1, 2, 3>
    fvLoadK 0, Index
    fvLoadK 1, %(Index + 4)
    fvButterfly 2, 0, 1
    fvStore 2, [esp + Index*FFT_VB]                     ;;Sums
    fvStore 0, [esp + (Index + 4)*FFT_VB]               ;;Differences
  endm

  for Index, <0, 1, 2, 3>                               ;;Even indices
    fvLoad Index, [esp + Index*FFT_VB]
  endm
  fvButterfly 4, 0, 2
  fvButterfly 5, 1, 3
  fvButterfly 2, 4, 5
  fvRotate 1, 1
  fvButterfly 3, 0, 1
  fvOut 2, 5, 6, 8, 0, Dir, Stage, Twiddles
  fvOut 3, 5, 6, 8, 2, Dir, Stage, Twiddles
  fvOut 4, 5, 6, 8, 4, Dir, Stage, Twiddles
  fvOut 0, 5, 6, 8, 6, Dir, Stage, Twiddles

  for Index, <0, 1, 2, 3>                               ;;Odd indices
    fvLoad Index, [esp + (Index + 4)*FFT_VB]
  endm
  fvRotate 4, 1
  fvAdd 1, 1, 4
  fvMulMem 1, 1, Fft_Sin45
  fvRotate 2, 2
  fvRotate 4, 3
  fvSub 4, 4, 3
  fvMulMem 4, 4, Fft_Sin45
  fvButterfly 5, 0, 2
  fvButterfly 6, 1, 4
  fvButterfly 2, 5, 6
  fvRotate 1, 1
  fvButterfly 3, 0, 1
  fvOut 2, 4, 6, 8, 1, Dir, Stage, Twiddles
  fvOut 3, 4, 6, 8, 3, Dir, Stage, Twiddles
  fvOut 5, 4, 6, 8, 5, Dir, Stage, Twiddles
  fvOut 0, 4, 6, 8, 7, Dir, Stage, Twiddles
endm

endif

; ==================================================================================================
;    Prologue and epilogue
; ==================================================================================================

fvEnter macro Radix:req                                 ;;Save the non-volatile registers
  if TARGET_BITNESS eq 64
    if FFT_VW eq 4
      vmovups Saved[0], xmm6
      vmovups Saved[16], xmm7
      if Radix eq 8
        vmovups Saved[32], xmm8
        vmovups Saved[48], xmm9
        vmovups Saved[64], xmm10
        vmovups Saved[80], xmm11
      endif
    else
      movups Saved[0], xmm6
      movups Saved[16], xmm7
      if Radix eq 8
        movups Saved[32], xmm8
        movups Saved[48], xmm9
        movups Saved[64], xmm10
        movups Saved[80], xmm11
      endif
    endif
  elseif Radix eq 8
    mov Saved, esp
    sub esp, 8*FFT_VB
    and esp, -32
  endif
endm

fvLeave macro Radix:req
  if FFT_VW eq 4
    vzeroupper
  endif
  if TARGET_BITNESS eq 64
    movups xmm6, Saved[0]
    movups xmm7, Saved[16]
    if Radix eq 8
      movups xmm8, Saved[32]
      movups xmm9, Saved[48]
      movups xmm10, Saved[64]
      movups xmm11, Saved[80]
    endif
  elseif Radix eq 8
    mov esp, Saved
  endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fvMakePass
; Purpose:    Create a procedure for all stages except the first one.
; Procedure:  Fft_ISA_PassRadixDir
; Arguments:  Arg1: -> FFT_STAGE.
;             Arg2: -> Source.
;             Arg3: -> Destination.
;             Arg4: -> Auxiliar buffer.
; Return:     Nothing.
; Note:       If the stride is no multiple of FFT_VW, the last register of a group overlaps the
;             preceding one.

fvMakePass macro Isa:req, Radix:req, Dir:req
  align ALIGN_CODE
  Fft_&Isa&_Pass&Radix&&Dir& proc uses xbx xdi xsi pStage:POINTER, pSrc:POINTER, pDst:POINTER, pAux:POINTER
    local dCount:DWORD, pEnd:POINTER, xAdvance:XWORD
    if TARGET_BITNESS eq 64
      local Saved[6]:XMMWORD
    else
      local Saved:DWORD
    endif

    mov xsi, pSrc
    mov xdi, pDst
    mov xax, pStage
    mov xdx, [xax].FFT_STAGE.pTwiddles
    mov ecx, [xax].FFT_STAGE.dStride
    mov ebx, [xax].FFT_STAGE.dGroups
    mov dCount, ebx
    shl xcx, 3                                          ;;Distance between results
    imul xbx, xcx                                       ;;Distance between operands
    imul xax, xcx, Radix - 1
    mov xAdvance, xax
    lea xax, [xsi + xcx - FFT_VB]
    mov pEnd, xax
    fvEnter Radix

    align ALIGN_CODE
  @@Unity:                                              ;;Group 0, all twiddle factors are 1
    fvBody&Radix Dir, Pass, 0
    add xsi, FFT_VB
    add xdi, FFT_VB
    cmp xsi, pEnd
    jbe @@Unity
    mov xax, xsi
    sub xax, pEnd
    cmp xax, FFT_VB
    je @F
    sub xsi, xax
    sub xdi, xax
    jmp @@Unity
  @@:
    dec dCount
    jz @@Exit
    align ALIGN_CODE
  @@Group:
    add xdi, xAdvance
    add pEnd, xcx
    align ALIGN_CODE
  @@Next:
    fvBody&Radix Dir, Pass, 1
    add xsi, FFT_VB
    add xdi, FFT_VB
    cmp xsi, pEnd
    jbe @@Next
    mov xax, xsi
    sub xax, pEnd
    cmp xax, FFT_VB
    jne @@Overlap
    add xdx, (Radix - 1)*32
    dec dCount
    jnz @@Group
  @@Exit:
    fvLeave Radix
    ret
  @@Overlap:
    sub xsi, xax
    sub xdi, xax
    jmp @@Next
  Fft_&Isa&_Pass&Radix&&Dir& endp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fvMakeFirst
; Purpose:    Create a procedure for the first stage (stride 1).
; Procedure:  Fft_ISA_FirstRadixDir
; Arguments:  See fvMakePass.
; Return:     Nothing.

fvMakeFirst macro Isa:req, Radix:req, Dir:req
  align ALIGN_CODE
  Fft_&Isa&_First&Radix&&Dir& proc uses xbx xdi xsi pStage:POINTER, pSrc:POINTER, pDst:POINTER, pAux:POINTER
    if TARGET_BITNESS eq 64
      local Saved[6]:XMMWORD
    else
      local Saved:DWORD
    endif

    mov xsi, pSrc
    mov xdi, pDst
    mov xax, pStage
    mov xdx, [xax].FFT_STAGE.pTwiddles
    mov ebx, [xax].FFT_STAGE.dGroups
    shl xbx, 3                                          ;;Distance between operands
    lea xcx, [xsi + xbx - FFT_VB]                       ;;Last register
    fvEnter Radix
    align ALIGN_CODE
  @@Next:
    fvBody&Radix Dir, First, 1
    add xdx, (Radix - 1)*2*FFT_VB
    add xsi, FFT_VB
    add xdi, Radix*FFT_VB
    cmp xsi, xcx
    jbe @@Next
    mov xax, xsi
    sub xax, xcx
    cmp xax, FFT_VB
    je @F
    sub xsi, xax                                        ;;Overlap the preceding register
    imul xax, xax, Radix
    sub xdi, xax
    jmp @@Next
  @@:
    fvLeave Radix
    ret
  Fft_&Isa&_First&Radix&&Dir& endp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fvMakeOdd
; Purpose:    Create a procedure for any odd radix.
; Procedures: Fft_ISA_PassGDir, Fft_ISA_FirstGDir
; Arguments:  See fvMakePass.
; Return:     Nothing.
; Note:       With s(k) = x(k) + x(r-k), d(k) = x(k) - x(r-k), k = 1..(r-1)/2:
;               A = x(0) + Sum(s(k)*cos(2*pi*j*k/r)), B = Sum(d(k)*sin(2*pi*j*k/r))
;               y(j) = A - j*B, y(r-j) = A + j*B

fvMakeOdd macro Isa:req, Stage:req, Dir:req
  align ALIGN_CODE
  Fft_&Isa&_&Stage&G&Dir& proc uses xbx xdi xsi pStage:POINTER, pSrc:POINTER, pDst:POINTER, pAux:POINTER
    local dCount:DWORD, pEnd:POINTER, xAdvance:XWORD, xSrcStep:XWORD, xDstStep:XWORD
    local xRadix:XWORD, pTwiddles:POINTER, xTwiddles:XWORD, pMatrix:POINTER, pAuxEnd:POINTER
    local pTwLow:POINTER, pTwHigh:POINTER, xLane:XWORD
    if TARGET_BITNESS eq 64
      local Saved[6]:XMMWORD
    else
      local Saved:DWORD
    endif

    mov xsi, pSrc
    mov xdi, pDst
    mov xax, pStage
    m2m pTwiddles, [xax].FFT_STAGE.pTwiddles, xdx
    m2m pMatrix, [xax].FFT_STAGE.pMatrix, xdx
    mov edx, [xax].FFT_STAGE.dRadix
    mov xRadix, xdx
    mov ecx, [xax].FFT_STAGE.dStride
    mov ebx, [xax].FFT_STAGE.dGroups
    mov dCount, ebx
    shl xcx, 3
    mov xDstStep, xcx
    imul xbx, xcx
    mov xSrcStep, xbx
    lea xax, [xdx - 1]
    ifidn <Stage>, <Pass>
      imul xax, xcx
      mov xAdvance, xax
      lea xax, [xdx - 1]
      shl xax, 5
      mov xTwiddles, xax                                ;;BYTEs per group
      lea xax, [xsi + xcx - FFT_VB]
      mov pEnd, xax
    else
      imul xax, xax, 2*FFT_VB
      mov xTwiddles, xax                                ;;BYTEs per register
      lea xax, [8*xdx]
      mov xLane, xax                                    ;;Distance between results of a register
      lea xax, [xsi + xbx - FFT_VB]
      mov pEnd, xax
    endif
    dec xdx                                             ;;2*FFT_VB per pair of operands
    imul xdx, xdx, FFT_VB
    add xdx, pAux
    mov pAuxEnd, xdx
    fvEnter 2

    align ALIGN_CODE
  @@Next:
    fvLoad 0, [xsi]
    fvMove 1, 0
    mov xbx, xSrcStep
    lea xax, [xsi + xbx]
    mov xcx, xRadix
    dec xcx
    imul xcx, xbx
    add xcx, xsi
    mov xdx, pAux
  @@:
    fvLoad 2, [xax]
    fvLoad 3, [xcx]
    fvButterfly 4, 2, 3
    fvAdd 1, 1, 4
    fvStore 4, [xdx]                                    ;;s(k)
    fvStore 2, [xdx + FFT_VB]                           ;;d(k)
    add xax, xbx
    sub xcx, xbx
    add xdx, 2*FFT_VB
    cmp xdx, pAuxEnd
    jb @B

    mov xax, pTwiddles                                  ;;Prepare the pointers to the twiddle factors
    mov pTwLow, xax
    add xax, xTwiddles
    ifidn <Stage>, <Pass>
      sub xax, 32
      mov pTwHigh, xax
      fvStore 1, [xdi]                                  ;;y(0)
      mov xbx, xDstStep
    else
      sub xax, 2*FFT_VB
      mov pTwHigh, xax
      mov xcx, xLane
      if FFT_VW eq 4
        lea xax, [xcx + 2*xcx]
        vextractf128 xmm2, ymm1, 1
        vmovlps QWORD ptr [xdi], xmm1
        vmovhps QWORD ptr [xdi + xcx], xmm1
        vmovlps QWORD ptr [xdi + 2*xcx], xmm2
        vmovhps QWORD ptr [xdi + xax], xmm2
      else
        movlps QWORD ptr [xdi], xmm1
        movhps QWORD ptr [xdi + xcx], xmm1
      endif
      mov ebx, 8
    endif
    mov xax, xRadix                                     ;;xax = xdi + (r - 1)*step
    dec xax
    imul xax, xbx
    add xax, xdi
    mov pDst, xdi
    add xdi, xbx
    mov xcx, pMatrix
    align ALIGN_CODE
  @@Row:                                                ;;xdi -> y(j), xax -> y(r-j)
    mov xdx, pAux
    fvMove 1, 0
    fvZero 2
    align ALIGN_CODE
  @@:
    if FFT_VW eq 4
      vbroadcastf128 ymm3, XMMWORD ptr [xcx]
      vbroadcastf128 ymm4, XMMWORD ptr [xcx + 16]
      vmulps ymm3, ymm3, YMMWORD ptr [xdx]
      vmulps ymm4, ymm4, YMMWORD ptr [xdx + 32]
      vaddps ymm1, ymm1, ymm3
      vaddps ymm2, ymm2, ymm4
    else
      movaps xmm3, XMMWORD ptr [xcx]
      movaps xmm4, XMMWORD ptr [xcx + 16]
      mulps xmm3, XMMWORD ptr [xdx]
      mulps xmm4, XMMWORD ptr [xdx + 16]
      addps xmm1, xmm3
      addps xmm2, xmm4
    endif
    add xcx, 32
    add xdx, 2*FFT_VB
    cmp xdx, pAuxEnd
    jb @B
    fvRotate 2, 2
    ifidn <Dir>, <F>
      fvButterfly 3, 1, 2                               ;;V3 = y(j), V1 = y(r-j)
    else
      fvAdd 3, 1, 2
      fvSub 5, 1, 2
      fvMove 1, 3
      fvMove 3, 5
    endif
    mov xdx, pTwLow
    ifidn <Stage>, <Pass>
      fvTwiddle 3, 4, 5, Dir, Stage, xdx
      add pTwLow, 32
      mov xdx, pTwHigh
      fvTwiddle 1, 4, 5, Dir, Stage, xdx
      sub pTwHigh, 32
      fvStore 3, [xdi]
      fvStore 1, [xax]
    else
      fvTwiddle 3, 4, 5, Dir, Stage, xdx
      add pTwLow, 2*FFT_VB
      mov xdx, pTwHigh
      fvTwiddle 1, 4, 5, Dir, Stage, xdx
      sub pTwHigh, 2*FFT_VB
      mov xdx, xLane
      if FFT_VW eq 4
        vextractf128 xmm4, ymm3, 1
        vextractf128 xmm5, ymm1, 1
        vmovlps QWORD ptr [xdi + 2*xdx], xmm4
        vmovlps QWORD ptr [xax + 2*xdx], xmm5
        vmovlps QWORD ptr [xdi], xmm3
        vmovlps QWORD ptr [xax], xmm1
        vmovhps QWORD ptr [xdi + xdx], xmm3
        vmovhps QWORD ptr [xax + xdx], xmm1
        lea xdx, [xdx + 2*xdx]
        vmovhps QWORD ptr [xdi + xdx], xmm4
        vmovhps QWORD ptr [xax + xdx], xmm5
      else
        movlps QWORD ptr [xdi], xmm3
        movlps QWORD ptr [xax], xmm1
        movhps QWORD ptr [xdi + xdx], xmm3
        movhps QWORD ptr [xax + xdx], xmm1
      endif
    endif
    add xdi, xbx
    sub xax, xbx
    cmp xdi, xax
    jb @@Row
    mov xdi, pDst

    add xsi, FFT_VB
    ifidn <Stage>, <Pass>
      add xdi, FFT_VB
    else
      mov xax, xRadix
      imul xax, xax, FFT_VB
      add xdi, xax
      mov xax, xTwiddles
      add pTwiddles, xax
    endif
    cmp xsi, pEnd
    jbe @@Next
    mov xax, xsi
    sub xax, pEnd
    cmp xax, FFT_VB
    je @F
    sub xsi, xax                                        ;;Overlap the preceding register
    ifidn <Stage>, <First>
      imul xax, xRadix
    endif
    sub xdi, xax
    jmp @@Next
  @@:
    ifidn <Stage>, <Pass>
      mov xax, xTwiddles
      add pTwiddles, xax
      mov xax, xDstStep
      add pEnd, xax
      add xdi, xAdvance
      dec dCount
      jnz @@Next
    endif
    fvLeave 2
    ret
  Fft_&Isa&_&Stage&G&Dir& endp
endm

; ==================================================================================================
;    Blocks of FFT_BLOCK columns, used to split large transforms
; ==================================================================================================

; --------------------------------------------------------------------------------------------------
; Macro:      fvMakeTools
; Procedures: Fft_ISA_Gather:    Copy FFT_BLOCK columns of a matrix to a buffer.
;             Fft_ISA_Scatter:   Copy a buffer to FFT_BLOCK columns of a matrix, multiply by a factor.
;             Fft_ISA_Transpose: Copy a buffer to FFT_BLOCK rows of a matrix.
;             Fft_ISA_Scale:     Multiply complex numbers by a real factor.

fvMakeTools macro Isa:req
  align ALIGN_CODE
  Fft_&Isa&_Gather proc pDst:POINTER, pSrc:POINTER, xStep:XWORD, dRows:DWORD
    mov xax, pSrc
    mov xdx, pDst
    mov ecx, dRows
    align ALIGN_CODE
  @@:
    $$Pos = 0
    while $$Pos lt FFT_BLOCK*8
      fvLoad 0, [xax + $$Pos]
      fvLoad 1, [xax + $$Pos + FFT_VB]
      fvStore 0, [xdx + $$Pos]
      fvStore 1, [xdx + $$Pos + FFT_VB]
      $$Pos = $$Pos + 2*FFT_VB
    endm
    add xax, xStep
    add xdx, FFT_BLOCK*8
    dec ecx
    jnz @B
    if FFT_VW eq 4
      vzeroupper
    endif
    ret
  Fft_&Isa&_Gather endp

  align ALIGN_CODE
  Fft_&Isa&_Scatter proc uses xbx pDst:POINTER, pSrc:POINTER, xStep:XWORD, dRows:DWORD, pFactor:POINTER
    mov xax, pFactor
    if FFT_VW eq 4
      vbroadcastss ymm2, REAL4 ptr [xax]
    else
      movss xmm2, REAL4 ptr [xax]
      shufps xmm2, xmm2, 0
    endif
    mov xax, pSrc
    mov xdx, pDst
    mov xbx, xStep
    mov ecx, dRows
    align ALIGN_CODE
  @@:
    $$Pos = 0
    while $$Pos lt FFT_BLOCK*8
      if FFT_VW eq 4
        vmulps ymm0, ymm2, YMMWORD ptr [xax + $$Pos]
        vmulps ymm1, ymm2, YMMWORD ptr [xax + $$Pos + FFT_VB]
      else
        movaps xmm0, XMMWORD ptr [xax + $$Pos]
        movaps xmm1, XMMWORD ptr [xax + $$Pos + FFT_VB]
        mulps xmm0, xmm2
        mulps xmm1, xmm2
      endif
      fvStore 0, [xdx + $$Pos]
      fvStore 1, [xdx + $$Pos + FFT_VB]
      $$Pos = $$Pos + 2*FFT_VB
    endm
    add xax, FFT_BLOCK*8
    add xdx, xbx
    dec ecx
    jnz @B
    if FFT_VW eq 4
      vzeroupper
    endif
    ret
  Fft_&Isa&_Scatter endp

  align ALIGN_CODE
  Fft_&Isa&_Transpose proc pDst:POINTER, pSrc:POINTER, xStep:XWORD, dRows:DWORD
    mov xax, pSrc
    mov xdx, pDst
    mov ecx, dRows
    add ecx, FFT_BLOCK - 1
    shr ecx, $Log2(FFT_BLOCK)
    align ALIGN_CODE
  @@:
    $$Col = 0
    while $$Col lt FFT_BLOCK                            ;;Column of the source = row of the tile
      $$Row = 0
      while $$Row lt FFT_BLOCK
        $$Src = 8*(FFT_BLOCK*$$Row + $$Col)
        $$Dst = 8*(FFT_BLOCK*$$Col + $$Row)
        if FFT_VW eq 4
          vmovaps xmm0, XMMWORD ptr [xax + $$Src]
          vmovaps xmm1, XMMWORD ptr [xax + $$Src + FFT_BLOCK*8]
          vmovaps xmm2, XMMWORD ptr [xax + $$Src + 16]
          vmovaps xmm3, XMMWORD ptr [xax + $$Src + FFT_BLOCK*8 + 16]
          vinsertf128 ymm0, ymm0, XMMWORD ptr [xax + $$Src + 2*FFT_BLOCK*8], 1
          vinsertf128 ymm1, ymm1, XMMWORD ptr [xax + $$Src + 3*FFT_BLOCK*8], 1
          vinsertf128 ymm2, ymm2, XMMWORD ptr [xax + $$Src + 2*FFT_BLOCK*8 + 16], 1
          vinsertf128 ymm3, ymm3, XMMWORD ptr [xax + $$Src + 3*FFT_BLOCK*8 + 16], 1
          vunpcklpd ymm4, ymm0, ymm1
          vunpckhpd ymm5, ymm0, ymm1
          vunpcklpd ymm0, ymm2, ymm3
          vunpckhpd ymm1, ymm2, ymm3
          vmovaps YMMWORD ptr [xdx + $$Dst], ymm4
          vmovaps YMMWORD ptr [xdx + $$Dst + FFT_BLOCK*8], ymm5
          vmovaps YMMWORD ptr [xdx + $$Dst + 2*FFT_BLOCK*8], ymm0
          vmovaps YMMWORD ptr [xdx + $$Dst + 3*FFT_BLOCK*8], ymm1
        else
          movaps xmm0, XMMWORD ptr [xax + $$Src]
          movaps xmm1, XMMWORD ptr [xax + $$Src + FFT_BLOCK*8]
          movaps xmm2, xmm0
          unpcklpd xmm0, xmm1
          unpckhpd xmm2, xmm1
          movaps XMMWORD ptr [xdx + $$Dst], xmm0
          movaps XMMWORD ptr [xdx + $$Dst + FFT_BLOCK*8], xmm2
        endif
        $$Row = $$Row + FFT_VW
      endm
      $$Col = $$Col + FFT_VW
    endm
    add xax, FFT_BLOCK*FFT_BLOCK*8
    add xdx, xStep
    dec ecx
    jnz @B
    if FFT_VW eq 4
      vzeroupper
    endif
    ret
  Fft_&Isa&_Transpose endp

  align ALIGN_CODE
  Fft_&Isa&_Scale proc pDst:POINTER, dCount:DWORD, pFactor:POINTER
    mov xax, pFactor
    if FFT_VW eq 4
      vbroadcastss ymm2, REAL4 ptr [xax]
    else
      movss xmm2, REAL4 ptr [xax]
      shufps xmm2, xmm2, 0
    endif
    mov eax, dCount
    mov xdx, pDst
    mov ecx, eax
    sub ecx, 2*FFT_VW
    jb @@Rest
    align ALIGN_CODE
  @@:
    fvLoad 0, [xdx]
    fvLoad 1, [xdx + FFT_VB]
    if FFT_VW eq 4
      vmulps ymm0, ymm0, ymm2
      vmulps ymm1, ymm1, ymm2
    else
      mulps xmm0, xmm2
      mulps xmm1, xmm2
    endif
    fvStore 0, [xdx]
    fvStore 1, [xdx + FFT_VB]
    add xdx, 2*FFT_VB
    sub ecx, 2*FFT_VW
    jae @B
  @@Rest:
    add ecx, 2*FFT_VW
    jz @@Exit
  @@:
    if FFT_VW eq 4
      vmovsd xmm0, QWORD ptr [xdx]
      vmulps xmm0, xmm0, xmm2
      vmovlps QWORD ptr [xdx], xmm0
    else
      movq xmm0, QWORD ptr [xdx]
      mulps xmm0, xmm2
      movlps QWORD ptr [xdx], xmm0
    endif
    add xdx, 8
    dec ecx
    jnz @B
  @@Exit:
    if FFT_VW eq 4
      vzeroupper
    endif
    ret
  Fft_&Isa&_Scale endp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fvMakeMul
; Procedures: Fft_ISA_BlockTwiddleDir: Multiply the rows of a buffer by the twiddle factors that
;                                      connect both dimensions of a split transform.
;             Fft_ISA_MulDir:          D(k) = S(k)*T(k) or S(k)*conj(T(k)).

fvMakeMul macro Isa:req, Dir:req
  align ALIGN_CODE
  Fft_&Isa&_BlockTwiddle&Dir& proc pBuffer:POINTER, pInner:POINTER, pOuter:POINTER, dRows:DWORD
    ;;Row k, column q: w = Inner(k, q)*Outer(k)
    if TARGET_BITNESS eq 64
      local Saved[6]:XMMWORD
    else
      local Saved:DWORD
    endif

    fvEnter 2
    mov xcx, pInner
    mov xdx, pBuffer
    mov xax, pOuter
    align ALIGN_CODE
  @@:
    if FFT_VW eq 4
      vbroadcastss ymm6, REAL4 ptr [xax]
      vbroadcastss ymm7, REAL4 ptr [xax + 4]
      $$Pos = 0
      while $$Pos lt FFT_BLOCK*8
        ;;Forward: V*w = AddSub(V*Re, Swap(V)*Im)
        ;;Inverse: Swap(V*conj(w)) = AddSub(Swap(V)*Re, V*Im)
        vmovaps ymm0, YMMWORD ptr [xdx + $$Pos]
        vpermilps ymm1, ymm0, 0B1h
        vmovsldup ymm2, YMMWORD ptr [xcx + $$Pos]
        vmovshdup ymm3, YMMWORD ptr [xcx + $$Pos]
        ifidn <Dir>, <F>
          vmulps ymm0, ymm0, ymm2
          vmulps ymm1, ymm1, ymm3
          vaddsubps ymm0, ymm0, ymm1
        else
          vmulps ymm1, ymm1, ymm2
          vmulps ymm0, ymm0, ymm3
          vaddsubps ymm0, ymm1, ymm0
        endif
        vpermilps ymm1, ymm0, 0B1h
        vmulps ymm0, ymm0, ymm6
        vmulps ymm1, ymm1, ymm7
        vaddsubps ymm0, ymm0, ymm1
        ifidn <Dir>, <I>
          vpermilps ymm0, ymm0, 0B1h
        endif
        vmovaps YMMWORD ptr [xdx + $$Pos], ymm0
        $$Pos = $$Pos + FFT_VB
      endm
      add xcx, FFT_BLOCK*8
    else
      movss xmm6, REAL4 ptr [xax]
      movss xmm7, REAL4 ptr [xax + 4]
      shufps xmm6, xmm6, 0
      shufps xmm7, xmm7, 0
      xorps xmm7, XMMWORD ptr Fft_NegEven
      $$Pos = 0
      while $$Pos lt FFT_BLOCK*8
        fvLoad 0, [xdx + $$Pos]
        fvTwiddle 0, 1, 2, Dir, First, xcx + 2*$$Pos
        fvSwap 1, 0
        mulps xmm0, xmm6
        mulps xmm1, xmm7
        ifidn <Dir>, <F>
          fvAdd 0, 0, 1
        else
          fvSub 0, 0, 1
        endif
        fvStore 0, [xdx + $$Pos]
        $$Pos = $$Pos + FFT_VB
      endm
      add xcx, 2*FFT_BLOCK*8
    endif
    add xax, 8
    add xdx, FFT_BLOCK*8
    dec dRows
    jnz @B
    fvLeave 2
    ret
  Fft_&Isa&_BlockTwiddle&Dir& endp

  align ALIGN_CODE
  Fft_&Isa&_Mul&Dir& proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, pFactors:POINTER, dCount:DWORD
    mov xdi, pDst
    mov xsi, pSrc
    mov xbx, pFactors
    mov ecx, dCount
    if FFT_VW eq 4
      vmovaps ymm4, YMMWORD ptr Fft_NegEven
    else
      movaps xmm4, XMMWORD ptr Fft_NegEven
    endif
    sub ecx, FFT_VW
    jb @@Rest
    align ALIGN_CODE
  @@:
    fvLoad 0, [xsi]
    fvSwap 1, 0
    if FFT_VW eq 4
      vmovsldup ymm2, YMMWORD ptr [xbx]                 ;;Re, Re
      vmovshdup ymm3, YMMWORD ptr [xbx]                 ;;Im, Im
      vmulps ymm0, ymm0, ymm2
      vmulps ymm1, ymm1, ymm3
      vxorps ymm1, ymm1, ymm4
    else
      movups xmm2, XMMWORD ptr [xbx]
      movaps xmm3, xmm2
      shufps xmm2, xmm2, 0A0h
      shufps xmm3, xmm3, 0F5h
      mulps xmm0, xmm2
      mulps xmm1, xmm3
      xorps xmm1, xmm4
    endif
    ifidn <Dir>, <F>
      fvAdd 0, 0, 1
    else
      fvSub 0, 0, 1
    endif
    fvStore 0, [xdi]
    add xsi, FFT_VB
    add xbx, FFT_VB
    add xdi, FFT_VB
    sub ecx, FFT_VW
    jae @B
  @@Rest:
    if FFT_VW eq 4
      vzeroupper
    endif
    add ecx, FFT_VW
    jz @@Exit
  @@:
    movq xmm0, QWORD ptr [xsi]
    movq xmm2, QWORD ptr [xbx]
    movaps xmm1, xmm0
    shufps xmm1, xmm1, 0B1h
    movaps xmm3, xmm2
    shufps xmm2, xmm2, 0A0h
    shufps xmm3, xmm3, 0F5h
    mulps xmm0, xmm2
    mulps xmm1, xmm3
    xorps xmm1, xmm4
    ifidn <Dir>, <F>
      addps xmm0, xmm1
    else
      subps xmm0, xmm1
    endif
    movlps QWORD ptr [xdi], xmm0
    add xsi, 8
    add xbx, 8
    add xdi, 8
    dec ecx
    jnz @B
  @@Exit:
    ret
  Fft_&Isa&_Mul&Dir& endp
endm

endif                                                   ;fvLoad

; ==================================================================================================
;    Procedures and kernel table
; ==================================================================================================

FftMakeAll macro Isa:req, Narrow:req
  for Dir, <F, I>
    for Radix, <2, 3, 4, 5, 8>
      fvMakePass Isa, Radix, Dir
      fvMakeFirst Isa, Radix, Dir
    endm
    fvMakeOdd Isa, Pass, Dir
    fvMakeOdd Isa, First, Dir
    fvMakeMul Isa, Dir
  endm
  fvMakeTools Isa

  .const
  align @WordSize
  FftKernel_&Isa& label FFT_KERNEL
    DWORD FFT_VW, 0
    POINTER offset Narrow
    for Stage, <First, Pass>
      for Radix, <2, 3, 4, 5, 8, G>
        POINTER offset Fft_&Isa&_&Stage&&Radix&F, offset Fft_&Isa&_&Stage&&Radix&I
      endm
    endm
    POINTER offset Fft_&Isa&_BlockTwiddleF, offset Fft_&Isa&_BlockTwiddleI
    POINTER offset Fft_&Isa&_MulF, offset Fft_&Isa&_MulI
    POINTER offset Fft_&Isa&_Gather, offset Fft_&Isa&_Scatter
    POINTER offset Fft_&Isa&_Transpose, offset Fft_&Isa&_Scale
  .code
endm
