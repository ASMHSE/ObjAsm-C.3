; ==================================================================================================
; Title:      BStrStartsWith_X.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, April 2020.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.2, December 2026
;               - SCL, SSE2 and AVX2 variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX2). The called procedures use the same instruction
;                 set or, if they have no AVX2 variant, AVX.
; ==================================================================================================


$StrCCompW textequ @CatStr(<StrCCompW>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrStartsWith
; Purpose:    Compare the beginning of a BSTR.
; Arguments:  Arg1: -> Analized BSTR.
;             Arg2: -> Prefix BSTR.
; Return:     eax = TRUE of the beginning matches, otherwise FALSE.

.code
align ALIGN_CODE
ProcName proc pString:POINTER, pPrefix:POINTER
  ?mov xdx, pPrefix
  ?mov xcx, pString
  mov eax, [xdx - 4]                                    ;Byte count of the prefix BSTR without ZTC
  shr eax, 1                                            ;Calculate the max number of chars
  invoke $StrCCompW, xcx, xdx, eax
  .if eax == 0
    mov eax, TRUE
  .else
    xor eax, eax
  .endif
  ret
ProcName endp
