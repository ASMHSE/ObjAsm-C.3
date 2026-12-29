; ==================================================================================================
; Title:      StrW2NewBStr_X.inc
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.1, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$StrSizeW textequ @CatStr(<StrSizeW>, %SIMD_SUFFIX)
$MemClone textequ @CatStr(<MemClone>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2NewBStr
; Purpose:    Create a new BSTR with the content of a STRINGW.
; Arguments:  Arg1: -> STRINGW.
; Return:     xax = BSTR. When no longer needed, it must be freed using BStrDispose or
;             SysFreeString.

.code
align ALIGN_CODE
ProcName proc pStringW:POINTER
  local bstr:BSTR, dBufferSize:DWORD

  invoke $StrSizeW, pStringW
  .if eax != 0
    mov dBufferSize, eax
    mov bstr, $invoke(BStrAlloc, eax)
    mov ecx, dBufferSize
    sub ecx, sizeof(CHRW)                               ;This value does not include the ZTC
    mov [xax - sizeof DWORD], ecx
    invoke $MemClone, xax, pStringW, dBufferSize
    mov xax, bstr
  .endif
  ret
ProcName endp
