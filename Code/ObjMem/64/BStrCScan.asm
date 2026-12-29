; ==================================================================================================
; Title:      BStrCScan.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrCScan_X.inc.
;               - Returns NULL if the maximal character count is zero.
;             Version C.1.2, December 2026
;               - Replaced by BStrCScan_SCL, BStrCScan_SSE2 and BStrCScan_AVX2.
;                 ObjMem.inc selects one of them for BStrCScan.
;               - Only the symbol BStrCScan is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrCScan_SCL proto :PTR, :DWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrCScan
; Purpose:    Scan from the beginning of a BSTR for a character with length limitation.
; Arguments:  Arg1: -> Source WIDE string.
;             Arg2: Maximal character count.
;             Arg3: WIDE character to search for.
; Return:     rax -> Character address or NULL if not found.

OPTION PROC:NONE

.code
align 16
BStrCScan proc p1:PTR, p2:DWORD, p3:DWORD
  jmp BStrCScan_SCL
BStrCScan endp

OPTION PROC:DEFAULT

end
