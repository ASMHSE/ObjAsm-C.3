; ==================================================================================================
; Title:      StrStartsWithW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, April 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by StrStartsWithW_SCL, StrStartsWithW_SSE2 and StrStartsWithW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrStartsWithW.
;               - Only the symbol StrStartsWithW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrStartsWithW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrStartsWithW
; Purpose:    Compare the beginning of a string with case sensitivity.
; Arguments:  Arg1: -> Analyzed string.
;             Arg2: -> Prefix string.
; Return:     eax = TRUE if the beginning matches, otherwise FALSE. An empty prefix always matches.

OPTION PROC:NONE

.code
align 16
StrStartsWithW proc p1:PTR, p2:PTR
  jmp StrStartsWithW_SCL
StrStartsWithW endp

OPTION PROC:DEFAULT

end
