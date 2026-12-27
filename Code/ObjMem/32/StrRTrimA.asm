; ==================================================================================================
; Title:      StrRTrimA.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, January 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrRTrimA_SCL, StrRTrimA_SSE2 and StrRTrimA_AVX2.
;                 ObjMem.inc selects one of them for the base name StrRTrimA.
;               - Only the symbol StrRTrimA is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup32.inc

StrRTrimA_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRTrimA
; Purpose:    Trim blank and tab characters from the end of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

OPTION PROC:NONE

.code
align 16
StrRTrimA proc p1:PTR, p2:PTR
  jmp StrRTrimA_SCL
StrRTrimA endp

OPTION PROC:DEFAULT

end
