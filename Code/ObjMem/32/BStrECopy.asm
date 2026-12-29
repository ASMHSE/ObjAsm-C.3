; ==================================================================================================
; Title:      BStrECopy.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrECopy_X.inc.
;               - Overlapping strings are copied correctly.
;             Version C.1.2, December 2026
;               - Replaced by BStrECopy_SCL, BStrECopy_SSE2 and BStrECopy_AVX.
;                 ObjMem.inc selects one of them for BStrECopy.
;               - Only the symbol BStrECopy is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrECopy_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrECopy
; Purpose:    Copy a BSTR to a buffer and return the address of the ZTC.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR buffer.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
BStrECopy proc p1:PTR, p2:PTR
  jmp BStrECopy_SCL
BStrECopy endp

OPTION PROC:DEFAULT

end
