; ==================================================================================================
; Title:      BStrStartsWith.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.1, April 2020
;               - Initial release.
;             Version C.1.2, December 2026
;               - Replaced by BStrStartsWith_SCL, BStrStartsWith_SSE2 and BStrStartsWith_AVX2.
;                 ObjMem.inc selects one of them for BStrStartsWith.
;               - Only the symbol BStrStartsWith is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrStartsWith_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrStartsWith
; Purpose:    Compare the beginning of a BSTR.
; Arguments:  Arg1: -> Analized BSTR.
;             Arg2: -> Prefix BSTR.
; Return:     eax = TRUE of the beginning matches, otherwise FALSE.

OPTION PROC:NONE

.code
align 16
BStrStartsWith proc p1:PTR, p2:PTR
  jmp BStrStartsWith_SCL
BStrStartsWith endp

OPTION PROC:DEFAULT

end
