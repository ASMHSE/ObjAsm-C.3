; ==================================================================================================
; Title:      BStrCopy.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCopy_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrCopy_SCL, BStrCopy_SSE2 and BStrCopy_AVX.
;                 ObjMem.inc selects one of them for BStrCopy.
;               - Only the symbol BStrCopy is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrCopy_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCopy
; Purpose:    Copy a BSTR to a destination buffer.
; Arguments:  Arg1: Destination BSTR buffer.
;             Arg2: Source BSTR.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
BStrCopy proc p1:PTR, p2:PTR
  jmp BStrCopy_SCL
BStrCopy endp

OPTION PROC:DEFAULT

end
