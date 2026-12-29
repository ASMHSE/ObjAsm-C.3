; ==================================================================================================
; Title:      StrA2NewStrW_X.inc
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


$StrLengthA textequ @CatStr(<StrLengthA>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2NewStrW
; Purpose:    Create a new StringW with the content of a STRINGA.
; Arguments:  Arg1: -> STRINGA.
; Return:     xax -> STRINGW. When no longer needed, it must be freed using StrDisposeW.

.code
align ALIGN_CODE
ProcName proc pStringA:POINTER
  local pStringW:PSTRINGW, dCharCount:DWORD

  invoke $StrLengthA, pStringA
  mov dCharCount, eax
  invoke StrAllocW, eax
  .if xax != NULL
    mov pStringW, xax
    inc dCharCount
    invoke MultiByteToWideChar, CP_ACP, 0, pStringA, dCharCount, xax, dCharCount
    mov xax, pStringW
  .endif
  ret
ProcName endp
