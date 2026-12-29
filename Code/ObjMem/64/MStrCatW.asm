; ==================================================================================================
; Title:      MStrCatW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, November 2026
;               - Split from MStrProcs.inc C.1.4.
;             Version C.1.1, December 2026
;               - Replaced by MStrCatW_SCL, MStrCatW_SSE2 and MStrCatW_AVX.
;                 ObjMem.inc selects one of them for MStrCatW.
;               - Only the symbol MStrCatW is left here, for object libraries that
;                 were built before the variants existed. ObjMem.inc must not be included,
;                 since it redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

MStrCatW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  MStrCatW
; Purpose:    Concatenate 2 MStr's.
; Arguments:  Arg1: -> Destination MStr.
;             Arg2: -> Source MStr. It can be the same as the destination MStr.
; Return:     xax -> Updated/New MemBlock.bPayload or NULL if failed.
; Note:       If the destination MStr is writable and has enough capacity, the operation is done
;             in place.
;             If the destination MStr is dynamic and writable but has not the capacity to hold
;             the concatenated string, it is replaced by a new MemBlock (all flags are kept) and
;             the old one is freed. The old pointer becomes invalid.
;             Otherwise (not writable, or writable but not dynamic and too short), a new dynamic
;             MStr with the necessary capacity is allocated. The destination is left unchanged.
;             Always continue with the returned pointer: p = MStrCat(p, x).

OPTION PROC:NONE

.code
align 16
MStrCatW proc p1:PTR, p2:PTR
  jmp MStrCatW_SCL
MStrCatW endp

OPTION PROC:DEFAULT

end
