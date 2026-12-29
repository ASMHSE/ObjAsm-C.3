; ==================================================================================================
; Title:      MStrCatStrA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrCatStrA_SCL, MStrCatStrA_SSE2 and MStrCatStrA_AVX.
;                 ObjMem.inc selects one of them for MStrCatStrA.
;               - Only the symbol MStrCatStrA is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MStrCatStrA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatStrA
; Purpose:    Concatenate a regular zero terminated string to an MStr.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: -> Source string (TARGET_STR_TYPE) or NULL (nothing is appended). It may point
;                   into the destination payload.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       See MStrCat. On failure the destination MStr is unchanged and remains valid.

OPTION PROC:NONE

.code
align 16
MStrCatStrA proc p1:PTR, p2:PTR
  jmp MStrCatStrA_SCL
MStrCatStrA endp

OPTION PROC:DEFAULT

end
