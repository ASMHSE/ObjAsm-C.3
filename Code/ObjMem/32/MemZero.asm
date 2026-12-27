; ==================================================================================================
; Title:      MemZero.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by MemZero_SCL, MemZero_SSE2 and MemZero_AVX. ObjMem.inc selects one of
;                 them for the base name MemZero.
;               - Only the symbol MemZero is left here, for object libraries that were built before
;                 the variants existed. ObjMem.inc must not be included, since it redefines the
;                 name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MemZero_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MemZero
; Purpose:    Fill a memory block with zeros.
;             The memory block must be at least as large as the number of BYTEs to fill, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block.
;             Arg2: Number of BYTEs to zero.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
MemZero proc pMem:PTR, dCount:DWORD
  jmp MemZero_SCL
MemZero endp

OPTION PROC:DEFAULT

end
