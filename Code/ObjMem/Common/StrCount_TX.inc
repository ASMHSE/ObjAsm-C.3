; ==================================================================================================
; Title:      StrCount_TX.inc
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
$StrPos textequ @CatStr(<StrPos>, %$ChrSuffix, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCountA_SCL / _SSE2 / _AVX2, StrCountW_SCL / _SSE2 / _AVX2
; Purpose:    Count the occurrences of a string in another string with case sensitivity.
;             Occurrences that overlap a previous one are not counted.
; Arguments:  Arg1: -> Source string.
;             Arg2: -> Searched string.
; Return:     eax = Number of occurrences. 0 if the searched string is empty.


.code
align ALIGN_CODE
ProcName proc uses xbx xdi pString1:POINTER, pString2:POINTER
if TARGET_BITNESS eq 64
  mov pString1, rcx
  mov pString2, rdx
endif
  invoke $StrLength, pString2
  lea xdi, [sizeof(CHR)*xax]                            ;xdi = size of the searched string
  xor ebx, ebx                                          ;ebx = number of occurrences
  mov xax, pString1
@@Next:
  invoke $StrPos, xax, pString2
  test xax, xax
  jz @@Exit
  inc ebx
  add xax, xdi                                          ;Continue behind this occurrence
  jmp @@Next
@@Exit:
  mov eax, ebx
  ret
ProcName endp
