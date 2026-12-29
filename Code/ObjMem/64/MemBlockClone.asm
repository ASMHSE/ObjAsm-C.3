; ==================================================================================================
; Title:      MemBlockClone.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by MemBlockClone_SCL, MemBlockClone_SSE2 and MemBlockClone_AVX.
;                 ObjMem.inc selects one of them for MemBlockClone.
;               - Only the symbol MemBlockClone is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MemBlockClone_SCL proto :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MemBlockClone
; Purpose:    Clone a MemBlock.
; Arguments:  Arg1: -> MemBlock.bPayload
; Return:     rax -> Cloned MemBlock.bPayload or NULL if failed.
; Note:       MemBlockHeader.wFlags are set to MBF_DYNAMIC or MBF_WRITABLE.

OPTION PROC:NONE

.code
align 16
MemBlockClone proc p1:PTR
  jmp MemBlockClone_SCL
MemBlockClone endp

OPTION PROC:DEFAULT

end
