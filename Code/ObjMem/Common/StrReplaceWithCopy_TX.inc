; ==================================================================================================
; Title:      StrReplaceWithCopy_TX.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2024
;               - Initial release.
;               - Character and bitness neutral code.
;             Version C.1.1, March 2025
;               - Indirection bug corrected.
;             Version C.1.2, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$StrNew textequ @CatStr(<StrNew>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrReplaceWithCopyA / StrReplaceWithCopyW
; Purpose:    Dispose a string and replace it with a a copy of another string.
; Arguments:  Arg1: -> -> String to be replaced.
;             Arg2: -> Replacing source string.
; Return:     xax -> Replacing string copy or NULL if failed.

.code
align ALIGN_CODE
ProcName proc ppPrevString:POINTER, pReplString:POINTER
  invoke $StrNew, pReplString
  .if xax != NULL
    invoke StrReplace, ppPrevString, xax
  .endif
  ret
ProcName endp
