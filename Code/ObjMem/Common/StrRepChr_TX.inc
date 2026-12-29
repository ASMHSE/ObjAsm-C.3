; ==================================================================================================
; Title:      StrRepChr_TX.inc
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.1, May 2020
;               - Initial release.
;               - Character, bitness and platform independent code.
;             Version C.1.2, December 2026
;               - The ANSI version no longer writes 1 BYTE beyond the new string.
;             Version C.1.3, December 2026
;               - SCL, SSE2 and AVX variants. The including file must define ProcName and
;                 SIMD_SUFFIX (_SCL, _SSE2 or _AVX). The called procedures use the same instruction
;                 set.
; ==================================================================================================


$StrFillChr textequ @CatStr(<StrFillChr>, %TARGET_STR_AFFIX, %SIMD_SUFFIX)

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRepChrA / StrRepChrW
; Purpose:    Create a new string filled with a given char.
; Arguments:  Arg1: Used character.
;             Arg2: Repetition count.
; Return:     xax -> New string or NULL if failed.

.code
align ALIGN_CODE
ProcName proc uses xbx cChar:CHR, dReps:DWORD
  invoke StrAlloc, dReps
  .if xax != NULL
    mov xbx, xax
    invoke $StrFillChr, xbx, dReps, cChar               ;Sets also the ZTC
    mov xax, xbx
  .endif
  ret
ProcName endp
