; ==================================================================================================
; Title:      BStrLeft.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrLeft_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrLeft_SCL, BStrLeft_SSE2 and BStrLeft_AVX.
;                 ObjMem.inc selects one of them for BStrLeft.
;               - Only the symbol BStrLeft is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrLeft_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrLeft
; Purpose:    Extract the left n characters of the source BSTR.
; Arguments:  Arg1: -> Destination BSTR.
;             Arg2: -> Source BSTR.
;             Arg3: Number of characters to extract.
; Return:     rax = Number of copied characters, not including the ZTC.

OPTION PROC:NONE

.code
align 16
BStrLeft proc p1:PTR, p2:PTR, p3:DWORD
  jmp BStrLeft_SCL
BStrLeft endp

OPTION PROC:DEFAULT

end
