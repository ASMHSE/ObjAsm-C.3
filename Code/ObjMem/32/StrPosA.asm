; ==================================================================================================
; Title:      StrPosA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrPosA_SCL, StrPosA_SSE2 and StrPosA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrPosA.
;               - Only the symbol StrPosA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrPosA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrPosA
; Purpose:    Find the first occurrence of string 2 in string 1.
; Arguments:  Arg1: -> ANSI string to look in.
;             Arg2: -> ANSI string to search for.
; Return:     eax -> Occurrence or NULL if not found or if string 2 is empty.

OPTION PROC:NONE

.code
align 16
StrPosA proc pString1:PTR, pString2:PTR
  jmp StrPosA_SCL
StrPosA endp

OPTION PROC:DEFAULT

end
