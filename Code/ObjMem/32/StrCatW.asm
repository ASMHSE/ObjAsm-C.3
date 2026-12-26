; ==================================================================================================
; Title:      StrCatW.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, July 2022
;               - Return value added.
;             Version C.1.2, December 2026
;               - Replaced by StrCatW_SCL, StrCatW_SSE2 and StrCatW_AVX. ObjMem.inc selects
;                 one of them for the base name StrCatW.
;               - Only the symbol StrCatW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrCatW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrCatW
; Purpose:    Append a WIDE string to another. The destination buffer must have enough room for
;             both strings.
; Arguments:  Arg1: -> Destination WIDE string.
;             Arg2: -> Source WIDE string.
; Return:     eax = Number of added BYTEs.

OPTION PROC:NONE

.code
align 16
StrCatW proc pDstStr:PTR, pSrcStr:PTR
  jmp StrCatW_SCL
StrCatW endp

OPTION PROC:DEFAULT

end
