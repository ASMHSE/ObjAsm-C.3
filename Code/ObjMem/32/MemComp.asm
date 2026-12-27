; ==================================================================================================
; Title:      MemComp.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by MemComp_SCL, MemComp_SSE2 and MemComp_AVX2. ObjMem.inc selects one of
;                 them for the base name MemComp.
;               - Only the symbol MemComp is left here, for object libraries that were built before
;                 the variants existed. ObjMem.inc must not be included, since it redefines the
;                 name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MemComp_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MemComp
; Purpose:    Compare 2 memory blocks.
;             Both memory blocks must be at least as large as the number of BYTEs to compare,
;             otherwise a fault may be triggered.
; Arguments:  Arg1: -> Memory block 1.
;             Arg2: -> Memory block 2.
;             Arg3: Number of BYTEs to compare.
; Return:     If MemBlock1 != MemBlock2, then eax <> 0.
;             If MemBlock1 == MemBlock2, then eax = 0.

OPTION PROC:NONE

.code
align 16
MemComp proc pMemBlock1:PTR, pMemBlock2:PTR, dCount:DWORD
  jmp MemComp_SCL
MemComp endp

OPTION PROC:DEFAULT

end
