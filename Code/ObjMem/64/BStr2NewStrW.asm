; ==================================================================================================
; Title:      BStr2NewStrW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, November 2024.
;               - Initial release.
;             Version C.1.1, December 2026
;               - TARGET_STR_TYPE is set.
;             Version C.1.2, December 2026
;               - Replaced by BStr2NewStrW_SCL, BStr2NewStrW_SSE2 and BStr2NewStrW_AVX.
;                 ObjMem.inc selects one of them for BStr2NewStrW.
;               - Only the symbol BStr2NewStrW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

BStr2NewStrW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  BStr2NewStrW
; Purpose:    Create a new STRINGW with the content of a BSTR.
; Arguments:  Arg1: BSTR.
; Return:     rax -> STRINGW. When no longer needed, it must be freed using StrDisposeW.

OPTION PROC:NONE

.code
align 16
BStr2NewStrW proc p1:PTR
  jmp BStr2NewStrW_SCL
BStr2NewStrW endp

OPTION PROC:DEFAULT

end
