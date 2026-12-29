; ==================================================================================================
; Title:      StrECatCharW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Code moved to Common\StrECatChar_TX.inc.
;             Version C.1.2, December 2026
;               - Replaced by StrECatCharW_SCL, StrECatCharW_SSE2 and StrECatCharW_AVX2.
;                 ObjMem.inc selects one of them for StrECatCharW.
;               - Only the symbol StrECatCharW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrECatCharW_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatCharW
; Purpose:    Append a character to a WIDE string and return the address of the ending zero.
;             StrECatCharW does not perform any length checking. The destination buffer must have
;             enough room for at least StrLengthW(Destination) + 1 + 1 characters.
; Arguments:  Arg1: -> Destination WIDE string buffer.
;             Arg2: -> WIDE character.
; Return:     rax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrECatCharW proc p1:PTR, p2:DWORD
  jmp StrECatCharW_SCL
StrECatCharW endp

OPTION PROC:DEFAULT

end
