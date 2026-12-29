; ==================================================================================================
; Title:      BStrMove.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrMove_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrMove_SCL, BStrMove_SSE2 and BStrMove_AVX.
;                 ObjMem.inc selects one of them for BStrMove.
;               - Only the symbol BStrMove is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrMove_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrMove
; Purpose:    Move part of a BSTR. The ZTC is not appended automatically.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Character count.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
BStrMove proc p1:PTR, p2:PTR, p3:DWORD
  jmp BStrMove_SCL
BStrMove endp

OPTION PROC:DEFAULT

end
