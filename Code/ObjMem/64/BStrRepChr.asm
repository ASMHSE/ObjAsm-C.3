; ==================================================================================================
; Title:      BStrRepChr,asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, May 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by BStrRepChr_SCL, BStrRepChr_SSE2 and BStrRepChr_AVX.
;                 ObjMem.inc selects one of them for BStrRepChr.
;               - Only the symbol BStrRepChr is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrRepChr_SCL proto :DWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrRepChr
; Purpose:    Create a new BSTR filled with a given char.
; Arguments:  Arg1: Used character.
;             Arg2: Repetition count.
; Return:     rax -> New BSTR or NULL if failed.

OPTION PROC:NONE

.code
align 16
BStrRepChr proc p1:DWORD, p2:DWORD
  jmp BStrRepChr_SCL
BStrRepChr endp

OPTION PROC:DEFAULT

end
