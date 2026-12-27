; ==================================================================================================
; Title:      MemFillB.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by MemFillB_SCL, MemFillB_SSE2 and MemFillB_AVX. ObjMem.inc selects one of
;                 them for the base name MemFillB.
;               - Only the symbol MemFillB is left here, for object libraries that were built before
;                 the variants existed. ObjMem.inc must not be included, since it redefines the
;                 name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MemFillB_SCL proto :PTR, :DWORD, :BYTE

; --------------------------------------------------------------------------------------------------
; Procedure:  MemFillB
; Purpose:    Fill a memory block with a given BYTE value.
;             The memory block must be at least as large as the number of BYTEs to fill, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block.
;             Arg2: Number of BYTEs to fill.
;             Arg3: BYTE value to fill with.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
MemFillB proc pMem:PTR, dCount:DWORD, bFillByte:BYTE
  jmp MemFillB_SCL
MemFillB endp

OPTION PROC:DEFAULT

end
