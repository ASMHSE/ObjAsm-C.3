; ==================================================================================================
; Title:      StrLength_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Replaces the separate 32 and 64 bit versions.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX).
; ==================================================================================================


if TARGET_STR_TYPE eq STR_TYPE_WIDE
  $ChrSuffix textequ <W>
else
  $ChrSuffix textequ <A>
endif
$StrSize textequ @CatStr(<StrSize>, %$ChrSuffix, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLengthA_SCL / _SSE2 / _AVX, StrLengthW_SCL / _SSE2 / _AVX
; Purpose:    Determine the length of a string not including the zero terminating character.
; Arguments:  Arg1: -> Source string.
; Return:     eax = Length of the string in characters.

.code
OPTION PROC:NONE
align ALIGN_CODE
ProcName proc pString:POINTER
if TARGET_BITNESS eq 32
  invoke $StrSize, POINTER ptr [esp + 4]
else
  invoke $StrSize, rcx
endif
if TARGET_STR_TYPE eq STR_TYPE_WIDE
  shr eax, 1
endif
  dec eax
if TARGET_BITNESS eq 32
  ret 4
else
  ret
endif
ProcName endp
OPTION PROC:DEFAULT
