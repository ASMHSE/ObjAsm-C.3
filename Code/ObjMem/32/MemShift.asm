; ==================================================================================================
; Title:      MemShift.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, July 2022
;               - Return value added.
;             Version C.1.2, December 2026
;               - Replaced by MemShift_SCL, MemShift_SSE2 and MemShift_AVX. ObjMem.inc selects one
;                 of them for the base name MemShift.
;               - Only the symbol MemShift is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MemShift_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MemShift
; Purpose:    Copy a memory block from a source to a destination buffer. See MemShift_SCL.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source buffer.
;             Arg3: Number of BYTEs to shift.
; Return:     eax = Number of BYTEs shifted.

OPTION PROC:NONE

.code
align 16
MemShift proc pDstMem:PTR, pSrcMem:PTR, dByteCount:DWORD
  jmp MemShift_SCL
MemShift endp

OPTION PROC:DEFAULT

end
