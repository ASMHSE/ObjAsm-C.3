; ==================================================================================================
; Title:      MemSwap.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by MemSwap_SCL, MemSwap_SSE2 and MemSwap_AVX. ObjMem.inc selects one of
;                 them for the base name MemSwap.
;               - Only the symbol MemSwap is left here, for object libraries that were built before
;                 the variants existed. ObjMem.inc must not be included, since it redefines the
;                 name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MemSwap_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MemSwap
; Purpose:    Exchange the content of 2 memory blocks.
;             The blocks must NOT overlap, but both pointers can be equal.
;             Both blocks must be at least as large as the number of BYTEs to exchange, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block 1.
;             Arg2: -> Memory block 2.
;             Arg3: Number of BYTEs to exchange.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
MemSwap proc pMem1:PTR, pMem2:PTR, dCount:DWORD
  jmp MemSwap_SCL
MemSwap endp

OPTION PROC:DEFAULT

end
