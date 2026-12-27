; ==================================================================================================
; Title:      StrMacros_X.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Macros used by the new Str procedures.
;               - The including file must define SIMD_BYTES (16 = SSE2, 32 = AVX2), except for
;                 $$FoldChar and $$VerifyMatch.
;               - Vector registers are given by their number (0 to 5), since the other ones are not
;                 volatile in 64 bit.
; ==================================================================================================

ifndef $$STR_MACROS
$$STR_MACROS equ 1

; --------------------------------------------------------------------------------------------------
; Macro:      $$FoldChar
; Purpose:    Prepare a character for a comparison without case sensitivity: a character x matches
;             if (x or edx) = eax. ecx is destroyed.
; Arguments:  None. Expects eax = character (zero extended).
; Return:     eax = Lowercase character if it is a letter, otherwise the same character.
;             edx = 20h if it is a letter, otherwise 0.

$$FoldChar macro
  mov ecx, eax
  or ecx, 20h
  sub ecx, "a"
  xor edx, edx
  cmp ecx, 26
  setb dl                                               ;;"A".."Z" or "a".."z"
  shl edx, 5
  or eax, edx
endm

; --------------------------------------------------------------------------------------------------
; Macro:      $$VerifyMatch
; Purpose:    Compare the characters 1, 2... of the searched string. It stops at the first
;             difference, so nothing is read beyond the ZTC of the source string.
; Arguments:  Arg1: TRUE = without case sensitivity.
;             Arg2: Label to jump to if the strings are different.
;             Expects xax -> Position in the source string, xsi -> Searched string.
; Return:     Falls through if the strings match. xcx and edx are destroyed.

$$VerifyMatch macro ICase:req, Mismatch:req
  local @@Loop, @@Same, @@Done
  mov ecx, 1
@@Loop:
  movzx edx, CHR ptr [xsi + sizeof(CHR)*xcx]
  test edx, edx
  jz @@Done                                             ;;End of the searched string
  cmp $ChrReg(edx), CHR ptr [xax + sizeof(CHR)*xcx]
if ICase
  je @@Same
  xor $ChrReg(edx), CHR ptr [xax + sizeof(CHR)*xcx]
  cmp edx, 20h                                          ;;Only the case bit may be different
  jne Mismatch
  movzx edx, CHR ptr [xsi + sizeof(CHR)*xcx]
  or edx, 20h
  sub edx, "a"
  cmp edx, 26
  jae Mismatch                                          ;;Not a letter
else
  jne Mismatch
endif
@@Same:
  inc xcx
  jmp @@Loop
@@Done:
endm

; --------------------------------------------------------------------------------------------------
; Macros:     $$vXxx
; Purpose:    Vector instructions for SSE2 and AVX2. The first argument is the number of the
;             destination register, the second one a register or a memory operand.

$$vOp macro SSE:req, AVX:req, Dst:req, Src:req
if SIMD_BYTES eq 32
  AVX ymm&Dst, ymm&Dst, Src
else
  SSE xmm&Dst, Src
endif
endm

$$vLoad macro Dst:req, Src:req                          ;;Aligned
if SIMD_BYTES eq 32
  vmovdqa ymm&Dst, Src
else
  movdqa xmm&Dst, Src
endif
endm

$$vLoadU macro Dst:req, Src:req                         ;;Unaligned
if SIMD_BYTES eq 32
  vmovdqu ymm&Dst, Src
else
  movdqu xmm&Dst, Src
endif
endm

$$vStoreU macro Dst:req, Src:req                        ;;Unaligned. Src is a register number
if SIMD_BYTES eq 32
  vmovdqu Dst, ymm&Src
else
  movdqu Dst, xmm&Src
endif
endm

$$vAnd macro Dst:req, Src:req
  $$vOp pand, vpand, Dst, <Src>
endm

$$vAndN macro Dst:req, Src:req                          ;;Dst = (not Dst) and Src
  $$vOp pandn, vpandn, Dst, <Src>
endm

$$vOr macro Dst:req, Src:req
  $$vOp por, vpor, Dst, <Src>
endm

$$vXor macro Dst:req, Src:req
  $$vOp pxor, vpxor, Dst, <Src>
endm

$$vZero macro Dst:req
if SIMD_BYTES eq 32
  vpxor xmm&Dst, xmm&Dst, xmm&Dst                       ;;Clears the whole ymm register
else
  pxor xmm&Dst, xmm&Dst
endif
endm

$$vEq macro Dst:req, Src:req                            ;;Characters
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $$vOp pcmpeqw, vpcmpeqw, Dst, <Src>
else
  $$vOp pcmpeqb, vpcmpeqb, Dst, <Src>
endif
endm

$$vGt macro Dst:req, Src:req                            ;;Characters, signed
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $$vOp pcmpgtw, vpcmpgtw, Dst, <Src>
else
  $$vOp pcmpgtb, vpcmpgtb, Dst, <Src>
endif
endm

$$vAdd macro Dst:req, Src:req                           ;;Characters
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $$vOp paddw, vpaddw, Dst, <Src>
else
  $$vOp paddb, vpaddb, Dst, <Src>
endif
endm

$$vMask macro Reg32:req, Src:req                        ;;Src is a register number
if SIMD_BYTES eq 32
  vpmovmskb Reg32, ymm&Src
else
  pmovmskb Reg32, xmm&Src
endif
endm

$$vSplat macro Dst:req, Reg32:req                       ;;Character in all positions
if SIMD_BYTES eq 32
  vmovd xmm&Dst, Reg32
  if TARGET_STR_TYPE eq STR_TYPE_WIDE
    vpbroadcastw ymm&Dst, xmm&Dst
  else
    vpbroadcastb ymm&Dst, xmm&Dst
  endif
else
  movd xmm&Dst, Reg32
  if TARGET_STR_TYPE eq STR_TYPE_ANSI
    punpcklbw xmm&Dst, xmm&Dst
  endif
  pshuflw xmm&Dst, xmm&Dst, 0
  pshufd xmm&Dst, xmm&Dst, 0
endif
endm

$$vEnd macro
if SIMD_BYTES eq 32
  vzeroupper                                            ;;Avoid AVX-SSE transition penalties
endif
endm

endif                                                   ;$$STR_MACROS

SIMD_BYTES = 16
ifidn SIMD_SUFFIX, <_AVX2>
  SIMD_BYTES = 32
endif
if SIMD_BYTES eq 32
  $Vec textequ <ymmword>
  $V0 textequ <ymm0>
  $V1 textequ <ymm1>
  $V2 textequ <ymm2>
  $V3 textequ <ymm3>
  $V4 textequ <ymm4>
  $V5 textequ <ymm5>
else
  $Vec textequ <xmmword>
  $V0 textequ <xmm0>
  $V1 textequ <xmm1>
  $V2 textequ <xmm2>
  $V3 textequ <xmm3>
  $V4 textequ <xmm4>
  $V5 textequ <xmm5>
endif
