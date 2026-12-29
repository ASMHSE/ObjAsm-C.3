; ==================================================================================================
; Title:      BStrEndsWith_X.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.1, April 2020.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.2, December 2026
;               - Returns FALSE if the suffix is longer than the string. Before, the memory in front
;                 of the string was compared.
;             Version C.1.3, December 2026
;               - SCL, SSE2 and AVX2 variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX2). The called procedures use the same instruction
;                 set or, if they have no AVX2 variant, AVX.
; ==================================================================================================


$MemComp textequ @CatStr(<MemComp>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrEndsWith
; Purpose:    Compare the ending of a BSTR.
; Arguments:  Arg1: -> Analized BSTR.
;             Arg2: -> Suffix BSTR.
; Return:     eax = TRUE of the ending matches, otherwise FALSE.

.code
align ALIGN_CODE
ProcName proc pString:POINTER, pSuffix:POINTER
  ?mov xdx, pSuffix
  mov xax, pString
  mov ecx, [xax - 4]                                    ;Byte count of the analized BSTR without ZTC
  cmp ecx, [xdx - 4]
  jb @F                                                 ;The suffix is longer than the string
  add xcx, xax
  mov eax, [xdx - 4]
  sub xcx, xax
  invoke $MemComp, xcx, xdx, eax
  test eax, eax
  jnz @F
  mov eax, TRUE
  ret
@@:
  xor eax, eax
  ret
ProcName endp
