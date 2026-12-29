; ==================================================================================================
; Title:      StrRepChrA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, May 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by StrRepChrA_SCL, StrRepChrA_SSE2 and StrRepChrA_AVX.
;                 ObjMem.inc selects one of them for StrRepChrA.
;               - Only the symbol StrRepChrA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrRepChrA_SCL proto :DWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRepChrA
; Purpose:    Create a new string filled with a given char.
; Arguments:  Arg1: Used character.
;             Arg2: Repetition count.
; Return:     eax -> New string or NULL if failed.

OPTION PROC:NONE

.code
align 16
StrRepChrA proc p1:DWORD, p2:DWORD
  jmp StrRepChrA_SCL
StrRepChrA endp

OPTION PROC:DEFAULT

end
