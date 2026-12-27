; ==================================================================================================
; Title:      StrCCatCharA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCCatCharA_SCL, StrCCatCharA_SSE2 and StrCCatCharA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCCatCharA.
;               - Only the symbol StrCCatCharA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCCatCharA_SCL proto :PTR, :DWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCCatCharA
; Purpose:    Append a character to the end of a string with length limitation.
;             Nothing is changed if the string already has dMaxChars or more characters.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
;             Arg3: Maximal number of characters of the destination string, excluding the ZTC.
;                   -1 = no limitation.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
StrCCatCharA proc p1:PTR, dChar:DWORD, dMaxChars:DWORD
  jmp StrCCatCharA_SCL
StrCCatCharA endp

OPTION PROC:DEFAULT

end
