; ==================================================================================================
; Title:      MStrCatStrW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrCatStrW_SCL, MStrCatStrW_SSE2 and MStrCatStrW_AVX.
;                 ObjMem.inc selects one of them for MStrCatStrW.
;               - Only the symbol MStrCatStrW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MStrCatStrW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatStrW
; Purpose:    Concatenate a regular zero terminated string to an MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: -> Source string (TARGET_STR_TYPE) or NULL (nothing is appended). It may point
;                   into the destination payload.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat. On failure the destination MStr is unchanged and remains valid.

OPTION PROC:NONE

.code
align 16
MStrCatStrW proc p1:PTR, p2:PTR
  jmp MStrCatStrW_SCL
MStrCatStrW endp

OPTION PROC:DEFAULT

end
