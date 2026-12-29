; ==================================================================================================
; Title:      StrEndsWith_TX.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, December 2020.
;               - xbx preservation added by HSE.
;             Version C.1.1, April 2020.
;               - Initial release.
;               - Character, bitness and platform independent code.
;             Version C.1.3, December 2026
;               - SCL, SSE2 and AVX2 variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX2). The called procedures use the same instruction
;                 set or, if they have no AVX2 variant, AVX.
;               - Unsigned address comparison (32 bit strings around 80000000h).
; ==================================================================================================


ifidn SIMD_SUFFIX, <_AVX2>
  $LowSuffix textequ <_AVX>                             ;No AVX2 variant available
else
  $LowSuffix textequ SIMD_SUFFIX
endif
$StrEnd textequ @CatStr(<StrEnd>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)
$StrSize textequ @CatStr(<StrSize>, %TARGET_STR_AFFIX, %$LowSuffix)
$MemComp textequ @CatStr(<MemComp>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndsWithA / StrEndsWithW
; Purpose:    Compare the ending of a string.
; Arguments:  Arg1: -> Analized string.
;             Arg2: -> Suffix string.
; Return:     eax = TRUE of the ending matches, otherwise FALSE.

.code
align ALIGN_CODE
ProcName proc uses xbx pString:POINTER, pSuffix:POINTER
  invoke $StrEnd, pString
  mov xbx, xax
  invoke $StrSize, pSuffix
  sub xax, sizeof(CHR)                                  ;Skip ZTC
  sub xbx, xax
  cmp xbx, pString
  jb @F                                                 ;The suffix is longer than the string
  invoke $MemComp, xbx, pSuffix, eax
  test eax, eax
  jnz @F
  mov eax, TRUE
  ret
@@:
  xor eax, eax
  ret
ProcName endp
