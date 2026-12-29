; ==================================================================================================
; Title:      MStrRTrimA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrRTrimA_SCL, MStrRTrimA_SSE2 and MStrRTrimA_AVX.
;                 ObjMem.inc selects one of them for MStrRTrimA.
;               - Only the symbol MStrRTrimA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MStrRTrimA_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrRTrimA
; Purpose:    Get the right trimmed MStr of a given MStr.
; Arguments:  Arg1: -> Source MStr.
; Return:     xax -> New right trimmed MStr or NULL if failed.
; Note:       Only spaces and TABs are trimmed. The source MStr is not modified.

OPTION PROC:NONE

.code
align 16
MStrRTrimA proc p1:PTR
  jmp MStrRTrimA_SCL
MStrRTrimA endp

OPTION PROC:DEFAULT

end
