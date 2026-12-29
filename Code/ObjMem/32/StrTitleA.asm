; ==================================================================================================
; Title:      StrTitleA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, Decemner 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrTitleA_SCL, StrTitleA_SSE2 and StrTitleA_AVX2.
;                 ObjMem.inc selects one of them for StrTitleA.
;               - Only the symbol StrTitleA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrTitleA_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrTitleA
; Purpose:    Capitalize the first character of each word. The rest is converted to lowercase.
; Arguments:  Arg1: -> Source ANSI string.
; Return:     rax -> Converted ANSI String.

OPTION PROC:NONE

.code
align 16
StrTitleA proc p1:PTR
  jmp StrTitleA_SCL
StrTitleA endp

OPTION PROC:DEFAULT

end
