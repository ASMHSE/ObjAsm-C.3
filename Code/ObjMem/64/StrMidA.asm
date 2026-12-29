; ==================================================================================================
; Title:      StrMidA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrMid_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrMidA_SCL, StrMidA_SSE2 and StrMidA_AVX.
;                 ObjMem.inc selects one of them for StrMidA.
;               - Only the symbol StrMidA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrMidA_SCL proto :PTR, :PTR, :DWORD, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrMidA
; Purpose:    Extract a substring from an ANSI source string.
; Arguments:  Arg1: -> Destination ANSI character buffer.
;             Arg2: -> Source ANSI string.
;             Arg3: Start character index. Index ranges [0 .. length-1].
;             Arg3: Character count.
; Return:     eax = Number of copied characters.

OPTION PROC:NONE

.code
align 16
StrMidA proc p1:PTR, p2:PTR, p3:DWORD, p4:DWORD
  jmp StrMidA_SCL
StrMidA endp

OPTION PROC:DEFAULT

end
