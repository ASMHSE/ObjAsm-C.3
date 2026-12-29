; ==================================================================================================
; Title:      MStrCatChrW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrCatChrW_SCL, MStrCatChrW_SSE2 and MStrCatChrW_AVX.
;                 ObjMem.inc selects one of them for MStrCatChrW.
;               - Only the symbol MStrCatChrW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MStrCatChrW_SCL proto :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatChrW
; Purpose:    Concatenate a char to a MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: Character.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat.

OPTION PROC:NONE

.code
align 16
MStrCatChrW proc p1:PTR, p2:DWORD
  jmp MStrCatChrW_SCL
MStrCatChrW endp

OPTION PROC:DEFAULT

end
