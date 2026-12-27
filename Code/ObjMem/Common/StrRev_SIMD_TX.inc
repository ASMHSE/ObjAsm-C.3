; ==================================================================================================
; Title:      StrRev_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SSE2 or _AVX2).
;               - Swaps a vector from both ends at once. The rest is done with blocks that overlap,
;                 so only the string itself is read and written.
;               - StrLength has no AVX2 variant, so the AVX2 version calls the AVX one.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
ifidn SIMD_SUFFIX, <_AVX2>
  $LowSuffix textequ <_AVX>                             ;No AVX2 variant available
else
  $LowSuffix textequ SIMD_SUFFIX
endif
$StrLength textequ @CatStr(<StrLength>, %$ChrSuffix, %$LowSuffix)
% include &ObjMemPath&Common\StrMacros_X.inc

; --------------------------------------------------------------------------------------------------
; Macro:      $$RevBytes
; Purpose:    ANSI: swap the 2 BYTEs of each WORD. Register 3 is destroyed.
; Arguments:  Arg1: Register type (xmm or ymm).
;             Arg2: Register number.

$$RevBytes macro Reg:req, Num:req
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  if SIMD_BYTES eq 32
    vpsllw Reg&3, Reg&Num, 8
    vpsrlw Reg&Num, Reg&Num, 8
    vpor Reg&Num, Reg&Num, Reg&3
  else
    movdqa Reg&3, Reg&Num
    psrlw Reg&Num, 8
    psllw Reg&3, 8
    por Reg&Num, Reg&3
  endif
endif
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$RevX / $$RevSmall
; Purpose:    Reverse the characters of an xmm register or of its lower part.
; Arguments:  Arg1: Register number.
;             Arg2: $$RevSmall: 1Bh = QWORD, 0E1h = DWORD.

$$RevX macro Num:req
if SIMD_BYTES eq 32
  vpshufd xmm&Num, xmm&Num, 4Eh
  vpshuflw xmm&Num, xmm&Num, 1Bh
  vpshufhw xmm&Num, xmm&Num, 1Bh
else
  pshufd xmm&Num, xmm&Num, 4Eh
  pshuflw xmm&Num, xmm&Num, 1Bh
  pshufhw xmm&Num, xmm&Num, 1Bh
endif
  $$RevBytes xmm, Num
endm

$$RevSmall macro Num:req, Order:req
if SIMD_BYTES eq 32
  vpshuflw xmm&Num, xmm&Num, Order
else
  pshuflw xmm&Num, xmm&Num, Order
endif
  $$RevBytes xmm, Num
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$SwapV / $$SwapX / $$SwapSmall
; Purpose:    Reverse and swap the first and the last block. The blocks may overlap.
; Arguments:  $$SwapSmall: Arg1: Move instruction for SSE2.
;                          Arg2: Move instruction for AVX2.
;                          Arg3: Memory operand type.
;                          Arg4: Shuffle order.
;             Expects xcx -> First character, xax -> behind the last character.

$$SwapX macro
if SIMD_BYTES eq 32
  vmovdqu xmm4, xmmword ptr [xcx]
  vmovdqu xmm5, xmmword ptr [xax - 16]
else
  movdqu xmm4, xmmword ptr [xcx]
  movdqu xmm5, xmmword ptr [xax - 16]
endif
  $$RevX 4
  $$RevX 5
if SIMD_BYTES eq 32
  vmovdqu xmmword ptr [xax - 16], xmm4
  vmovdqu xmmword ptr [xcx], xmm5
else
  movdqu xmmword ptr [xax - 16], xmm4
  movdqu xmmword ptr [xcx], xmm5
endif
endm

$$SwapV macro
if SIMD_BYTES eq 32
  vpermq ymm4, ymmword ptr [xcx], 1Bh
  vpermq ymm5, ymmword ptr [xax - 32], 1Bh
  vpshuflw ymm4, ymm4, 1Bh
  vpshuflw ymm5, ymm5, 1Bh
  vpshufhw ymm4, ymm4, 1Bh
  vpshufhw ymm5, ymm5, 1Bh
  $$RevBytes ymm, 4
  $$RevBytes ymm, 5
  vmovdqu ymmword ptr [xax - 32], ymm4
  vmovdqu ymmword ptr [xcx], ymm5
else
  $$SwapX
endif
endm

$$SwapSmall macro SSE:req, AVX:req, MemType:req, Order:req
if SIMD_BYTES eq 32
  AVX xmm4, MemType ptr [xcx]
  AVX xmm5, MemType ptr [xax - sizeof(MemType)]
else
  SSE xmm4, MemType ptr [xcx]
  SSE xmm5, MemType ptr [xax - sizeof(MemType)]
endif
  $$RevSmall 4, Order
  $$RevSmall 5, Order
if SIMD_BYTES eq 32
  AVX MemType ptr [xax - sizeof(MemType)], xmm4
  AVX MemType ptr [xcx], xmm5
else
  SSE MemType ptr [xax - sizeof(MemType)], xmm4
  SSE MemType ptr [xcx], xmm5
endif
endm

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRevA_SCL / _SSE2 / _AVX2, StrRevW_SCL / _SSE2 / _AVX2
; Purpose:    Reverse the characters of a string in place.
;             WIDE: surrogate pairs are not kept together.
; Arguments:  Arg1: -> String.
; Return:     xax -> String.


.code
align ALIGN_CODE
ProcName proc pString:POINTER
if TARGET_BITNESS eq 64
  mov pString, rcx
endif
  invoke $StrLength, pString
  mov xcx, pString                                      ;xcx -> first character
  lea xax, [xcx + sizeof(CHR)*xax]                      ;xax -> behind the last character
  jmp @@Test

align ALIGN_CODE
@@Next:
  $$SwapV
  add xcx, SIMD_BYTES
  sub xax, SIMD_BYTES
@@Test:
  mov xdx, xax
  sub xdx, xcx                                          ;xdx = remaining BYTEs
  cmp xdx, 2*SIMD_BYTES
  jae @@Next

  cmp edx, SIMD_BYTES
  jb @@BelowV
  $$SwapV
  jmp @@Exit
@@BelowV:
if SIMD_BYTES eq 32
  cmp edx, 16
  jb @@Below16
  $$SwapX
  jmp @@Exit
@@Below16:
endif
  cmp edx, 8
  jb @@Below8
  $$SwapSmall movq, vmovq, QWORD, 1Bh
  jmp @@Exit
@@Below8:
  cmp edx, 4
  jb @@Below4
  $$SwapSmall movd, vmovd, DWORD, 0E1h
  jmp @@Exit
@@Below4:
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  cmp edx, 2
  jb @@Exit
  mov dl, [xcx]                                         ;2 or 3 BYTEs left
  mov dh, [xax - 1]
  mov [xax - 1], dl
  mov [xcx], dh
endif
@@Exit:
  $$vEnd
  mov xax, pString
  ret
ProcName endp
