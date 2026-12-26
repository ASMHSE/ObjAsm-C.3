; ==================================================================================================
; Title:      StrNewW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrNewW_SCL, StrNewW_SSE2 and StrNewW_AVX. ObjMem.inc selects
;                 one of them for the base name StrNewW.
;               - Only the symbol StrNewW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrNewW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrNewW
; Purpose:    Allocate a new copy of the source string.
;             If the pointer to the source string is NULL, StrNew returns NULL and doesn't allocate
;             any memory space. Otherwise, StrNew makes a duplicate of the source string.
;             The allocated memory space is Length(String) + ZTC.
; Arguments:  Arg1: -> Source WIDE string.
; Return:     eax -> New string copy or NULL if failed.

OPTION PROC:NONE

.code
align 16
StrNewW proc pString:PTR
  jmp StrNewW_SCL
StrNewW endp

OPTION PROC:DEFAULT

end
