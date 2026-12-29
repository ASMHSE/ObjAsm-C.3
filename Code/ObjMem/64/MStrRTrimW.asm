; ==================================================================================================
; Title:      MStrRTrimW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrRTrimW_SCL, MStrRTrimW_SSE2 and MStrRTrimW_AVX.
;                 ObjMem.inc selects one of them for MStrRTrimW.
;               - Only the symbol MStrRTrimW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MStrRTrimW_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrRTrimW
; Purpose:    Get the right trimmed MStr of a given MStr.
; Arguments:  Arg1: -> Source MStr.
; Return:     xax -> New right trimmed MStr or NULL if failed.
; Note:       Only spaces and TABs are trimmed. The source MStr is not modified.

OPTION PROC:NONE

.code
align 16
MStrRTrimW proc p1:PTR
  jmp MStrRTrimW_SCL
MStrRTrimW endp

OPTION PROC:DEFAULT

end
