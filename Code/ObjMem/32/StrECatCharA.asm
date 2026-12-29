; ==================================================================================================
; Title:      StrECatCharA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrECatChar_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrECatCharA_SCL, StrECatCharA_SSE2 and StrECatCharA_AVX2.
;                 ObjMem.inc selects one of them for StrECatCharA.
;               - Only the symbol StrECatCharA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrECatCharA_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatCharA
; Purpose:    Append a character to an ANSI string and return the address of the ending zero.
;             StrECatCharA does not perform any length checking. The destination buffer must have
;             enough room for at least StrLengthA(Destination) + 1 + 1 characters.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: -> ANSI character.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrECatCharA proc p1:PTR, p2:DWORD
  jmp StrECatCharA_SCL
StrECatCharA endp

OPTION PROC:DEFAULT

end
