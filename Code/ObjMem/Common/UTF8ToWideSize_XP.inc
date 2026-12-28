; ==================================================================================================
; Title:      UTF8ToWideSize_XP.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, February 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Variants _SCL, _SSE2 and _AVX2, all of them in this file.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - _SCL counts only ASCII characters in blocks, _SSE2 and _AVX2 any correct text.
;               - Page safe: a sequence that is cut off by the ZTC is no longer read beyond it.
; Links:      https://en.wikipedia.org/wiki/UTF-8
;             https://en.wikipedia.org/wiki/UTF-16
; ==================================================================================================


% include &ObjMemPath&Common\UTF8Macros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  UTF8ToWideSize_SCL / _SSE2 / _AVX2
; Purpose:    Calculate the amount of memory needed to store the converted WIDE string from a
;             UTF8 stream.
; Arguments:  Arg1: -> Source UTF8 BYTE stream. Must be zero terminated.
; Return:     eax = Number of BYTEs required. Zero if failed.
; Notes:      The ZTC is always included in size calculations.
;             The returned value can only be zero if the procedure fails.
;             Only the first BYTE of each sequence is checked. If other BYTEs are wrong or missing,
;             the size is sufficient for the part that UTF8ToWide converts.

OPTION PROC:NONE

.code
align ALIGN_CODE
ProcName proc pSource:POINTER
  ?mov ecx, [esp + 4]                                   ;xcx -> Source
  xor eax, eax                                          ;eax = size
  test xcx, xcx
  jz @@Exit

if SIMD_BYTES eq 0
; ----- 4 ASCII characters at once -----
align ALIGN_CODE
@@Block:
  $$PageCheck ecx, 4, @@Scalar, edx
  mov edx, [xcx]
  test edx, 80808080h
  jnz @@Scalar
  sub edx, 01010101h
  test edx, 80808080h                                   ;Bit 7 is set if a BYTE is 0
  jnz @@Scalar
  add xcx, 4
  add eax, 4*sizeof(WORD)
  jmp @@Block
else
; ----- 16 ASCII characters at once -----
  $$xOp pxor, xmm5, xmm5
align ALIGN_CODE
@@Block:
  $$PageCheck ecx, 16, @@Scalar, edx
  $$xMov movdqu, xmm0, xmmword ptr [xcx]
  $$xOp pcmpgtb, xmm0, xmm5                             ;Signed: 01h..7Fh
  $$xMov pmovmskb, edx, xmm0
  xor edx, 0FFFFh
  jnz @@Part
  add xcx, 16
  add eax, 16*sizeof(WORD)
if SIMD_BYTES eq 16
  jmp @@Block
else
; ----- 32 ASCII characters at once -----
align ALIGN_CODE
@@Block32:
  $$PageCheck ecx, 32, @@Block, edx
  vmovdqu ymm0, ymmword ptr [xcx]
  vpcmpgtb ymm0, ymm0, ymm5
  vpmovmskb edx, ymm0
  cmp edx, -1
  jne @@Block
  add xcx, 32
  add eax, 32*sizeof(WORD)
  jmp @@Block32
endif

align ALIGN_CODE
@@Part:
  bsf edx, edx                                          ;edx = number of ASCII characters
  add xcx, xdx
  lea eax, [xax + sizeof(WORD)*xdx]
  cmp BYTE ptr [xcx], 0
  je @@Done

; ----- 16 BYTEs of any correct text at once -----
; For each first BYTE, the positions of its continuation BYTEs are calculated. They must match the
; positions of all continuation BYTEs. The characters are counted by means of their first BYTE.
  push xbx
  push xdi
  push xsi
  xor esi, esi                                          ;Missing BYTEs of the last sequence
  $$xOp pxor, xmm4, xmm4                                ;Sum of WORDs
align ALIGN_CODE
@@Mixed:
  $$PageCheck ecx, 16, @@MixedEnd, edx
  $$xMov movdqu, xmm0, xmmword ptr [xcx]
  $$xMov movdqa, xmm1, xmm0
  $$xMov movdqa, xmm2, xmm0
  $$xOp pmaxub, xmm1, xmmword ptr $$UTF8_BF8
  $$xOp pcmpeqb, xmm1, xmm0                             ;Wrong first BYTEs
  $$xOp pcmpeqb, xmm2, xmm5                             ;ZTC
  $$xOp por, xmm1, xmm2
  $$xMov pmovmskb, edx, xmm1
  test edx, edx
  jnz @@MixedEnd
  $$xMov movdqa, xmm3, xmmword ptr $$UTF8_BC0
  $$xOp pcmpgtb, xmm3, xmm0                             ;Signed: 80h..0BFh = continuation BYTEs
  $$xMov movdqa, xmm1, xmm0
  $$xOp pmaxub, xmm1, xmmword ptr $$UTF8_BE0
  $$xOp pcmpeqb, xmm1, xmm0                             ;First BYTEs of 3 or 4
  $$xMov movdqa, xmm2, xmm0
  $$xOp pmaxub, xmm2, xmmword ptr $$UTF8_BF0
  $$xOp pcmpeqb, xmm2, xmm0                             ;First BYTEs of 4
  $$xMov pmovmskb, ebx, xmm3
  $$xMov pmovmskb, edi, xmm0
  xor edi, ebx                                          ;First BYTEs of 2, 3 or 4
  add edi, edi
  $$xMov pmovmskb, edx, xmm1
  shl edx, 2
  or edi, edx
  $$xMov pmovmskb, edx, xmm2
  shl edx, 3
  or edi, edx
  or edi, esi                                           ;edi = expected continuation BYTEs
  movzx edx, di
  cmp edx, ebx
  jne @@MixedEnd
  shr edi, 16
  mov esi, edi
  $$xOp paddb, xmm3, xmmword ptr $$UTF8_B1              ;1 = first BYTE, 0 = continuation BYTE
  $$xOp psubb, xmm3, xmm2                               ;2 = first BYTE of 4 => surrogate pair
  $$xOp psadbw, xmm3, xmm5
  $$xOp paddd, xmm4, xmm3
  add xcx, 16
  jmp @@Mixed

align ALIGN_CODE
@@MixedEnd:
  $$xMov movd, edx, xmm4
  lea eax, [xax + sizeof(WORD)*xdx]
  $$xOp punpckhqdq, xmm4, xmm4
  $$xMov movd, edx, xmm4
  lea eax, [xax + sizeof(WORD)*xdx]
@@Missing:                                              ;Skip the rest of the last sequence
  test esi, esi
  jz @F
  cmp BYTE ptr [xcx], 0
  je @F
  inc xcx
  shr esi, 1
  jmp @@Missing
@@:
  pop xsi
  pop xdi
  pop xbx
endif

; ----- Single characters -----
@@Scalar:
  repeat 4
    movzx edx, BYTE ptr [xcx]
    test dl, dl
    jz @@Done
    js @@Multi
    inc xcx                                             ;1 BYTE encoding (0xxxxxxx)
    add eax, sizeof(WORD)
  endm
  jmp @@Block

align ALIGN_CODE
@@Multi:
  cmp edx, 11100000y
  jae @@Multi3
  cmp edx, 11000000y
  jb @@Error                                            ;Continuation BYTE without a first BYTE
  add eax, sizeof(WORD)                                 ;2 BYTE encoding (110xxxxx 10xxxxxx)
  cmp BYTE ptr [xcx + 1], 0                             ;Cut off by the ZTC?
  je @@Done
  add xcx, 2
  jmp @@Scalar
align ALIGN_CODE
@@Multi3:
  cmp edx, 11110000y
  jae @@Multi4
  add eax, sizeof(WORD)                                 ;3 BYTE encoding
  cmp BYTE ptr [xcx + 1], 0
  je @@Done
  cmp BYTE ptr [xcx + 2], 0
  je @@Done
  add xcx, 3
  movzx edx, BYTE ptr [xcx]
  cmp edx, 11100000y
  jae @@Multi3                                          ;Often several of them follow each other
  jmp @@Scalar
align ALIGN_CODE
@@Multi4:
  cmp edx, 11111000y
  jae @@Error
  add eax, 2*sizeof(WORD)                               ;4 BYTE encoding => surrogate pair
  cmp BYTE ptr [xcx + 1], 0
  je @@Done
  cmp BYTE ptr [xcx + 2], 0
  je @@Done
  cmp BYTE ptr [xcx + 3], 0
  je @@Done
  add xcx, 4
  jmp @@Scalar

@@Error:
  mov eax, -sizeof(WORD)
@@Done:
  add eax, sizeof(WORD)                                 ;ZTC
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
