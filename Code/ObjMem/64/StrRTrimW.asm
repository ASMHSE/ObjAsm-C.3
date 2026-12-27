; ==================================================================================================
; Title:      StrRTrimW.asm
; Author:     G. Friedrich
; Version:    C.1.1
; Notes:      Version C.1.0, January 2023
;               - Initial release.
;             Version C.1.1, December 2026
;               - Replaced by StrRTrimW_SCL, StrRTrimW_SSE2 and StrRTrimW_AVX2.
;                 ObjMem.inc selects one of them for the base name StrRTrimW.
;               - Only the symbol StrRTrimW is left here, for object libraries that were built
;                 before the variants existed. ObjMem.inc must not be included, since it
;                 redefines the name.
; ==================================================================================================


% include @Environ(OBJASM_PATH)\\Code\\OA_Setup64.inc

StrRTrimW_SCL proto :PTR, :PTR

; --------------------------------------------------------------------------------------------------
; Procedure:  StrRTrimW
; Purpose:    Trim blank and tab characters from the end of a string.
; Arguments:  Arg1: -> Destination character buffer.
;             Arg2: -> Source string. It may overlap the destination in any way.
; Return:     eax = Number of characters in the destination buffer, excluding the ZTC.

OPTION PROC:NONE

.code
align 16
StrRTrimW proc p1:PTR, p2:PTR
  jmp StrRTrimW_SCL
StrRTrimW endp

OPTION PROC:DEFAULT

end
