; ==================================================================================================
; Title:      StrStartsWithA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, April 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by StrStartsWithA_SCL, StrStartsWithA_SSE2 and StrStartsWithA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrStartsWithA.
;               - Only the symbol StrStartsWithA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrStartsWithA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrStartsWithA
; Purpose:    Compare the beginning of a string with case sensitivity.
; Arguments:  Arg1: -> Analyzed string.
;             Arg2: -> Prefix string.
; Return:     eax = TRUE if the beginning matches, otherwise FALSE. An empty prefix always matches.

OPTION PROC:NONE

.code
align 16
StrStartsWithA proc p1:PTR, p2:PTR
  jmp StrStartsWithA_SCL
StrStartsWithA endp

OPTION PROC:DEFAULT

end
