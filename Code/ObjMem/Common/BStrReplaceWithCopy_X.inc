; ==================================================================================================
; Title:      BStrReplaceWithCopy_X.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2026
;               - Initial release.
;               - Character and bitness neutral code.
;             Version C.1.2, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$BStrNew textequ @CatStr(<BStrNew>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrReplaceWithCopy
; Purpose:    Dispose a BSTR and replace it with a a copy of another BSTR.
; Arguments:  Arg1: -> -> BSTR to be replaced.
;             Arg2: -> Replacing source BSTR.
; Return:     xax -> Replacing BSTR copy or NULL if failed.

.code
align ALIGN_CODE
ProcName proc ppPrevBStr:POINTER, pReplBStr:POINTER
  invoke $BStrNew, pReplBStr
  .if xax != NULL
    invoke BStrReplace, ppPrevBStr, xax
  .endif
  ret
ProcName endp
