; ==================================================================================================
; Title:      StrIEndsWith_TX.inc
; Author:     G. Friedrich
; Version:    C.1.0
; Notes:      Version C.1.0, December 2026
;               - Initial release.
;               - Character and bitness neutral code.
;               - The including file must define ProcName and SIMD_SUFFIX (_SCL, _SSE2 or _AVX2).
;               - The other procedures are called in the same variant. If there is no AVX2 variant,
;                 AVX.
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
$StrIStartsWith textequ @CatStr(<StrIStartsWith>, %$ChrSuffix, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrIEndsWithA_SCL / _SSE2 / _AVX2, StrIEndsWithW_SCL / _SSE2 / _AVX2
; Purpose:    Compare the ending of a string without case sensitivity.
;             Only the letters "A".."Z" and "a".."z" are compared without case sensitivity.
; Arguments:  Arg1: -> Analyzed string.
;             Arg2: -> Suffix string.
; Return:     eax = TRUE if the ending matches, otherwise FALSE. An empty suffix always matches.


.code
align ALIGN_CODE
ProcName proc uses xbx pString:POINTER, pSuffix:POINTER
if TARGET_BITNESS eq 64
  mov pString, rcx
  mov pSuffix, rdx
endif
  invoke $StrLength, pString
  mov ebx, eax                                          ;ebx = string length
  invoke $StrLength, pSuffix
  sub ebx, eax                                          ;ebx = start of the ending
  jb @@False                                            ;The suffix is longer
  mov xax, pString
  lea xax, [xax + sizeof(CHR)*xbx]
  invoke $StrIStartsWith, xax, pSuffix
  ret
@@False:
  xor eax, eax
  ret
ProcName endp
