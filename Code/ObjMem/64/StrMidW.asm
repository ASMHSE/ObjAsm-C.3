; ==================================================================================================
; Title:      StrMidW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrMid_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrMidW_SCL, StrMidW_SSE2 and StrMidW_AVX.
;                 ObjMem.inc selects one of them for StrMidW.
;               - Only the symbol StrMidW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrMidW_SCL proto :PTR, :PTR, :DWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrMidW
; Purpose:    Extract a substring from a WIDE source string.
; Arguments:  Arg1: -> Destination WIDE character buffer.
;             Arg2: -> Source WIDE string.
;             Arg3: Start character index. Index ranges [0 .. length-1].
;             Arg3: Character count.
; Return:     eax = Number of copied characters.

OPTION PROC:NONE

.code
align 16
StrMidW proc p1:PTR, p2:PTR, p3:DWORD, p4:DWORD
  jmp StrMidW_SCL
StrMidW endp

OPTION PROC:DEFAULT

end
