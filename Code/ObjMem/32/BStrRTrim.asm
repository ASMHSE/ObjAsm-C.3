; ==================================================================================================
; Title:      BStrRTrim.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrTrim_X.inc.
;               - Correct result if source and destination overlap.
;               - The length is returned.
;             Version C.1.2, December 2026
;               - Replaced by BStrRTrim_SCL, BStrRTrim_SSE2 and BStrRTrim_AVX2.
;                 ObjMem.inc selects one of them for BStrRTrim.
;               - Only the symbol BStrRTrim is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrRTrim_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrRTrim
; Purpose:    Trim blank characters from the end of a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
; Return:     eax = Length of the destination BSTR in characters.

OPTION PROC:NONE

.code
align 16
BStrRTrim proc p1:PTR, p2:PTR
  jmp BStrRTrim_SCL
BStrRTrim endp

OPTION PROC:DEFAULT

end
