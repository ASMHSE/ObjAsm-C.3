; ==================================================================================================
; Title:      MStrCatChrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrCatChrA_SCL, MStrCatChrA_SSE2 and MStrCatChrA_AVX.
;                 ObjMem.inc selects one of them for MStrCatChrA.
;               - Only the symbol MStrCatChrA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MStrCatChrA_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatChrA
; Purpose:    Concatenate a char to a MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: Character.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat.

OPTION PROC:NONE

.code
align 16
MStrCatChrA proc p1:PTR, p2:DWORD
  jmp MStrCatChrA_SCL
MStrCatChrA endp

OPTION PROC:DEFAULT

end
