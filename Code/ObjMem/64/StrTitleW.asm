; ==================================================================================================
; Title:      StrTitleW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, Decemner 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrTitleW_SCL, StrTitleW_SSE2 and StrTitleW_AVX2.
;                 ObjMem.inc selects one of them for StrTitleW.
;               - Only the symbol StrTitleW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrTitleW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrTitleW
; Purpose:    Capitalize the first character of each word. The rest is converted to lowercase.
; Arguments:  Arg1: -> Source WIDE string.
; Return:     rax -> Converted WIDE String.

OPTION PROC:NONE

.code
align 16
StrTitleW proc p1:PTR
  jmp StrTitleW_SCL
StrTitleW endp

OPTION PROC:DEFAULT

end
