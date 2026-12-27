; ==================================================================================================
; Title:      StrCatCharA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCatCharA_SCL, StrCatCharA_SSE2 and StrCatCharA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCatCharA.
;               - Only the symbol StrCatCharA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCatCharA_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatCharA
; Purpose:    Append a character to the end of a string.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
StrCatCharA proc p1:PTR, dChar:DWORD
  jmp StrCatCharA_SCL
StrCatCharA endp

OPTION PROC:DEFAULT

end
