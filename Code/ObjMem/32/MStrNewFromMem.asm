; ==================================================================================================
; Title:      MStrNewFromMem.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrNewFromMem_SCL, MStrNewFromMem_SSE2 and MStrNewFromMem_AVX.
;                 ObjMem.inc selects one of them for MStrNewFromMem.
;               - Only the symbol MStrNewFromMem is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MStrNewFromMem_SCL proto :DWORD, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrNewFromMem
; Purpose:    Create a new dynamic MStr and copy the content pointed to by pMem to the payload.
; Arguments:  Arg1: Minimal payload size.
;             Arg2: -> Source memory or NULL (payload is not initialized, but dUsed = Arg3).
;             Arg3: Source memory size. In case of a regular string, include the ZTC in the count.
; Return:     xax -> New MemBlock.bPayload or NULL if failed.
; Note:       The free payload space is at least MEMBLOCK_PAYLOAD_GRANULARITY bytes beyond
;             the requested size (see MemBlockAlloc_X).

OPTION PROC:NONE

.code
align 16
MStrNewFromMem proc p1:DWORD, p2:PTR, p3:DWORD
  jmp MStrNewFromMem_SCL
MStrNewFromMem endp

OPTION PROC:DEFAULT

end
