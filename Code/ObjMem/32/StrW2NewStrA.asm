; ==================================================================================================
; Title:      StrW2NewStrA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - TARGET_STR_TYPE is set.
;             Version C.1.2, December 2026
;               - Replaced by StrW2NewStrA_SCL, StrW2NewStrA_SSE2 and StrW2NewStrA_AVX.
;                 ObjMem.inc selects one of them for StrW2NewStrA.
;               - Only the symbol StrW2NewStrA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrW2NewStrA_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrW2NewStrA
; Purpose:    Create a new StringA with the content of a STRINGW.
; Arguments:  Arg1: -> STRINGW.
; Return:     eax -> STRINGW. When no longer needed, it must be freed using StrDisposeA.

OPTION PROC:NONE

.code
align 16
StrW2NewStrA proc p1:PTR
  jmp StrW2NewStrA_SCL
StrW2NewStrA endp

OPTION PROC:DEFAULT

end
