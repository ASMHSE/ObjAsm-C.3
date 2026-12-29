; ==================================================================================================
; Title:      BStrMid.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrMid_X.inc.
;             Version C.1.2, December 2026
;               - Replaced by BStrMid_SCL, BStrMid_SSE2 and BStrMid_AVX.
;                 ObjMem.inc selects one of them for BStrMid.
;               - Only the symbol BStrMid is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

BStrMid_SCL proto :PTR, :PTR, :DWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrMid
; Purpose:    Extract a substring from a BSTR string.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Start character index. Index ranges [0 .. length-1].
;             Arg4: Character count.
; Return:     eax = Number of copied characters.

OPTION PROC:NONE

.code
align 16
BStrMid proc p1:PTR, p2:PTR, p3:DWORD, p4:DWORD
  jmp BStrMid_SCL
BStrMid endp

OPTION PROC:DEFAULT

end
