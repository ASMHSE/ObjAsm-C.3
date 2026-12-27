; ==================================================================================================
; Title:      StrRev_SCL_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - Swaps an XWORD (ANSI) or a DWORD (WIDE) from both ends at once. The rest is done
;                 with blocks that overlap.
; ==================================================================================================

if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrLength textequ @CatStr(<StrLength>, %$ChrSuffix, <_SCL>)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRevA_SCL / _SSE2 / _AVX2, StrRevW_SCL / _SSE2 / _AVX2
; Purpose:    Reverse the characters of a string in place.
;             WIDE: surrogate pairs are not kept together.
; Arguments:  Arg1: -> String.
; Return:     xax -> String.


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $RegA textequ <edx>
  $RegB textequ <ebx>
  $BlockSize = sizeof(DWORD)
else
  $RegA textequ <xdx>
  $RegB textequ <xbx>
  $BlockSize = sizeof(XWORD)
endif

.code
align ALIGN_CODE
ProcName proc uses xbx pString:POINTER
if TARGET_BITNESS eq 64
  mov pString, rcx
endif
  invoke $StrLength, pString
  mov xcx, pString                                      ;xcx -> first character
  lea xax, [xcx + sizeof(CHR)*xax]                      ;xax -> behind the last character
  jmp @@Test

align ALIGN_CODE
@@Next:
  mov $RegA, [xcx]
  mov $RegB, [xax - $BlockSize]
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  rol $RegA, 16
  rol $RegB, 16
else
  bswap $RegA
  bswap $RegB
endif
  mov [xax - $BlockSize], $RegA
  mov [xcx], $RegB
  add xcx, $BlockSize
  sub xax, $BlockSize
@@Test:
  lea xdx, [xcx + 2*$BlockSize]
  cmp xdx, xax
  jbe @@Next

  sub xdx, $BlockSize                                   ;Less than 2 blocks left
  cmp xdx, xax
  ja @@Small
  mov $RegA, [xcx]                                      ;The blocks may overlap
  mov $RegB, [xax - $BlockSize]
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  rol $RegA, 16
  rol $RegB, 16
else
  bswap $RegA
  bswap $RegB
endif
  mov [xax - $BlockSize], $RegA
  mov [xcx], $RegB
  jmp @@Exit

@@Small:
if TARGET_STR_TYPE eq STR_TYPE_ANSI
  if TARGET_BITNESS eq 64
    lea rdx, [rcx + 4]
    cmp rdx, rax
    ja @@Bytes
    mov edx, [rcx]                                      ;4 to 7 BYTEs left
    mov ebx, [rax - 4]
    bswap edx
    bswap ebx
    mov [rax - 4], edx
    mov [rcx], ebx
    jmp @@Exit
@@Bytes:
  endif
  lea xdx, [xcx + 2]
  cmp xdx, xax
  ja @@Exit
  mov dl, [xcx]                                         ;2 or 3 BYTEs left
  mov bl, [xax - 1]
  mov [xax - 1], dl
  mov [xcx], bl
endif
@@Exit:
  mov xax, pString
  ret
ProcName endp
