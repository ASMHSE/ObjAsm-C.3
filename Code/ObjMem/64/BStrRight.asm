; ==================================================================================================
; Title:      BStrRight.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\BStrRight_X.inc.
;               - 64 bit: correct result if source and destination overlap.
;               - 32 bit: character counts above 3FFFFFFFh are limited to the string length.
;             Version C.1.2, December 2026
;               - Replaced by BStrRight_SCL, BStrRight_SSE2 and BStrRight_AVX.
;                 ObjMem.inc selects one of them for BStrRight.
;               - Only the symbol BStrRight is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStrRight_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  BStrRight
; Purpose:    Copy the right n characters from the source string into the destination BSTR, that
;             must have enought room for the new BSTR.
; Arguments:  Arg1: -> Destination BSTR buffer.
;             Arg2: -> Source BSTR.
;             Arg3: Character count.
; Return:     rax = Copied characters.

OPTION PROC:NONE

.code
align 16
BStrRight proc p1:PTR, p2:PTR, p3:DWORD
  jmp BStrRight_SCL
BStrRight endp

OPTION PROC:DEFAULT

end
