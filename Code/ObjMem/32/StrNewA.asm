; ==================================================================================================
; Title:      StrNewA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrNewA_SCL, StrNewA_SSE2 and StrNewA_AVX. ObjMem.inc selects
;                 one of them for the base name StrNewA.
;               - Only the symbol StrNewA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrNewA_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrNewA
; Purpose:    Allocate a new copy of the source string.
;             If the pointer to the source string is NULL, StrNew returns NULL and doesn't allocate
;             any memory space. Otherwise, StrNew makes a duplicate of the source string.
;             The allocated memory space is Length(String) + ZTC.
; Arguments:  Arg1: -> Source ANSI string.
; Return:     eax -> New string copy or NULL if failed.

OPTION PROC:NONE

.code
align 16
StrNewA proc pString:PTR
  jmp StrNewA_SCL
StrNewA endp

OPTION PROC:DEFAULT

end
