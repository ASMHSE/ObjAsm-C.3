; ==================================================================================================
; Title:      StrRepChrW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, May 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by StrRepChrW_SCL, StrRepChrW_SSE2 and StrRepChrW_AVX.
;                 ObjMem.inc selects one of them for StrRepChrW.
;               - Only the symbol StrRepChrW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrRepChrW_SCL proto :DWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRepChrW
; Purpose:    Create a new string filled with a given char.
; Arguments:  Arg1: Used character.
;             Arg2: Repetition count.
; Return:     eax -> New string or NULL if failed.

OPTION PROC:NONE

.code
align 16
StrRepChrW proc p1:DWORD, p2:DWORD
  jmp StrRepChrW_SCL
StrRepChrW endp

OPTION PROC:DEFAULT

end
