; ==================================================================================================
; Title:      MStrNew.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrNew_SCL, MStrNew_SSE2 and MStrNew_AVX.
;                 ObjMem.inc selects one of them for MStrNew.
;               - Only the symbol MStrNew is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MStrNew_SCL proto :DWORD, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrNew
; Purpose:    Create a new dynamic MStr and copy the content from a source MStr.
; Arguments:  Arg1: Minimal payload size.
;             Arg2: -> Source MStr.
; Return:     xax -> New MemBlock.bPayload or NULL if failed.
; Note:       The free payload space is at least MEMBLOCK_PAYLOAD_GRANULARITY bytes beyond
;             the requested size (see MemBlockAlloc_X).

OPTION PROC:NONE

.code
align 16
MStrNew proc p1:DWORD, p2:PTR
  jmp MStrNew_SCL
MStrNew endp

OPTION PROC:DEFAULT

end
