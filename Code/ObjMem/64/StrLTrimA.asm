; ==================================================================================================
; Title:      StrLTrimA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, October 2017.
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrLTrimA_SCL, StrLTrimA_SSE2 and StrLTrimA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrLTrimA.
;               - Only the symbol StrLTrimA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrLTrimA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLTrimA
; Purpose:    Trim blank and tab characters from the beginning of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

OPTION PROC:NONE

.code
align 16
StrLTrimA proc p1:PTR, p2:PTR
  jmp StrLTrimA_SCL
StrLTrimA endp

OPTION PROC:DEFAULT

end
