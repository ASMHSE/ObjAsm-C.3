; ==================================================================================================
; Title:      StrPosW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrPosW_SCL, StrPosW_SSE2 and StrPosW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrPosW.
;               - Only the symbol StrPosW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrPosW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrPosW
; Purpose:    Find the first occurrence of string 2 in string 1.
; Arguments:  Arg1: -> WIDE string to look in.
;             Arg2: -> WIDE string to search for.
; Return:     rax -> Occurrence or NULL if not found or if string 2 is empty.

OPTION PROC:NONE

.code
align 16
StrPosW proc pString1:PTR, pString2:PTR
  jmp StrPosW_SCL
StrPosW endp

OPTION PROC:DEFAULT

end
