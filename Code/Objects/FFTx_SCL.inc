; ==================================================================================================
; Title:      FFTx_SCL.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Purpose:    FFT kernels, scalar code (FPU).
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;             Bitness independent code.
;             See FFTx.inc for the description of the algorithm.
; ==================================================================================================


; --------------------------------------------------------------------------------------------------
; Macro:      fsButterfly
; Purpose:    st(1) = A + B, st(0) = A - B.

fsButterfly macro MemA:req, MemB:req
  fld REAL4 ptr MemA
  fld st(0)
  fadd REAL4 ptr MemB
  fxch st(1)
  fsub REAL4 ptr MemB
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fsSumDiff
; Purpose:    st(0) = st(n) + st(0), st(n) = st(n) - st(0). No free register is needed.

fsSumDiff macro Index:req
  fsub st(Index), st(0)
  fadd st(0), st(0)
  fadd st(0), st(Index)
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fsOut
; Purpose:    Multiply a result by its twiddle factor, store and remove it.
; Arguments:  st(0) = Im, st(1) = Re, xdi -> result 0, xcx = distance, xdx -> twiddle factors (Re, Im).
;             See fvOut.

fsOut macro Radix:req, Index:req, Dir:req, Twiddles:req
  ifidn <Dir>, <F>
    $$Out = Index
  else
    $$Out = (Radix - Index) mod Radix
  endif
  if $$Out eq 0
    FftAdr textequ <xdi>
  elseif $$Out eq 1
    FftAdr textequ <xdi + xcx>
  elseif $$Out eq 2
    FftAdr textequ <xdi + 2*xcx>
  elseif $$Out eq 3
    lea xax, [xdi + xcx]
    FftAdr textequ <xax + 2*xcx>
  else
    FftAdr textequ <xdi + 4*xcx>
  endif
  if (Twiddles eq 0) or ($$Out eq 0)
    fstp REAL4 ptr [FftAdr + 4]
    fstp REAL4 ptr [FftAdr]
  else
    fld st(1)
    fmul REAL4 ptr [xdx + ($$Out - 1)*8]
    fld st(1)
    fmul REAL4 ptr [xdx + ($$Out - 1)*8 + 4]
    ifidn <Dir>, <F>
      fsubp st(1), st(0)                                ;;Re*wRe - Im*wIm
    else
      faddp st(1), st(0)
    endif
    fstp REAL4 ptr [FftAdr]
    fmul REAL4 ptr [xdx + ($$Out - 1)*8]
    fxch st(1)
    fmul REAL4 ptr [xdx + ($$Out - 1)*8 + 4]
    ifidn <Dir>, <F>
      faddp st(1), st(0)                                ;;Im*wRe + Re*wIm
    else
      fsubp st(1), st(0)
    endif
    fstp REAL4 ptr [FftAdr + 4]
  endif
endm

; ==================================================================================================
;    Butterflies
; ==================================================================================================
; Source: [xsi + k*xbx], destination: [xdi + k*xcx], xdx -> twiddle factors.
; All operands are read before the first result is stored, both may be the same memory.

fsBody2 macro Dir:req, Twiddles:req
  fsButterfly [xsi], [xsi + xbx]
  fsButterfly [xsi + 4], [xsi + xbx + 4]                ;;st = Im y1, Im y0, Re y1, Re y0
  fxch st(2)                                            ;;st = Re y1, Im y0, Im y1, Re y0
  fxch st(3)                                            ;;st = Re y0, Im y0, Im y1, Re y1
  fxch st(1)
  fsOut 2, 0, Dir, Twiddles
  fsOut 2, 1, Dir, Twiddles
endm

fsBody3 macro Dir:req, Twiddles:req
  fsButterfly [xsi + xbx], [xsi + 2*xbx]
  fsButterfly [xsi + xbx + 4], [xsi + 2*xbx + 4]        ;;st = Im d, Im s, Re d, Re s
  fld REAL4 ptr [xsi]
  fld st(4)
  fmul Fft_r8NegHalf
  fadd st(0), st(1)                                     ;;st = Re m, Re a, Im d, Im s, Re d, Re s
  fxch st(5)
  faddp st(1), st(0)
  fld REAL4 ptr [xsi + 4]                               ;;st = Im a, Re y0, Im d, Im s, Re d, Re m
  fxch st(1)
  fstp REAL4 ptr [xdi]                                  ;;st = Im a, Im d, Im s, Re d, Re m
  fld st(2)
  fmul Fft_r8NegHalf
  fadd st(0), st(1)                                     ;;st = Im m, Im a, Im d, Im s, Re d, Re m
  fxch st(3)
  faddp st(1), st(0)
  fstp REAL4 ptr [xdi + 4]                              ;;st = Im d, Im m, Re d, Re m
  fmul Fft_r8Sin60
  fxch st(2)
  fmul Fft_r8Sin60                                      ;;st = Re d, Im m, Im d, Re m
  fsub st(1), st(0)
  fadd st(0), st(0)
  fadd st(0), st(1)                                     ;;st = Im y2, Im y1, Im d, Re m
  fstp r8Im2
  fstp r8Im1
  fsSumDiff 1                                           ;;st = Re y1, Re y2
  fld r8Im1
  fsOut 3, 1, Dir, Twiddles
  fld r8Im2
  fsOut 3, 2, Dir, Twiddles
endm

fsBody4 macro Dir:req, Twiddles:req
  lea xax, [xsi + xbx]
  fsButterfly [xsi], [xsi + 2*xbx]
  fsButterfly [xax], [xax + 2*xbx]
  fsButterfly [xsi + 4], [xsi + 2*xbx + 4]
  fsButterfly [xax + 4], [xax + 2*xbx + 4]
  ;;st = Im bd-, Im bd+, Im ac-, Im ac+, Re bd-, Re bd+, Re ac-, Re ac+
  fsSumDiff 6
  fstp r8Re1                                            ;;Re y1 = Re ac- + Im bd-, st(5) = Re y3
  fsSumDiff 2
  fstp REAL4 ptr [xdi + 4]                              ;;Im y0 = Im ac+ + Im bd+, st(1) = Im y2
  fadd st(2), st(0)                                     ;;st(2) = Im y3 = Im ac- + Re bd-
  fadd st(0), st(0)
  fsub st(0), st(2)
  fstp r8Im1                                            ;;Im y1 = Im ac- - Re bd-
  fstp r8Im2
  fstp r8Im3                                            ;;st = Re bd+, Re y3, Re ac+
  fsSumDiff 2
  fstp REAL4 ptr [xdi]                                  ;;Re y0, st = Re y3, Re y2
  fxch st(1)
  fld r8Im2
  fsOut 4, 2, Dir, Twiddles
  fld r8Im3
  fsOut 4, 3, Dir, Twiddles
  fld r8Re1
  fld r8Im1
  fsOut 4, 1, Dir, Twiddles
endm

;Real or imaginary parts of the 5 operands => y0, m1 and m2, differences b - e and c - d
fsPart5 macro Offs:req, Part:req
  lea xax, [xsi + xbx]
  fsButterfly [xsi + xbx + Offs], [xsi + 4*xbx + Offs]
  fstp r8D1&Part
  fsButterfly [xsi + 2*xbx + Offs], [xax + 2*xbx + Offs]
  fstp r8D2&Part                                        ;;st = c + d, b + e
  fld REAL4 ptr [xsi + Offs]                            ;;st = a, c + d, b + e
  fld st(2)
  fmul Fft_r8Cos72
  fld st(2)
  fmul Fft_r8Cos144
  faddp st(1), st(0)
  fadd st(0), st(1)
  fstp r8M1&Part
  fld st(2)
  fmul Fft_r8Cos144
  fld st(2)
  fmul Fft_r8Cos72
  faddp st(1), st(0)
  fadd st(0), st(1)
  fstp r8M2&Part
  faddp st(1), st(0)
  faddp st(1), st(0)
  fstp REAL4 ptr [xdi + Offs]                           ;;y0
endm

;n1 = d1*sin72 + d2*sin144, n2 = d1*sin144 - d2*sin72
fsSine5 macro Part:req
  fld r8D1&Part
  fmul Fft_r8Sin72
  fld r8D2&Part
  fmul Fft_r8Sin144
  faddp st(1), st(0)
  fstp r8N1&Part
  fld r8D1&Part
  fmul Fft_r8Sin144
  fld r8D2&Part
  fmul Fft_r8Sin72
  fsubp st(1), st(0)
  fstp r8N2&Part
endm

fsBody5 macro Dir:req, Twiddles:req
  fsPart5 0, Re
  fsPart5 4, Im
  fsSine5 Re
  fsSine5 Im
  for Index, <1, 2>
    fld r8M&Index&Re                                    ;;y(j) = m - j*n
    fadd r8N&Index&Im
    fld r8M&Index&Im
    fsub r8N&Index&Re
    fsOut 5, Index, Dir, Twiddles
    fld r8M&Index&Re                                    ;;y(5-j) = m + j*n
    fsub r8N&Index&Im
    fld r8M&Index&Im
    fadd r8N&Index&Re
    fsOut 5, %(5 - Index), Dir, Twiddles
  endm
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fsMakePass
; Purpose:    Create a procedure for all stages, also for the first one.
; Procedure:  Fft_SCL_PassRadixDir
; Arguments:  Arg1: -> FFT_STAGE.
;             Arg2: -> Source.
;             Arg3: -> Destination.
;             Arg4: -> Auxiliar buffer.
; Return:     Nothing.

fsMakePass macro Radix:req, Dir:req
  align ALIGN_CODE
  Fft_SCL_Pass&Radix&&Dir& proc uses xbx xdi xsi pStage:POINTER, pSrc:POINTER, pDst:POINTER, pAux:POINTER
    local dCount:DWORD, pEnd:POINTER, xAdvance:XWORD
    local r8Re1:REAL8, r8Im1:REAL8, r8Im2:REAL8, r8Im3:REAL8
    if Radix eq 5
      local r8D1Re:REAL8, r8D1Im:REAL8, r8D2Re:REAL8, r8D2Im:REAL8
      local r8M1Re:REAL8, r8M1Im:REAL8, r8M2Re:REAL8, r8M2Im:REAL8
      local r8N1Re:REAL8, r8N1Im:REAL8, r8N2Re:REAL8, r8N2Im:REAL8
    endif

    mov xsi, pSrc
    mov xdi, pDst
    mov xax, pStage
    mov xdx, [xax].FFT_STAGE.pTwiddles
    mov ecx, [xax].FFT_STAGE.dStride
    mov ebx, [xax].FFT_STAGE.dGroups
    mov dCount, ebx
    shl xcx, 3
    imul xbx, xcx
    imul xax, xcx, Radix - 1
    mov xAdvance, xax
    lea xax, [xsi + xcx]
    mov pEnd, xax
    align ALIGN_CODE
  @@Unity:                                              ;;Group 0, all twiddle factors are 1
    fsBody&Radix Dir, 0
    add xsi, 8
    add xdi, 8
    cmp xsi, pEnd
    jb @@Unity
    dec dCount
    jz @@Exit
    align ALIGN_CODE
  @@Group:
    add xdi, xAdvance
    add pEnd, xcx
    align ALIGN_CODE
  @@Next:
    fsBody&Radix Dir, 1
    add xsi, 8
    add xdi, 8
    cmp xsi, pEnd
    jb @@Next
    add xdx, (Radix - 1)*8
    dec dCount
    jnz @@Group
  @@Exit:
    ret
  Fft_SCL_Pass&Radix&&Dir& endp
endm

; --------------------------------------------------------------------------------------------------
; Macro:      fsMakeOdd
; Purpose:    Create a procedure for any odd radix. See fvMakeOdd.
; Procedure:  Fft_SCL_PassGDir
; Arguments:  See fsMakePass.
; Return:     Nothing.
; Note:       Contrary to the other procedures, group 0 has twiddle factors, too.

fsMakeOdd macro Dir:req
  align ALIGN_CODE
  Fft_SCL_PassG&Dir& proc uses xbx xdi xsi pStage:POINTER, pSrc:POINTER, pDst:POINTER, pAux:POINTER
    local dCount:DWORD, pEnd:POINTER, xAdvance:XWORD, xSrcStep:XWORD, xDstStep:XWORD
    local xRadix:XWORD, pTwiddles:POINTER, xTwiddles:XWORD, pMatrix:POINTER, pAuxEnd:POINTER
    local pTwLow:POINTER, pTwHigh:POINTER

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
    dec xdx
    mov xax, xcx
    imul xax, xdx
    mov xAdvance, xax
    lea xax, [8*xdx]
    mov xTwiddles, xax
    lea xax, [xsi + xcx]
    mov pEnd, xax
    shl xdx, 3
    add xdx, pAux
    mov pAuxEnd, xdx

    align ALIGN_CODE
  @@Next:
    mov xbx, xSrcStep
    lea xax, [xsi + xbx]
    mov xcx, xRadix
    dec xcx
    imul xcx, xbx
    add xcx, xsi
    mov xdx, pAux
    fld REAL4 ptr [xsi + 4]
    fld REAL4 ptr [xsi]
    fld st(1)
    fld st(1)                                           ;;st = Re sum, Im sum, Re x0, Im x0
  @@:
    fsButterfly [xax], [xcx]
    fstp REAL4 ptr [xdx + 8]
    fst REAL4 ptr [xdx]
    faddp st(1), st(0)
    fxch st(1)
    fsButterfly [xax + 4], [xcx + 4]
    fstp REAL4 ptr [xdx + 12]
    fst REAL4 ptr [xdx + 4]
    faddp st(1), st(0)
    fxch st(1)
    add xax, xbx
    sub xcx, xbx
    add xdx, 16
    cmp xdx, pAuxEnd
    jb @B
    fstp REAL4 ptr [xdi]
    fstp REAL4 ptr [xdi + 4]                            ;;st = Re x0, Im x0

    mov xax, pTwiddles
    mov pTwLow, xax
    add xax, xTwiddles
    sub xax, 8
    mov pTwHigh, xax
    mov xbx, xDstStep
    mov xax, xRadix
    dec xax
    imul xax, xbx
    add xax, xdi                                        ;;xax -> y(r-1)
    mov pDst, xdi
    add xdi, xbx                                        ;;xdi -> y(1)
    mov xcx, pMatrix
  @@Row:
    mov xdx, pAux
    fldz
    fldz
    fld st(3)
    fld st(3)                                           ;;st = Re A, Im A, Re B, Im B, Re x0, Im x0
  @@:
    fld REAL4 ptr [xcx]
    fmul REAL4 ptr [xdx]
    faddp st(1), st(0)
    fld REAL4 ptr [xcx]
    fmul REAL4 ptr [xdx + 4]
    faddp st(2), st(0)
    fld REAL4 ptr [xcx + 16]
    fmul REAL4 ptr [xdx + 8]
    faddp st(3), st(0)
    fld REAL4 ptr [xcx + 16]
    fmul REAL4 ptr [xdx + 12]
    faddp st(4), st(0)
    add xcx, 32
    add xdx, 16
    cmp xdx, pAuxEnd
    jb @B
    ;;y(j) = A - j*B: Re = Re A + Im B, Im = Im A - Re B
    fxch st(3)                                          ;;st = Im B, Im A, Re B, Re A
    fsSumDiff 3                                         ;;st = Re y(j), Im A, Re B, Re y(r-j)
    fxch st(2)                                          ;;st = Re B, Im A, Re y(j), Re y(r-j)
    fsSumDiff 1                                         ;;st = Im y(r-j), Im y(j), Re y(j), Re y(r-j)
    fxch st(2)
    fxch st(1)                                          ;;st = Im y(j), Re y(j), Im y(r-j), Re y(r-j)
    ifidn <Dir>, <F>
      fsOdd xdi, pTwLow, Dir
      fsOdd xax, pTwHigh, Dir
    else
      fsOdd xax, pTwHigh, Dir
      fsOdd xdi, pTwLow, Dir
    endif
    add pTwLow, 8
    sub pTwHigh, 8
    add xdi, xbx
    sub xax, xbx
    cmp xdi, xax
    jb @@Row
    fstp st(0)
    fstp st(0)
    mov xdi, pDst

    add xsi, 8
    add xdi, 8
    cmp xsi, pEnd
    jb @@Next
    mov xax, xTwiddles
    add pTwiddles, xax
    mov xax, xDstStep
    add pEnd, xax
    add xdi, xAdvance
    dec dCount
    jnz @@Next
    ret
  Fft_SCL_PassG&Dir& endp
endm

fsOdd macro Reg:req, pTw:req, Dir:req                   ;;st(0) = Im, st(1) = Re, both are removed
  mov xdx, pTw
  fsMul Reg, xdx, Dir
endm

fsMul macro Dst:req, Factor:req, Dir:req                ;;[Dst] = st*[Factor], st(0) = Im, st(1) = Re
  fld st(1)
  fmul REAL4 ptr [Factor]
  fld st(1)
  fmul REAL4 ptr [Factor + 4]
  ifidn <Dir>, <F>
    fsubp st(1), st(0)
  else
    faddp st(1), st(0)
  endif
  fxch st(2)                                            ;;st = Re, Im, new Re
  fmul REAL4 ptr [Factor + 4]
  fxch st(1)
  fmul REAL4 ptr [Factor]
  ifidn <Dir>, <F>
    faddp st(1), st(0)
  else
    fsubrp st(1), st(0)                                 ;;Im*wRe - Re*wIm
  endif
  fstp REAL4 ptr [Dst + 4]
  fstp REAL4 ptr [Dst]
endm

for Dir, <F, I>
  for Radix, <2, 3, 4, 5>
    fsMakePass Radix, Dir
  endm
  fsMakeOdd Dir
endm

; --------------------------------------------------------------------------------------------------
; Procedures: Fft_SCL_BlockTwiddleF, Fft_SCL_BlockTwiddleI
; Purpose:    Multiply the rows of a buffer by the twiddle factors that connect both dimensions of a
;             split transform: row k, column q: w = Inner(k, q)*Outer(k).
; Arguments:  Arg1: -> Buffer with FFT_BLOCK columns.
;             Arg2: -> Inner factors.
;             Arg3: -> Outer factors.
;             Arg4: Number of rows.
; Return:     Nothing.

; Procedures: Fft_SCL_MulF, Fft_SCL_MulI
; Purpose:    D(k) = S(k)*T(k) or S(k)*conj(T(k)).
; Arguments:  Arg1: -> Destination.
;             Arg2: -> Source.
;             Arg3: -> Factors.
;             Arg4: Number of complex numbers.
; Return:     Nothing.

for Dir, <F, I>
  align ALIGN_CODE
  Fft_SCL_BlockTwiddle&Dir& proc uses xbx pBuffer:POINTER, pInner:POINTER, pOuter:POINTER, dRows:DWORD
    local cFactor:FFT_COMPLEX

    mov xbx, pInner
    mov xdx, pBuffer
    mov xcx, pOuter
  @@Next:
    mov eax, FFT_BLOCK
  @@:
    fld REAL4 ptr [xbx]                                 ;;w = Inner*Outer
    fmul REAL4 ptr [xcx]
    fld REAL4 ptr [xbx + 4]
    fmul REAL4 ptr [xcx + 4]
    fsubp st(1), st(0)
    fstp cFactor.r4Re
    fld REAL4 ptr [xbx]
    fmul REAL4 ptr [xcx + 4]
    fld REAL4 ptr [xbx + 4]
    fmul REAL4 ptr [xcx]
    faddp st(1), st(0)
    fstp cFactor.r4Im
    fld REAL4 ptr [xdx]
    fld REAL4 ptr [xdx + 4]
    fld st(1)
    fmul cFactor.r4Re
    fld st(1)
    fmul cFactor.r4Im
    ifidn <Dir>, <F>
      fsubp st(1), st(0)
    else
      faddp st(1), st(0)
    endif
    fstp REAL4 ptr [xdx]
    fmul cFactor.r4Re
    fxch st(1)
    fmul cFactor.r4Im
    ifidn <Dir>, <F>
      faddp st(1), st(0)
    else
      fsubp st(1), st(0)
    endif
    fstp REAL4 ptr [xdx + 4]
    add xbx, 8
    add xdx, 8
    dec eax
    jnz @B
    add xcx, 8
    dec dRows
    jnz @@Next
    ret
  Fft_SCL_BlockTwiddle&Dir& endp

  align ALIGN_CODE
  Fft_SCL_Mul&Dir& proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, pFactors:POINTER, dCount:DWORD
    mov xdi, pDst
    mov xsi, pSrc
    mov xbx, pFactors
    mov ecx, dCount
    align ALIGN_CODE
  @@:
    fld REAL4 ptr [xsi]
    fld REAL4 ptr [xsi + 4]
    fsMul xdi, xbx, Dir
    add xsi, 8
    add xbx, 8
    add xdi, 8
    dec ecx
    jnz @B
    ret
  Fft_SCL_Mul&Dir& endp
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  Fft_SCL_Gather
; Purpose:    Copy FFT_BLOCK columns of a matrix to a buffer.
; Arguments:  Arg1: -> Buffer.
;             Arg2: -> First column.
;             Arg3: Distance between rows of the matrix in BYTEs.
;             Arg4: Number of rows.
; Return:     Nothing.

align ALIGN_CODE
Fft_SCL_Gather proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, xStep:XWORD, dRows:DWORD
  mov eax, dRows
  mov xdx, xStep
  mov xbx, pSrc
  mov xdi, pDst
@@:
  mov xsi, xbx
  mov ecx, FFT_BLOCK*sizeof(FFT_COMPLEX)/sizeof(XWORD)
  if TARGET_BITNESS eq 64
    rep movsq
  else
    rep movsd
  endif
  add xbx, xdx
  dec eax
  jnz @B
  ret
Fft_SCL_Gather endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Fft_SCL_Scatter
; Purpose:    Copy a buffer to FFT_BLOCK columns of a matrix and multiply all values by a factor.
; Arguments:  Arg1: -> First column.
;             Arg2: -> Buffer.
;             Arg3: Distance between rows of the matrix in BYTEs.
;             Arg4: Number of rows.
;             Arg5: -> Factor (REAL4).
; Return:     Nothing.

align ALIGN_CODE
Fft_SCL_Scatter proc uses xbx xdi pDst:POINTER, pSrc:POINTER, xStep:XWORD, dRows:DWORD, pFactor:POINTER
  mov xax, pFactor
  fld REAL4 ptr [xax]
  mov xbx, xStep
  mov xdi, pDst
  mov xdx, pSrc
  mov ecx, dRows
@@Next:
  xor eax, eax
@@:
  fld REAL4 ptr [xdx + xax]
  fmul st(0), st(1)
  fstp REAL4 ptr [xdi + xax]
  add eax, sizeof(REAL4)
  cmp eax, FFT_BLOCK*sizeof(FFT_COMPLEX)
  jb @B
  add xdx, FFT_BLOCK*sizeof(FFT_COMPLEX)
  add xdi, xbx
  dec ecx
  jnz @@Next
  fstp st(0)
  ret
Fft_SCL_Scatter endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Fft_SCL_Transpose
; Purpose:    Transpose a buffer with FFT_BLOCK columns in tiles of FFT_BLOCK x FFT_BLOCK numbers.
; Arguments:  Arg1: -> First tile.
;             Arg2: -> Buffer. The number of rows is rounded up to a multiple of FFT_BLOCK.
;             Arg3: Distance between tiles in BYTEs.
;             Arg4: Number of rows of the buffer.
; Return:     Nothing.

align ALIGN_CODE
Fft_SCL_Transpose proc uses xbx xdi xsi pDst:POINTER, pSrc:POINTER, xStep:XWORD, dRows:DWORD
  mov xdi, pDst
  mov xsi, pSrc
  add dRows, FFT_BLOCK - 1
  shr dRows, $Log2(FFT_BLOCK)
@@Tile:
  xor ebx, ebx                                          ;Column
@@Next:
  lea xdx, [xsi + sizeof(FFT_COMPLEX)*xbx]
  mov xcx, xbx
  shl xcx, $Log2(FFT_BLOCK*sizeof(FFT_COMPLEX))
  add xcx, xdi
  $$Row = 0
  while $$Row lt FFT_BLOCK
    if TARGET_BITNESS eq 64
      mov rax, QWORD ptr [rdx + $$Row*FFT_BLOCK*sizeof(FFT_COMPLEX)]
      mov QWORD ptr [rcx + $$Row*sizeof(FFT_COMPLEX)], rax
    else
      mov eax, DWORD ptr [edx + $$Row*FFT_BLOCK*sizeof(FFT_COMPLEX)]
      mov DWORD ptr [ecx + $$Row*sizeof(FFT_COMPLEX)], eax
      mov eax, DWORD ptr [edx + $$Row*FFT_BLOCK*sizeof(FFT_COMPLEX) + 4]
      mov DWORD ptr [ecx + $$Row*sizeof(FFT_COMPLEX) + 4], eax
    endif
    $$Row = $$Row + 1
  endm
  inc ebx
  cmp ebx, FFT_BLOCK
  jb @@Next
  add xsi, FFT_BLOCK*FFT_BLOCK*sizeof(FFT_COMPLEX)
  add xdi, xStep
  dec dRows
  jnz @@Tile
  ret
Fft_SCL_Transpose endp

; --------------------------------------------------------------------------------------------------
; Procedure:  Fft_SCL_Scale
; Purpose:    Multiply complex numbers by a real factor.
; Arguments:  Arg1: -> Data.
;             Arg2: Number of complex numbers.
;             Arg3: -> Factor (REAL4).
; Return:     Nothing.

align ALIGN_CODE
Fft_SCL_Scale proc pDst:POINTER, dCount:DWORD, pFactor:POINTER
  mov xax, pFactor
  fld REAL4 ptr [xax]
  mov xax, pDst
  mov ecx, dCount
@@:
  fld REAL4 ptr [xax]
  fmul st(0), st(1)
  fstp REAL4 ptr [xax]
  fld REAL4 ptr [xax + 4]
  fmul st(0), st(1)
  fstp REAL4 ptr [xax + 4]
  add xax, sizeof(FFT_COMPLEX)
  dec ecx
  jnz @B
  fstp st(0)
  ret
Fft_SCL_Scale endp

.const
align @WordSize
FftKernel_SCL label FFT_KERNEL
  DWORD 1, 0
  POINTER NULL
  repeat 2                                              ;First and following stages are the same
    for Radix, <2, 3, 4, 5>
      POINTER offset Fft_SCL_Pass&Radix&F, offset Fft_SCL_Pass&Radix&I
    endm
    POINTER NULL, NULL                                  ;Radix 8 is not used
    POINTER offset Fft_SCL_PassGF, offset Fft_SCL_PassGI
  endm
  POINTER offset Fft_SCL_BlockTwiddleF, offset Fft_SCL_BlockTwiddleI
  POINTER offset Fft_SCL_MulF, offset Fft_SCL_MulI
  POINTER offset Fft_SCL_Gather, offset Fft_SCL_Scatter
  POINTER offset Fft_SCL_Transpose, offset Fft_SCL_Scale
.code
