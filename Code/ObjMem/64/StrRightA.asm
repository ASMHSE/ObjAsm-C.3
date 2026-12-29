; ==================================================================================================
; Title:      StrRightA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrRight_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrRightA_SCL, StrRightA_SSE2 and StrRightA_AVX.
;                 ObjMem.inc selects one of them for StrRightA.
;               - Only the symbol StrRightA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrRightA_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRightA
; Purpose:    Copy the right n characters from the source string into the destination buffer.
; Arguments:  Arg1: -> Destination ANSI character buffer.
;             Arg2: -> Source ANSI string.
;             Arg3: Character count.
; Return:     rax = Number of characters.

OPTION PROC:NONE

.code
align 16
StrRightA proc p1:PTR, p2:PTR, p3:DWORD
  jmp StrRightA_SCL
StrRightA endp

OPTION PROC:DEFAULT

end
