; ==================================================================================================
; Title:      BStr2NewStrW_X.inc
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
; Procedure:  BStr2NewStrW
; Purpose:    Create a new STRINGW with the content of a BSTR.
; Arguments:  Arg1: BSTR.
; Return:     xax -> STRINGW. When no longer needed, it must be freed using StrDisposeW.

.code
align ALIGN_CODE
ProcName proc bstr:POINTER
  local pBuffer:PSTRING, dBufferSize:DWORD

  invoke $StrSizeW, bstr
  .if eax != 0
    mov dBufferSize, eax
    invoke GlobalAlloc, GPTR, eax
    mov pBuffer, xax
    invoke $MemClone, xax, bstr, dBufferSize
    mov xax, pBuffer
  .endif
  ret
ProcName endp
