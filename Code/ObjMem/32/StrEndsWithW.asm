; ==================================================================================================
; Title:      StrEndsWithW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, April 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by StrEndsWithW_SCL, StrEndsWithW_SSE2 and StrEndsWithW_AVX2.
;                 ObjMem.inc selects one of them for StrEndsWithW.
;               - Only the symbol StrEndsWithW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrEndsWithW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndsWithW
; Purpose:    Compare the ending of a string.
; Arguments:  Arg1: -> Analized string.
;             Arg2: -> Suffix string.
; Return:     eax = TRUE of the ending matches, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
StrEndsWithW proc p1:PTR, p2:PTR
  jmp StrEndsWithW_SCL
StrEndsWithW endp

OPTION PROC:DEFAULT

end
