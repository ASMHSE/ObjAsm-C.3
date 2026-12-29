; ==================================================================================================
; Title:      StrRightW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrRight_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrRightW_SCL, StrRightW_SSE2 and StrRightW_AVX.
;                 ObjMem.inc selects one of them for StrRightW.
;               - Only the symbol StrRightW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrRightW_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRightW
; Purpose:    Copy the right n characters from the source string into the destination buffer.
; Arguments:  Arg1: -> Destination WIDE character buffer.
;             Arg2: -> Source WIDE string.
;             Arg3: Character count.
; Return:     rax = Number of characters.

OPTION PROC:NONE

.code
align 16
StrRightW proc p1:PTR, p2:PTR, p3:DWORD
  jmp StrRightW_SCL
StrRightW endp

OPTION PROC:DEFAULT

end
