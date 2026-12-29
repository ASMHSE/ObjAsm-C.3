; ==================================================================================================
; Title:      BStrEndsWith.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, April 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by BStrEndsWith_SCL, BStrEndsWith_SSE2 and BStrEndsWith_AVX2.
;                 ObjMem.inc selects one of them for BStrEndsWith.
;               - Only the symbol BStrEndsWith is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrEndsWith_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrEndsWith
; Purpose:    Compare the ending of a BSTR.
; Arguments:  Arg1: -> Analized BSTR.
;             Arg2: -> Suffix BSTR.
; Return:     eax = TRUE of the ending matches, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
BStrEndsWith proc p1:PTR, p2:PTR
  jmp BStrEndsWith_SCL
BStrEndsWith endp

OPTION PROC:DEFAULT

end
