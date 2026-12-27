; ==================================================================================================
; Title:      StrCatCharW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrCatCharW_SCL, StrCatCharW_SSE2 and StrCatCharW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrCatCharW.
;               - Only the symbol StrCatCharW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrCatCharW_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatCharW
; Purpose:    Append a character to the end of a string.
; Arguments:  Arg1: -> Destination string.
;             Arg2: Character.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
StrCatCharW proc p1:PTR, dChar:DWORD
  jmp StrCatCharW_SCL
StrCatCharW endp

OPTION PROC:DEFAULT

end
