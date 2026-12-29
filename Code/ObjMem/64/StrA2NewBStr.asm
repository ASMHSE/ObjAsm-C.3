; ==================================================================================================
; Title:      StrA2NewBStr.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrA2NewBStr_SCL, StrA2NewBStr_SSE2 and StrA2NewBStr_AVX.
;                 ObjMem.inc selects one of them for StrA2NewBStr.
;               - Only the symbol StrA2NewBStr is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrA2NewBStr_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2NewBStr
; Purpose:    Create a new BSTR with the content of a STRINGA.
; Arguments:  Arg1: -> STRINGA.
; Return:     rax = BSTR. When no longer needed, it must be freed using BStrDispose or
;             SysFreeString.

OPTION PROC:NONE

.code
align 16
StrA2NewBStr proc p1:PTR
  jmp StrA2NewBStr_SCL
StrA2NewBStr endp

OPTION PROC:DEFAULT

end
