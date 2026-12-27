; ==================================================================================================
; Title:      MemFillW.asm
; Author:     G. Friedrich
; Version:    C.1.3
; Notes:      Version C.1.2, December 2020
;               - Initial release.
;             Version C.1.3, December 2026
;               - Replaced by MemFillW_SCL, MemFillW_SSE2 and MemFillW_AVX. ObjMem.inc selects one of
;                 them for the base name MemFillW.
;               - Only the symbol MemFillW is left here, for object libraries that were built before
;                 the variants existed. ObjMem.inc must not be included, since it redefines the
;                 name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MemFillW_SCL proto :PTR, :DWORD, :WORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MemFillW
; Purpose:    Fill a memory block with a given WORD value.
;             The memory block must be at least as large as the number of BYTEs to fill, otherwise a
;             fault may be triggered.
; Arguments:  Arg1: -> Memory block.
;             Arg2: Number of WORDs to fill.
;             Arg3: WORD value to fill with.
; Return:     Nothing.

OPTION PROC:NONE

.code
align 16
MemFillW proc pMem:PTR, dCount:DWORD, wFillWord:WORD
  jmp MemFillW_SCL
MemFillW endp

OPTION PROC:DEFAULT

end
