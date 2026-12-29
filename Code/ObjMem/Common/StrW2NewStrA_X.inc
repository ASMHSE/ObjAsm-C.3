; ==================================================================================================
; Title:      StrW2NewStrA_X.inc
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


$StrLengthW textequ @CatStr(<StrLengthW>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2NewStrA
; Purpose:    Create a new StringA with the content of a STRINGW.
; Arguments:  Arg1: -> STRINGW.
; Return:     xax -> STRINGW. When no longer needed, it must be freed using StrDisposeA.

.code
align ALIGN_CODE
ProcName proc pStringW:POINTER
  local pStringA:PSTRINGA, dCharCount:DWORD

  invoke $StrLengthW, pStringW
  mov dCharCount, eax
  invoke StrAllocA, eax
  .if xax != NULL
    mov pStringA, xax
    inc dCharCount
    invoke WideCharToMultiByte, CP_ACP, 0, pStringW, dCharCount, xax, dCharCount, NULL, NULL
    mov xax, pStringA
  .endif
  ret
ProcName endp
