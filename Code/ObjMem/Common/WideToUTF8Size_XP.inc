; ==================================================================================================
; Title:      WideToUTF8Size_XP.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, June 2025
;               - Initial release.
;             Version C.1.1, December 2026
;               - Variants _SCL, _SSE2 and _AVX2, all of them in this file.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - _SSE2 and _AVX2 count all characters in blocks, except for surrogates.
; ==================================================================================================


% include &ObjMemPath&Common\UTF8Macros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  WideToUTF8Size_SCL / _SSE2 / _AVX2
; Purpose:    Calculate the amount of memory needed to store the converted UTF8 stream from a
;             WIDE string.
; Arguments:  Arg1: -> Source WIDE string. Must be zero terminated.
; Return:     eax = Number of BYTEs required. Zero if failed.
; Notes:      The ZTC is always included in size calculations.
;             The returned value can only be zero if the procedure fails.
;             A surrogate pair is encoded with four bytes, any other WIDE char (including an
;             isolated surrogate, replaced by U+FFFD) with a maximum of three bytes.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pSource:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> Source
  xor eax, eax                                          ;eax = size
  test xcx, xcx
  jz @@Exit

if SIMD_BYTES eq 0
; ----- 2 ASCII characters at once -----
align ALIGN_CODE
@@Block:
  $$PageCheck ecx, 4, @@Scalar, edx
  mov edx, [xcx]
  test edx, 0FF80FF80h
  jnz @@Scalar
  sub edx, 00010001h
  test edx, 80008000h                                   ;Bit 15 is set if a WORD is 0
  jnz @@Scalar
  add xcx, 2*sizeof(WORD)
  add eax, 2
  jmp @@Block
else
; ----- 8 characters at once -----
  $$xOp pxor, xmm4, xmm4                                ;Sum
  $$xOp pxor, xmm5, xmm5
align ALIGN_CODE
@@Block:
  $$PageCheck ecx, 16, @@Scalar, edx
  $$xMov movdqu, xmm0, xmmword ptr [xcx]
  $$xMov movdqa, xmm2, xmm0
  $$xOp psubusw, xmm2, xmmword ptr $$UTF8_W7F
  $$xOp pcmpeqw, xmm2, xmm5                             ;-1 = 1 BYTE
  $$xMov movdqa, xmm3, xmm0
  $$xOp psubusw, xmm3, xmmword ptr $$UTF8_W7FF
  $$xOp pcmpeqw, xmm3, xmm5                             ;-1 = 1 or 2 BYTEs
  $$xOp paddw, xmm3, xmm2
  $$xOp paddw, xmm3, xmmword ptr $$UTF8_W3              ;Number of BYTEs of each character
  $$xMov movdqa, xmm1, xmm0
  $$xOp pcmpeqw, xmm1, xmm5                             ;ZTC
  $$xOp pxor, xmm0, xmmword ptr $$UTF8_WD800
  $$xOp psubusw, xmm0, xmmword ptr $$UTF8_W7FF
  $$xOp pcmpeqw, xmm0, xmm5                             ;Surrogates
  $$xOp por, xmm1, xmm0
  $$xMov pmovmskb, edx, xmm1
  test edx, edx
  jnz @@Part
  $$xOp psadbw, xmm3, xmm5
if SIMD_BYTES eq 16
  paddd xmm4, xmm3
  add xcx, 16
  jmp @@Block
else
  vpaddd ymm4, ymm4, ymm3                               ;The upper half of ymm3 is 0
  add xcx, 16
; ----- 16 characters at once -----
align ALIGN_CODE
@@Block32:
  $$PageCheck ecx, 32, @@Block, edx
  vmovdqu ymm0, ymmword ptr [xcx]
  vmovdqa ymm2, ymm0
  vpsubusw ymm2, ymm2, ymmword ptr $$UTF8_W7F
  vpcmpeqw ymm2, ymm2, ymm5                             ;-1 = 1 BYTE
  vmovdqa ymm3, ymm0
  vpsubusw ymm3, ymm3, ymmword ptr $$UTF8_W7FF
  vpcmpeqw ymm3, ymm3, ymm5                             ;-1 = 1 or 2 BYTEs
  vpaddw ymm3, ymm3, ymm2
  vpaddw ymm3, ymm3, ymmword ptr $$UTF8_W3              ;Number of BYTEs of each character
  vmovdqa ymm1, ymm0
  vpcmpeqw ymm1, ymm1, ymm5                             ;ZTC
  vpxor ymm0, ymm0, ymmword ptr $$UTF8_WD800
  vpsubusw ymm0, ymm0, ymmword ptr $$UTF8_W7FF
  vpcmpeqw ymm0, ymm0, ymm5                             ;Surrogates
  vpor ymm1, ymm1, ymm0
  vpmovmskb edx, ymm1
  test edx, edx
  jnz @@Block
  vpsadbw ymm3, ymm3, ymm5
  vpaddd ymm4, ymm4, ymm3
  add xcx, 32
  jmp @@Block32
endif

; ----- ZTC or surrogate within the 8 characters -----
align ALIGN_CODE
@@Part:
  bsf edx, edx                                          ;edx = number of BYTEs in front of it
  add xcx, xdx
  neg xdx
if TARGET_BITNESS eq 32
  $$xMov movdqu, xmm0, <xmmword ptr [$$UTF8_Prefix + edx + 16]>
else
  lea r8, $$UTF8_Prefix
  $$xMov movdqu, xmm0, xmmword ptr [r8 + rdx + 16]
endif
  $$xOp pand, xmm3, xmm0
  $$xOp psadbw, xmm3, xmm5
if SIMD_BYTES eq 16
  paddd xmm4, xmm3
else
  vpaddd ymm4, ymm4, ymm3
endif
endif

; ----- Single character -----
@@Scalar:
  movzx edx, WORD ptr [xcx]
  test edx, edx
  jz @@Done
  add xcx, sizeof(WORD)
  inc eax
  cmp edx, 80h
  jb @@Block
  inc eax
  cmp edx, 0800h
  jb @@Next
  inc eax
  and edx, SURROGATE_MASK
  cmp edx, SURROGATE_HIGH
  jne @@Next
  movzx edx, WORD ptr [xcx]                             ;At least the ZTC follows
  and edx, SURROGATE_MASK
  cmp edx, SURROGATE_LOW
  jne @@Next
  add xcx, sizeof(WORD)                                 ;Surrogate pair => 4 BYTEs
  inc eax
@@Next:
if SIMD_BYTES eq 0
  jmp @@Scalar                                          ;Often several of them follow each other
else
  jmp @@Block
endif

@@Done:
if SIMD_BYTES eq 32
  vextracti128 xmm0, ymm4, 1
  vpaddd xmm4, xmm4, xmm0
endif
if SIMD_BYTES ne 0
  $$xMov movd, edx, xmm4
  add eax, edx
  $$xOp punpckhqdq, xmm4, xmm4
  $$xMov movd, edx, xmm4
  add eax, edx
endif
  inc eax                                               ;ZTC
@@Exit:
if SIMD_BYTES eq 32
  vzeroupper                                            ;Avoid AVX-SSE transition penalties
endif
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
ProcName endp

OPTION PROC:DEFAULT
