; ==================================================================================================
; Title:      BStrRepChr_X.inc
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, May 2020.
;               - Initial release.
;               - Bitness neutral code.
;             Version C.1.2, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$BStrFillChr textequ @CatStr(<BStrFillChr>, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrRepChr
; Purpose:    Create a new BSTR filled with a given char.
; Arguments:  Arg1: Used character.
;             Arg2: Repetition count.
; Return:     xax -> New BSTR or NULL if failed.

.code
align ALIGN_CODE
ProcName proc uses xbx wChar:CHRW, dReps:DWORD
  invoke BStrAlloc, dReps
  .if xax != NULL
    mov xbx, xax
    invoke $BStrFillChr, xbx, dReps, wChar              ;Sets also the length and the ZTC
    mov xax, xbx
  .endif
  ret
ProcName endp
