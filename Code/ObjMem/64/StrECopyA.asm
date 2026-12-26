; ==================================================================================================
; Title:      StrECopyA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrECopyA_SCL, StrECopyA_SSE2 and StrECopyA_AVX. ObjMem.inc selects
;                 one of them for the base name StrECopyA.
;               - Only the symbol StrECopyA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrECopyA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECopyA
; Purpose:    Copy an ANSI string to a buffer and return the address of the ZTC.
;             Source and destination strings may overlap.
; Arguments:  Arg1: -> Destination ANSI string buffer.
;             Arg2: -> Source ANSI string.
; Return:     rax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrECopyA proc pDstStr:PTR, pSrcStr:PTR
  jmp StrECopyA_SCL
StrECopyA endp

OPTION PROC:DEFAULT

end
