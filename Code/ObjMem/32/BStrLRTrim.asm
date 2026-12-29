; ==================================================================================================
; Title:      BStrLRTrim.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrTrim_X.inc.
;               - Correct result if source and destination overlap.
;               - The length is returned.
;             Version C.1.2, December 2026
;               - Replaced by BStrLRTrim_SCL, BStrLRTrim_SSE2 and BStrLRTrim_AVX2.
;                 ObjMem.inc selects one of them for BStrLRTrim.
;               - Only the symbol BStrLRTrim is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrLRTrim_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLRTrim
; Purpose:    Trim blank characters from the beginning and the end of a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
; Return:     eax = Length of the destination BSTR in characters.

OPTION PROC:NONE

.code
align 16
BStrLRTrim proc p1:PTR, p2:PTR
  jmp BStrLRTrim_SCL
BStrLRTrim endp

OPTION PROC:DEFAULT

end
