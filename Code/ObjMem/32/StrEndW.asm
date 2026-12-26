; ==================================================================================================
; Title:      StrEndW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrEndW_SCL, StrEndW_SSE2 and StrEndW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrEndW.
;               - Only the symbol StrEndW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrEndW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrEndW
; Purpose:    Get the address of the zero character that terminates the string.
; Arguments:  Arg1: -> String.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrEndW proc pString:PTR
  jmp StrEndW_SCL
StrEndW endp

OPTION PROC:DEFAULT

end
