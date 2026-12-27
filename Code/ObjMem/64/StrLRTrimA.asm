; ==================================================================================================
; Title:      StrLRTrimA.asm
; Author:     G. Friedrich
; Version:    C.1.2
; Notes:      Version C.1.0, October 2017
;               - Initial release.
;             Version C.1.1, September 2019
;               - Bug on string size corrected.
;             Version C.1.2, December 2026
;               - Replaced by StrLRTrimA_SCL, StrLRTrimA_SSE2 and StrLRTrimA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrLRTrimA.
;               - Only the symbol StrLRTrimA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrLRTrimA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrLRTrimA
; Purpose:    Trim blank and tab characters from the beginning and the end of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

OPTION PROC:NONE

.code
align 16
StrLRTrimA proc p1:PTR, p2:PTR
  jmp StrLRTrimA_SCL
StrLRTrimA endp

OPTION PROC:DEFAULT

end
