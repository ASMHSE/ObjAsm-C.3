; ==================================================================================================
; Title:      MStrTrimW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrTrimW_SCL, MStrTrimW_SSE2 and MStrTrimW_AVX.
;                 ObjMem.inc selects one of them for MStrTrimW.
;               - Only the symbol MStrTrimW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MStrTrimW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrTrimW
; Purpose:    Get the left & right trimmed MStr of a given MStr.
; Arguments:  Arg1: -> Source MStr.
; Return:     xax -> New left & right trimmed MStr or NULL if failed.
; Note:       Only spaces and TABs are trimmed. The source MStr is not modified.

OPTION PROC:NONE

.code
align 16
MStrTrimW proc p1:PTR
  jmp MStrTrimW_SCL
MStrTrimW endp

OPTION PROC:DEFAULT

end
