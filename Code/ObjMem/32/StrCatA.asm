; ==================================================================================================
; Title:      StrCatA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, July 2022
;               - Return value added.
;             Version C.1.2, December 2026
;               - Replaced by StrCatA_SCL, StrCatA_SSE2 and StrCatA_AVX. ObjMem.inc selects
;                 one of them for the base name StrCatA.
;               - Only the symbol StrCatA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCatA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatA
; Purpose:    Append an ANSI string to another. The destination buffer must have enough room for
;             both strings.
; Arguments:  Arg1: -> Destination ANSI string.
;             Arg2: -> Source ANSI string.
; Return:     eax = Number of added BYTEs.

OPTION PROC:NONE

.code
align 16
StrCatA proc pDstStr:PTR, pSrcStr:PTR
  jmp StrCatA_SCL
StrCatA endp

OPTION PROC:DEFAULT

end
