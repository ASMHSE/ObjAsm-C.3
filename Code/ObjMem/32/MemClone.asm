; ==================================================================================================
; Title:      MemClone.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, February 2025
;               - Return value added for compatibility with the 64-bit procedure.
;             Version C.1.2, December 2026
;               - Replaced by MemClone_SCL, MemClone_SSE2 and MemClone_AVX. ObjMem.inc selects one
;                 of them for the base name MemClone.
;               - Only the symbol MemClone is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

MemClone_SCL proto :PTR, :PTR, :DWORD

; --------------------------------------------------------------------------------------------------
; Procedure:  MemClone
; Purpose:    Copy a memory block from a source to a destination buffer. See MemClone_SCL.
; Arguments:  Arg1: -> Destination buffer.
;             Arg2: -> Source buffer.
;             Arg3: Number of BYTEs to copy.
; Return:     eax = Number of copied BYTEs.

OPTION PROC:NONE

.code
align 16
MemClone proc pDstMem:PTR, pSrcMem:PTR, dCount:DWORD
  jmp MemClone_SCL
MemClone endp

OPTION PROC:DEFAULT

end
