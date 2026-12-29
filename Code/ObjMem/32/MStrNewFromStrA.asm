; ==================================================================================================
; Title:      MStrNewFromStrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrNewFromStrA_SCL, MStrNewFromStrA_SSE2 and MStrNewFromStrA_AVX.
;                 ObjMem.inc selects one of them for MStrNewFromStrA.
;               - Only the symbol MStrNewFromStrA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MStrNewFromStrA_SCL proto :DWORD, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrNewFromStrA
; Purpose:    Create a new dynamic MStr and copy a regular zero terminated string to the payload.
; Arguments:  Arg1: Minimal payload size in bytes.
;             Arg2: -> Source string (TARGET_STR_TYPE) or NULL (empty MStr).
; Return:     xax -> New MemBlock.bPayload or NULL if failed.
; Note:       dUsed includes the ZTC. The free payload space is at least
;             MEMBLOCK_PAYLOAD_GRANULARITY bytes beyond the requested size.

OPTION PROC:NONE

.code
align 16
MStrNewFromStrA proc p1:DWORD, p2:PTR
  jmp MStrNewFromStrA_SCL
MStrNewFromStrA endp

OPTION PROC:DEFAULT

end
