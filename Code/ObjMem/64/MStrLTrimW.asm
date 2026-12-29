; ==================================================================================================
; Title:      MStrLTrimW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrLTrimW_SCL, MStrLTrimW_SSE2 and MStrLTrimW_AVX.
;                 ObjMem.inc selects one of them for MStrLTrimW.
;               - Only the symbol MStrLTrimW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MStrLTrimW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrLTrimW
; Purpose:    Get the left trimmed MStr of a given MStr.
; Arguments:  Arg1: -> Source MStr.
; Return:     xax -> New left trimmed MStr or NULL if failed.
; Note:       Only spaces and TABs are trimmed. The source MStr is not modified.

OPTION PROC:NONE

.code
align 16
MStrLTrimW proc p1:PTR
  jmp MStrLTrimW_SCL
MStrLTrimW endp

OPTION PROC:DEFAULT

end
