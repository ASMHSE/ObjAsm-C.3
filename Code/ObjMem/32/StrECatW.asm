; ==================================================================================================
; Title:      StrECatW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrECatW_SCL, StrECatW_SSE2 and StrECatW_AVX. ObjMem.inc selects
;                 one of them for the base name StrECatW.
;               - Only the symbol StrECatW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrECatW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrECatW
; Purpose:    Append a WIDE string to another and return the address of the ZTC. The destination
;             buffer must have enough room for both strings.
; Arguments:  Arg1: -> Destination WIDE string.
;             Arg2: -> Source WIDE string.
; Return:     eax -> ZTC.

OPTION PROC:NONE

.code
align 16
StrECatW proc pDstStr:PTR, pSrcStr:PTR
  jmp StrECatW_SCL
StrECatW endp

OPTION PROC:DEFAULT

end
