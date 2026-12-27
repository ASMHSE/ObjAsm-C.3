; ==================================================================================================
; Title:      StrSpan_SIMD_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SSE2 or _AVX2).
;               - Used for StrSpan (SPAN_NOT = FALSE) and StrCSpan (SPAN_NOT = TRUE).
;               - Sets of up to 4 (StrSpan) or 3 (StrCSpan) characters are compared at once. Larger
;                 sets and WIDE strings on odd addresses are passed to the scalar version.
;               - Page safe: all loads are aligned and contain at least 1 BYTE of the string.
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

.code
align ALIGN_CODE
ProcName proc uses xbx pString:POINTER, pCharSet:POINTER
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
  $$vEnd
@@Scalar:
  invoke $SclName, xbx, pCharSet
  ret
ProcName endp
