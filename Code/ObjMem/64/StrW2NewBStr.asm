; ==================================================================================================
; Title:      StrW2NewBStr.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrW2NewBStr_SCL, StrW2NewBStr_SSE2 and StrW2NewBStr_AVX.
;                 ObjMem.inc selects one of them for StrW2NewBStr.
;               - Only the symbol StrW2NewBStr is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrW2NewBStr_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2NewBStr
; Purpose:    Create a new BSTR with the content of a STRINGW.
; Arguments:  Arg1: -> STRINGW.
; Return:     rax = BSTR. When no longer needed, it must be freed using BStrDispose or
;             SysFreeString.

OPTION PROC:NONE

.code
align 16
StrW2NewBStr proc p1:PTR
  jmp StrW2NewBStr_SCL
StrW2NewBStr endp

OPTION PROC:DEFAULT

end
