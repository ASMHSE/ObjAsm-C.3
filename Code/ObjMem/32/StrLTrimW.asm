; ==================================================================================================
; Title:      StrLTrimW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrLTrimW_SCL, StrLTrimW_SSE2 and StrLTrimW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrLTrimW.
;               - Only the symbol StrLTrimW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrLTrimW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLTrimW
; Purpose:    Trim blank and tab characters from the beginning of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

OPTION PROC:NONE

.code
align 16
StrLTrimW proc p1:PTR, p2:PTR
  jmp StrLTrimW_SCL
StrLTrimW endp

OPTION PROC:DEFAULT

end
