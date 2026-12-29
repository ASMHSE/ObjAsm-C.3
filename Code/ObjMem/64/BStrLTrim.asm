; ==================================================================================================
; Title:      BStrLTrim.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrTrim_X.inc.
;               - Correct result if source and destination overlap.
;               - The length is returned.
;             Version C.1.2, December 2026
;               - Replaced by BStrLTrim_SCL, BStrLTrim_SSE2 and BStrLTrim_AVX2.
;                 ObjMem.inc selects one of them for BStrLTrim.
;               - Only the symbol BStrLTrim is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrLTrim_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLTrim
; Purpose:    Trim blank characters from the beginning of a BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
; Return:     eax = Length of the destination BSTR in characters.

OPTION PROC:NONE

.code
align 16
BStrLTrim proc p1:PTR, p2:PTR
  jmp BStrLTrim_SCL
BStrLTrim endp

OPTION PROC:DEFAULT

end
