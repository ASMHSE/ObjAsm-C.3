; ==================================================================================================
; Title:      StrEndsWithA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, April 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by StrEndsWithA_SCL, StrEndsWithA_SSE2 and StrEndsWithA_AVX2.
;                 ObjMem.inc selects one of them for StrEndsWithA.
;               - Only the symbol StrEndsWithA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrEndsWithA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndsWithA
; Purpose:    Compare the ending of a string.
; Arguments:  Arg1: -> Analized string.
;             Arg2: -> Suffix string.
; Return:     eax = TRUE of the ending matches, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
StrEndsWithA proc p1:PTR, p2:PTR
  jmp StrEndsWithA_SCL
StrEndsWithA endp

OPTION PROC:DEFAULT

end
