; ==================================================================================================
; Title:      StrSpan_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SSE2 or _AVX2).
;               - Used for StrSpan (SPAN_NOT = FALSE) and StrCSpan (SPAN_NOT = TRUE).
;               - Sets of up to 4 (StrSpan) or 3 (StrCSpan) characters are compared at once. Larger
;                 sets and WIDE strings on odd addresses are passed to the scalar version.
;               - Page safe: all loads are aligned and contain at least 1 BYTE of the string.
;             Version C.1.1, December 2026
;               - AVX2: larger sets (WIDE: with characters below 100h) are searched with a
;                 table that classifies 32 BYTEs at once, no longer with the scalar version.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
if SPAN_NOT
  $SclName textequ @CatStr(<StrCSpan>, %$ChrSuffix, <_SCL>)
else
  $SclName textequ @CatStr(<StrSpan>, %$ChrSuffix, <_SCL>)
endif
% include &ObjMemPath&Common\StrMacros_X.inc

; --------------------------------------------------------------------------------------------------
; Procedure:  StrSpanA_SCL / _SSE2 / _AVX2, StrSpanW_SCL / _SSE2 / _AVX2
; Purpose:    Count the characters at the beginning of a string that belong to a character set.
; Arguments:  Arg1: -> String.
;             Arg2: -> Character set (string).
; Return:     eax = Number of characters.

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCSpanA_SCL / _SSE2 / _AVX2, StrCSpanW_SCL / _SSE2 / _AVX2
; Purpose:    Count the characters at the beginning of a string that do not belong to a character
;             set.
; Arguments:  Arg1: -> String.
;             Arg2: -> Character set (string).
; Return:     eax = Number of characters. It is the string length if no character of the set was
;             found.


; --------------------------------------------------------------------------------------------------
; Macro:      $$SpanBlock
; Purpose:    Compare a block with the set.
; Arguments:  None. Expects xax -> Aligned block.
; Return:     edx = Mask of the BYTEs that end the search.

$$SpanBlock macro
  $$vLoad 4, <$Vec ptr [xax]>
  $$vEq 4, $V0
  $$vLoad 5, <$Vec ptr [xax]>
  $$vEq 5, $V1
  $$vOr 4, $V5
  $$vLoad 5, <$Vec ptr [xax]>
  $$vEq 5, $V2
  $$vOr 4, $V5
  $$vLoad 5, <$Vec ptr [xax]>
  $$vEq 5, $V3
  $$vOr 4, $V5
  $$vMask edx, 4
ife SPAN_NOT
  if SIMD_BYTES eq 32
    not edx
  else
    xor edx, 0FFFFh
  endif
endif
endm

if SIMD_BYTES eq 32

; --------------------------------------------------------------------------------------------------
; Macro:      $$TableBlock
; Purpose:    Classify a block with the table of the set. The low nibble of a character selects the
;             BYTE and the high nibble the bit. The first 16 BYTEs belong to the characters 00h to
;             7Fh, the others to the characters 80h to FFh.
; Arguments:  None. Expects xax -> Aligned block.
; Return:     edx = Mask of the BYTEs that end the search.

$$TableBlock macro
  vmovdqa ymm3, ymmword ptr [xax]
  vpxor ymm5, ymm3, ymmword ptr Span_80
  vpshufb ymm4, ymm0, ymm3                              ;0 if the character is above 7Fh
  vpshufb ymm5, ymm1, ymm5                              ;0 if the character is below 80h
  vpor ymm4, ymm4, ymm5
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  vpxor ymm5, ymm5, ymm5
  vpcmpeqb ymm5, ymm5, ymm3
  vpmovmskb ecx, ymm5                                   ;High BYTE = 0
endif
  vpsrlw ymm3, ymm3, 4
  vpand ymm3, ymm3, ymmword ptr Span_0F
  vpshufb ymm3, ymm2, ymm3                              ;Bit of the high nibble
  vpand ymm4, ymm4, ymm3
  vpcmpeqb ymm4, ymm4, ymm3
  vpmovmskb edx, ymm4
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr ecx, 1
  and edx, 55555555h
  and edx, ecx
  ife SPAN_NOT
    xor edx, 55555555h
  endif
else
  ife SPAN_NOT
    not edx
  endif
endif
endm

.const
align 16
Span_80   db 32 dup(80h)
Span_0F   db 32 dup(0Fh)
Span_Bit  db 1, 2, 4, 8, 16, 32, 64, 128, 1, 2, 4, 8, 16, 32, 64, 128
endif

.code
align ALIGN_CODE
ProcName proc uses xbx pString:POINTER, pCharSet:POINTER
if SIMD_BYTES eq 32
  local bTable[32]:BYTE
endif
if TARGET_BITNESS eq 32
  mov ebx, pString
  mov edx, pCharSet
else
  mov rbx, rcx
  mov pCharSet, rdx
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test bl, 1                                            ;Odd address => WCHARs are never aligned
  jnz @@Scalar
endif

  ;Load the set. Unused registers repeat a character
if SPAN_NOT
  $$vZero 0                                             ;The ZTC ends the search too
  $$vZero 1
  $$vZero 2
  $$vZero 3
  movzx eax, CHR ptr [xdx]
  test eax, eax
  jz @@SetDone
  $$vSplat 1, eax
  movzx eax, CHR ptr [xdx + sizeof(CHR)]
  test eax, eax
  jz @@SetDone
  $$vSplat 2, eax
  movzx eax, CHR ptr [xdx + 2*sizeof(CHR)]
  test eax, eax
  jz @@SetDone
  $$vSplat 3, eax
  cmp CHR ptr [xdx + 3*sizeof(CHR)], 0
  jne @@TooLarge
else
  movzx eax, CHR ptr [xdx]
  test eax, eax
  jz @@Zero
  $$vSplat 0, eax
  $$vLoad 1, $V0
  $$vLoad 2, $V0
  $$vLoad 3, $V0
  movzx eax, CHR ptr [xdx + sizeof(CHR)]
  test eax, eax
  jz @@SetDone
  $$vSplat 1, eax
  movzx eax, CHR ptr [xdx + 2*sizeof(CHR)]
  test eax, eax
  jz @@SetDone
  $$vSplat 2, eax
  movzx eax, CHR ptr [xdx + 3*sizeof(CHR)]
  test eax, eax
  jz @@SetDone
  $$vSplat 3, eax
  cmp CHR ptr [xdx + 4*sizeof(CHR)], 0
  jne @@TooLarge
endif

@@SetDone:
  mov ecx, ebx
  and ecx, SIMD_BYTES - 1                               ;ecx = BYTEs in front of the string
  mov xax, xbx
  and xax, -SIMD_BYTES                                  ;xax -> first aligned block
  $$SpanBlock
  shr edx, cl                                           ;Discard the BYTEs in front of the string
  shl edx, cl
  test edx, edx
  jnz @@Found

align ALIGN_CODE
@@Next:
  add xax, SIMD_BYTES
  $$SpanBlock
  test edx, edx
  jz @@Next
@@Found:
  bsf edx, edx
  add xax, xdx
  sub xax, xbx
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr xax, 1                                            ;BYTEs => characters
endif
  $$vEnd
  ret

ife SPAN_NOT
@@Zero:
  xor eax, eax                                          ;Empty set
  ret
endif
@@TooLarge:
if SIMD_BYTES eq 32
  ??mov pString, rbx
  vpxor xmm0, xmm0, xmm0
  vmovdqu ymmword ptr bTable, ymm0
  vbroadcasti128 ymm2, OWORD ptr Span_Bit
if SPAN_NOT
  mov bTable, 1                                         ;The ZTC ends the search too
endif
  movzx eax, CHR ptr [xdx]
@@SetNext:
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  test ah, ah
  jnz @@Above255                                        ;Characters above 0FFh are not in the table
endif
  add xdx, sizeof(CHR)
  mov ecx, eax
  and ecx, 0Fh                                          ;The low nibble selects a WORD
  shr eax, 4                                            ;The high nibble is the bit number
  movzx ebx, WORD ptr bTable[2*xcx]
  bts ebx, eax
  mov WORD ptr bTable[2*xcx], bx
  movzx eax, CHR ptr [xdx]
  test eax, eax
  jnz @@SetNext
  ;Low BYTEs = characters 00h to 7Fh, high BYTEs = characters 80h to FFh
  vmovdqu xmm3, xmmword ptr bTable
  vmovdqu xmm4, xmmword ptr bTable[16]
  vpsrlw xmm5, xmm3, 8
  vpsrlw xmm1, xmm4, 8
  vpackuswb xmm1, xmm5, xmm1
  vpsllw xmm3, xmm3, 8
  vpsllw xmm4, xmm4, 8
  vpsrlw xmm3, xmm3, 8
  vpsrlw xmm4, xmm4, 8
  vpackuswb xmm0, xmm3, xmm4
  vinserti128 ymm0, ymm0, xmm0, 1
  vinserti128 ymm1, ymm1, xmm1, 1
  mov xbx, pString
  mov xax, xbx
  and xax, -SIMD_BYTES                                  ;xax -> first aligned block
  $$TableBlock
  mov ecx, ebx
  and ecx, SIMD_BYTES - 1                               ;ecx = BYTEs in front of the string
  shr edx, cl                                           ;Discard the BYTEs in front of the string
  shl edx, cl
  test edx, edx
  jnz @@Found

align ALIGN_CODE
@@TableNext:
  add xax, SIMD_BYTES
  $$TableBlock
  test edx, edx
  jz @@TableNext
  jmp @@Found

@@Above255:
  mov xbx, pString
endif
  $$vEnd
@@Scalar:
  invoke $SclName, xbx, pCharSet
  ret
ProcName endp
