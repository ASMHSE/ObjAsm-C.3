; ==================================================================================================
; Title:      StrA2NewStrW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - TARGET_STR_TYPE is set.
;             Version C.1.2, December 2026
;               - Replaced by StrA2NewStrW_SCL, StrA2NewStrW_SSE2 and StrA2NewStrW_AVX.
;                 ObjMem.inc selects one of them for StrA2NewStrW.
;               - Only the symbol StrA2NewStrW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrA2NewStrW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrA2NewStrW
; Purpose:    Create a new StringW with the content of a STRINGA.
; Arguments:  Arg1: -> STRINGA.
; Return:     eax -> STRINGW. When no longer needed, it must be freed using StrDisposeW.

OPTION PROC:NONE

.code
align 16
StrA2NewStrW proc p1:PTR
  jmp StrA2NewStrW_SCL
StrA2NewStrW endp

OPTION PROC:DEFAULT

end
