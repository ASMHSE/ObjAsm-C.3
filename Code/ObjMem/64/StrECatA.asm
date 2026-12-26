; ==================================================================================================
; Title:      StrECatA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrECatA_SCL, StrECatA_SSE2 and StrECatA_AVX. ObjMem.inc selects
;                 one of them for the base name StrECatA.
;               - Only the symbol StrECatA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrECatA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatA
; Purpose:    Append an ANSI string to another and return the address of the ZTC. The destination
;             buffer must have enough room for both strings.
; Arguments:  Arg1: -> Destination ANSI string.
;             Arg2: -> Source ANSI string.
; Return:     rax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrECatA proc pDstStr:PTR, pSrcStr:PTR
  jmp StrECatA_SCL
StrECatA endp

OPTION PROC:DEFAULT

end
